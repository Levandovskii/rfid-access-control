#pragma once

#include <cstddef>
#include <cstdint>

namespace crypto {

void sha256(const uint8_t* data, std::size_t size, uint8_t out[32]);
void sha256DeviceId(const char* deviceId, uint8_t out[32]);
void sha256Uid(const char* deviceId, const char* uid, uint8_t out[32]);
bool hexToBytes(const char* hex, uint8_t* out, std::size_t outSize);
void bytesToHex(const uint8_t* bytes, std::size_t size, char* out, std::size_t outSize);

} // namespace crypto
