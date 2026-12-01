#include "Crypto.h"

#include <cstring>

#include <psa/crypto.h>

namespace {

constexpr char UID_DOMAIN[] = "rfid-access-v1:";

bool ensureCrypto() {
    static const bool initialized = psa_crypto_init() == PSA_SUCCESS;
    return initialized;
}

int hexValue(char value) {
    if (value >= '0' && value <= '9') {
        return value - '0';
    }
    if (value >= 'a' && value <= 'f') {
        return value - 'a' + 10;
    }
    if (value >= 'A' && value <= 'F') {
        return value - 'A' + 10;
    }
    return -1;
}

} // namespace

namespace crypto {

void sha256(const uint8_t* data, std::size_t size, uint8_t out[32]) {
    if (!ensureCrypto()) {
        std::memset(out, 0, 32);
        return;
    }

    psa_hash_operation_t operation = PSA_HASH_OPERATION_INIT;
    psa_hash_setup(&operation, PSA_ALG_SHA_256);
    psa_hash_update(&operation, data, size);
    std::size_t outputLength = 0;
    psa_hash_finish(&operation, out, 32, &outputLength);
    psa_hash_abort(&operation);
}

void sha256DeviceId(const char* deviceId, uint8_t out[32]) {
    sha256(reinterpret_cast<const uint8_t*>(deviceId), std::strlen(deviceId), out);
}

void sha256Uid(const char* deviceId, const char* uid, uint8_t out[32]) {
    if (!ensureCrypto()) {
        std::memset(out, 0, 32);
        return;
    }

    psa_hash_operation_t operation = PSA_HASH_OPERATION_INIT;
    psa_hash_setup(&operation, PSA_ALG_SHA_256);
    psa_hash_update(
        &operation, reinterpret_cast<const uint8_t*>(UID_DOMAIN), sizeof(UID_DOMAIN) - 1);
    psa_hash_update(&operation, reinterpret_cast<const uint8_t*>(deviceId), std::strlen(deviceId));
    psa_hash_update(&operation, reinterpret_cast<const uint8_t*>(":"), 1);
    psa_hash_update(&operation, reinterpret_cast<const uint8_t*>(uid), std::strlen(uid));
    std::size_t outputLength = 0;
    psa_hash_finish(&operation, out, 32, &outputLength);
    psa_hash_abort(&operation);
}

bool hexToBytes(const char* hex, uint8_t* out, std::size_t outSize) {
    if (hex == nullptr || std::strlen(hex) != outSize * 2) {
        return false;
    }
    for (std::size_t i = 0; i < outSize; ++i) {
        const int high = hexValue(hex[i * 2]);
        const int low = hexValue(hex[i * 2 + 1]);
        if (high < 0 || low < 0) {
            return false;
        }
        out[i] = static_cast<uint8_t>((high << 4) | low);
    }
    return true;
}

void bytesToHex(const uint8_t* bytes, std::size_t size, char* out, std::size_t outSize) {
    if (outSize < size * 2 + 1) {
        if (outSize > 0) {
            out[0] = '\0';
        }
        return;
    }
    constexpr char DIGITS[] = "0123456789abcdef";
    for (std::size_t i = 0; i < size; ++i) {
        out[i * 2] = DIGITS[bytes[i] >> 4];
        out[i * 2 + 1] = DIGITS[bytes[i] & 0x0F];
    }
    out[size * 2] = '\0';
}

} // namespace crypto
