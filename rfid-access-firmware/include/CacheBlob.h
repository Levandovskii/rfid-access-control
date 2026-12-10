#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include "AccessList.h"

namespace cache_blob {

constexpr uint32_t MAGIC = 0x52464944;
constexpr uint16_t FORMAT_VERSION = 1;
constexpr std::size_t HEADER_SIZE = 76;
constexpr std::size_t DEVICE_HASH_OFFSET = 8;
constexpr std::size_t VERSION_OFFSET = 40;
constexpr std::size_t CRC_OFFSET = 72;
constexpr std::size_t MAX_BLOB_SIZE = HEADER_SIZE + ACCESS_LIST_MAX * HASH_SIZE;

uint32_t crc32(uint32_t crc, const uint8_t* data, std::size_t size);

std::size_t encode(const std::array<uint8_t, HASH_SIZE>& deviceHash,
                   const std::array<uint8_t, HASH_SIZE>& version,
                   const std::array<std::array<uint8_t, HASH_SIZE>, ACCESS_LIST_MAX>& hashes,
                   std::size_t count, uint8_t* out, std::size_t capacity);

bool decode(const uint8_t* data, std::size_t size, const std::array<uint8_t, HASH_SIZE>& deviceHash,
            std::array<uint8_t, HASH_SIZE>& version,
            std::array<std::array<uint8_t, HASH_SIZE>, ACCESS_LIST_MAX>& hashes,
            std::size_t& count);

} // namespace cache_blob
