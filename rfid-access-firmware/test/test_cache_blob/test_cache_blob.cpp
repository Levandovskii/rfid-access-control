#include <array>
#include <cstddef>
#include <cstdint>

#include <unity.h>

#include "AccessList.h"
#include "CacheBlob.h"

namespace {

using Bytes = std::array<uint8_t, HASH_SIZE>;
using HashList = std::array<std::array<uint8_t, HASH_SIZE>, ACCESS_LIST_MAX>;

Bytes makePattern(uint8_t seed, uint8_t step) {
    Bytes value{};
    for (std::size_t i = 0; i < value.size(); ++i) {
        value[i] = static_cast<uint8_t>(seed + step * static_cast<uint8_t>(i));
    }
    return value;
}

uint16_t readU16(const uint8_t* data, std::size_t offset) {
    return static_cast<uint16_t>(data[offset]) | static_cast<uint16_t>(data[offset + 1] << 8);
}

uint32_t readU32(const uint8_t* data, std::size_t offset) {
    return static_cast<uint32_t>(data[offset]) | (static_cast<uint32_t>(data[offset + 1]) << 8) |
           (static_cast<uint32_t>(data[offset + 2]) << 16) |
           (static_cast<uint32_t>(data[offset + 3]) << 24);
}

} // namespace

void setUp() {
}

void tearDown() {
}

void testCrc32MatchesReferenceVector() {
    const uint8_t payload[] = {'1', '2', '3', '4', '5', '6', '7', '8', '9'};
    TEST_ASSERT_EQUAL_HEX32(0xCBF43926U, cache_blob::crc32(0, payload, sizeof(payload)));
}

void testRoundTripRestoresList() {
    const Bytes device = makePattern(0x10, 3);
    const Bytes version = makePattern(0x80, 1);
    HashList hashes{};
    hashes[0] = makePattern(0x01, 1);
    hashes[1] = makePattern(0x02, 2);
    hashes[2] = makePattern(0x03, 3);

    std::array<uint8_t, cache_blob::MAX_BLOB_SIZE> blob{};
    const std::size_t size =
        cache_blob::encode(device, version, hashes, 3, blob.data(), blob.size());
    TEST_ASSERT_EQUAL_UINT32(cache_blob::HEADER_SIZE + 3 * HASH_SIZE, size);

    Bytes decodedVersion{};
    HashList decodedHashes{};
    std::size_t count = 0;
    TEST_ASSERT_TRUE(
        cache_blob::decode(blob.data(), size, device, decodedVersion, decodedHashes, count));
    TEST_ASSERT_EQUAL_UINT32(3, count);
    TEST_ASSERT_EQUAL_UINT8_ARRAY(version.data(), decodedVersion.data(), HASH_SIZE);
    TEST_ASSERT_EQUAL_UINT8_ARRAY(hashes.data(), decodedHashes.data(), 3 * HASH_SIZE);
}

void testHeaderCarriesMetadataAndCrc() {
    const Bytes device = makePattern(0x40, 1);
    const Bytes version = makePattern(0x60, 1);
    HashList hashes{};
    hashes[0] = makePattern(0xA0, 1);
    hashes[1] = makePattern(0xB0, 2);

    std::array<uint8_t, cache_blob::MAX_BLOB_SIZE> blob{};
    const std::size_t size =
        cache_blob::encode(device, version, hashes, 2, blob.data(), blob.size());
    TEST_ASSERT_EQUAL_UINT32(cache_blob::HEADER_SIZE + 2 * HASH_SIZE, size);

    TEST_ASSERT_EQUAL_HEX32(cache_blob::MAGIC, readU32(blob.data(), 0));
    TEST_ASSERT_EQUAL_UINT16(cache_blob::FORMAT_VERSION, readU16(blob.data(), 4));
    TEST_ASSERT_EQUAL_UINT16(2, readU16(blob.data(), 6));
    TEST_ASSERT_EQUAL_UINT8_ARRAY(
        device.data(), blob.data() + cache_blob::DEVICE_HASH_OFFSET, HASH_SIZE);
    TEST_ASSERT_EQUAL_UINT8_ARRAY(
        version.data(), blob.data() + cache_blob::VERSION_OFFSET, HASH_SIZE);
    TEST_ASSERT_EQUAL_UINT8_ARRAY(
        hashes.data(), blob.data() + cache_blob::HEADER_SIZE, 2 * HASH_SIZE);

    uint32_t expectedCrc = cache_blob::crc32(0, blob.data(), cache_blob::CRC_OFFSET);
    expectedCrc =
        cache_blob::crc32(expectedCrc, blob.data() + cache_blob::HEADER_SIZE, 2 * HASH_SIZE);
    TEST_ASSERT_EQUAL_HEX32(expectedCrc, readU32(blob.data(), cache_blob::CRC_OFFSET));
}

