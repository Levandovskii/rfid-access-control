#include "CacheBlob.h"

#include <cstring>

namespace {

uint16_t readU16(const uint8_t* data, std::size_t offset) {
    return static_cast<uint16_t>(data[offset]) | static_cast<uint16_t>(data[offset + 1] << 8);
}

uint32_t readU32(const uint8_t* data, std::size_t offset) {
    return static_cast<uint32_t>(data[offset]) | (static_cast<uint32_t>(data[offset + 1]) << 8) |
           (static_cast<uint32_t>(data[offset + 2]) << 16) |
           (static_cast<uint32_t>(data[offset + 3]) << 24);
}

void writeU16(uint8_t* data, std::size_t offset, uint16_t value) {
    data[offset] = static_cast<uint8_t>(value & 0xFF);
    data[offset + 1] = static_cast<uint8_t>((value >> 8) & 0xFF);
}

void writeU32(uint8_t* data, std::size_t offset, uint32_t value) {
    data[offset] = static_cast<uint8_t>(value & 0xFF);
    data[offset + 1] = static_cast<uint8_t>((value >> 8) & 0xFF);
    data[offset + 2] = static_cast<uint8_t>((value >> 16) & 0xFF);
    data[offset + 3] = static_cast<uint8_t>((value >> 24) & 0xFF);
}

} // namespace

namespace cache_blob {

uint32_t crc32(uint32_t crc, const uint8_t* data, std::size_t size) {
    crc = ~crc;
    for (std::size_t i = 0; i < size; ++i) {
        crc ^= data[i];
        for (std::size_t bit = 0; bit < 8; ++bit) {
            const uint32_t mask = 0U - (crc & 1U);
            crc = (crc >> 1) ^ (0xEDB88320U & mask);
        }
    }
    return ~crc;
}

std::size_t encode(const std::array<uint8_t, HASH_SIZE>& deviceHash,
                   const std::array<uint8_t, HASH_SIZE>& version,
                   const std::array<std::array<uint8_t, HASH_SIZE>, ACCESS_LIST_MAX>& hashes,
                   std::size_t count, uint8_t* out, std::size_t capacity) {
    if (out == nullptr || count > ACCESS_LIST_MAX) {
        return 0;
    }
    const std::size_t size = HEADER_SIZE + count * HASH_SIZE;
    if (capacity < size) {
        return 0;
    }

    writeU32(out, 0, MAGIC);
    writeU16(out, 4, FORMAT_VERSION);
    writeU16(out, 6, static_cast<uint16_t>(count));
    std::memcpy(out + DEVICE_HASH_OFFSET, deviceHash.data(), HASH_SIZE);
    std::memcpy(out + VERSION_OFFSET, version.data(), HASH_SIZE);
    if (count > 0) {
        std::memcpy(out + HEADER_SIZE, hashes.data(), count * HASH_SIZE);
    }

    uint32_t crc = crc32(0, out, CRC_OFFSET);
    crc = crc32(crc, out + HEADER_SIZE, count * HASH_SIZE);
    writeU32(out, CRC_OFFSET, crc);
    return size;
}

bool decode(const uint8_t* data, std::size_t size, const std::array<uint8_t, HASH_SIZE>& deviceHash,
            std::array<uint8_t, HASH_SIZE>& version,
            std::array<std::array<uint8_t, HASH_SIZE>, ACCESS_LIST_MAX>& hashes,
            std::size_t& count) {
    if (data == nullptr || size < HEADER_SIZE) {
        return false;
    }
    if (readU32(data, 0) != MAGIC || readU16(data, 4) != FORMAT_VERSION) {
        return false;
    }
    const std::size_t decodedCount = readU16(data, 6);
    if (decodedCount > ACCESS_LIST_MAX || size != HEADER_SIZE + decodedCount * HASH_SIZE) {
        return false;
    }
    if (std::memcmp(data + DEVICE_HASH_OFFSET, deviceHash.data(), HASH_SIZE) != 0) {
        return false;
    }

    const uint32_t storedCrc = readU32(data, CRC_OFFSET);
    uint32_t crc = crc32(0, data, CRC_OFFSET);
    crc = crc32(crc, data + HEADER_SIZE, decodedCount * HASH_SIZE);
    if (crc != storedCrc) {
        return false;
    }

    std::memcpy(version.data(), data + VERSION_OFFSET, HASH_SIZE);
    if (decodedCount > 0) {
        std::memcpy(hashes.data(), data + HEADER_SIZE, decodedCount * HASH_SIZE);
    }
    count = decodedCount;
    return true;
}

} // namespace cache_blob
