#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

constexpr std::size_t ACCESS_LIST_MAX = 128;
constexpr std::size_t HASH_SIZE = 32;

struct AccessListData {
    std::array<uint8_t, HASH_SIZE> version{};
    std::array<std::array<uint8_t, HASH_SIZE>, ACCESS_LIST_MAX> hashes{};
    std::size_t count = 0;
};