void testCorruptPayloadRejected() {
    const Bytes device = makePattern(0x20, 1);
    const Bytes version = makePattern(0x30, 1);
    HashList hashes{};
    hashes[0] = makePattern(0x50, 1);

    std::array<uint8_t, cache_blob::MAX_BLOB_SIZE> blob{};
    const std::size_t size =
        cache_blob::encode(device, version, hashes, 1, blob.data(), blob.size());

    Bytes decodedVersion{};
    HashList decodedHashes{};
    std::size_t count = 0;

    blob[cache_blob::HEADER_SIZE] ^= 0x01;
    TEST_ASSERT_FALSE(
        cache_blob::decode(blob.data(), size, device, decodedVersion, decodedHashes, count));

    blob[cache_blob::HEADER_SIZE] ^= 0x01;
    blob[cache_blob::CRC_OFFSET] ^= 0x80;
    TEST_ASSERT_FALSE(
        cache_blob::decode(blob.data(), size, device, decodedVersion, decodedHashes, count));
    TEST_ASSERT_EQUAL_UINT32(0, count);
}

void testShortBlobRejected() {
    const Bytes device = makePattern(0x70, 1);
    const Bytes version = makePattern(0x90, 1);
    HashList hashes{};
    hashes[0] = makePattern(0xC0, 1);
    hashes[1] = makePattern(0xD0, 1);

    std::array<uint8_t, cache_blob::MAX_BLOB_SIZE> blob{};
    const std::size_t size =
        cache_blob::encode(device, version, hashes, 2, blob.data(), blob.size());

    Bytes decodedVersion{};
    HashList decodedHashes{};
    std::size_t count = 0;

    TEST_ASSERT_FALSE(cache_blob::decode(
        blob.data(), cache_blob::HEADER_SIZE - 1, device, decodedVersion, decodedHashes, count));
    TEST_ASSERT_FALSE(
        cache_blob::decode(blob.data(), size - 1, device, decodedVersion, decodedHashes, count));
    TEST_ASSERT_EQUAL_UINT32(0, count);
}

void testForeignDeviceRejected() {
    const Bytes device = makePattern(0x11, 1);
    const Bytes otherDevice = makePattern(0x22, 1);
    const Bytes version = makePattern(0x33, 1);
    HashList hashes{};
    hashes[0] = makePattern(0x44, 1);

    std::array<uint8_t, cache_blob::MAX_BLOB_SIZE> blob{};
    const std::size_t size =
        cache_blob::encode(device, version, hashes, 1, blob.data(), blob.size());

    Bytes decodedVersion{};
    HashList decodedHashes{};
    std::size_t count = 0;
    TEST_ASSERT_FALSE(
        cache_blob::decode(blob.data(), size, otherDevice, decodedVersion, decodedHashes, count));
    TEST_ASSERT_EQUAL_UINT32(0, count);
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(testCrc32MatchesReferenceVector);
    RUN_TEST(testRoundTripRestoresList);
    RUN_TEST(testHeaderCarriesMetadataAndCrc);
    RUN_TEST(testCorruptPayloadRejected);
    RUN_TEST(testShortBlobRejected);
    RUN_TEST(testForeignDeviceRejected);
    return UNITY_END();
}
