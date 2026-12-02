#include "AccessCache.h"

#include <algorithm>
#include <array>
#include <cstring>

#include <Arduino.h>
#include <esp_crc.h>

#include "Crypto.h"

namespace {

constexpr uint32_t MAGIC = 0x52464944;
constexpr uint16_t FORMAT_VERSION = 1;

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

void AccessCache::begin(const char* deviceId) {
    std::strncpy(m_deviceId, deviceId, sizeof(m_deviceId) - 1);
    crypto::sha256DeviceId(m_deviceId, m_deviceIdHash);
    m_mutex = xSemaphoreCreateMutex();
    if (m_mutex == nullptr) {
        Serial.println("Access cache mutex creation failed");
        return;
    }
    m_preferencesOpen = m_preferences.begin("access", false);
    if (!m_preferencesOpen) {
        Serial.println("Access cache NVS open failed");
        return;
    }

    const uint8_t storedActive = m_preferences.getUChar("active", 0);
    if (storedActive <= 1 && loadSlot(storedActive)) {
        m_active = storedActive;
        m_loaded = true;
        return;
    }

    const uint8_t fallback = storedActive == 0 ? 1 : 0;
    if (loadSlot(fallback)) {
        m_active = fallback;
        m_loaded = true;
        m_preferences.putUChar("active", fallback);
        return;
    }

    m_loaded = false;
}

bool AccessCache::isLoaded() const {
    return m_loaded;
}

CacheResult AccessCache::check(const char* uid) {
    if (m_mutex == nullptr) {
        return CacheResult::UNAVAILABLE;
    }

    uint8_t hash[HASH_SIZE] = {};
    crypto::sha256Uid(m_deviceId, uid, hash);

    if (xSemaphoreTake(m_mutex, pdMS_TO_TICKS(10)) != pdTRUE) {
        return CacheResult::UNAVAILABLE;
    }

    const bool loaded = m_loaded;
    const uint8_t active = m_active;
    const std::size_t count = m_counts[active];
    bool found = false;
    if (loaded) {
        std::size_t low = 0;
        std::size_t high = count;
        while (low < high) {
            const std::size_t middle = (low + high) / 2;
            const int comparison = std::memcmp(m_hashes[active][middle], hash, HASH_SIZE);
            if (comparison < 0) {
                low = middle + 1;
            } else {
                high = middle;
            }
        }
        found = low < count && std::memcmp(m_hashes[active][low], hash, HASH_SIZE) == 0;
    }
    xSemaphoreGive(m_mutex);

    if (!loaded) {
        return CacheResult::UNAVAILABLE;
    }
    return found ? CacheResult::ALLOWED : CacheResult::DENIED;
}

bool AccessCache::replace(const AccessListData& list) {
    if (m_mutex == nullptr || list.count > ACCESS_LIST_MAX) {
        return false;
    }
    for (std::size_t i = 1; i < list.count; ++i) {
        if (std::memcmp(list.hashes[i - 1].data(), list.hashes[i].data(), HASH_SIZE) >= 0) {
            return false;
        }
    }

    const uint8_t next = m_active == 0 ? 1 : 0;
    if (!saveSlot(next, list)) {
        return false;
    }

    if (xSemaphoreTake(m_mutex, pdMS_TO_TICKS(50)) != pdTRUE) {
        return false;
    }
    std::memcpy(m_hashes[next], list.hashes.data(), list.count * HASH_SIZE);
    m_counts[next] = list.count;
    std::memcpy(m_version, list.version.data(), HASH_SIZE);
    m_active = next;
    m_loaded = true;
    xSemaphoreGive(m_mutex);

    if (m_preferencesOpen) {
        m_preferences.putUChar("active", next);
    }
    return true;
}

void AccessCache::versionHex(char* out, std::size_t size) {
    if (m_mutex == nullptr) {
        if (size > 0) {
            out[0] = '\0';
        }
        return;
    }
    if (xSemaphoreTake(m_mutex, pdMS_TO_TICKS(10)) != pdTRUE) {
        if (size > 0) {
            out[0] = '\0';
        }
        return;
    }
    if (m_loaded) {
        crypto::bytesToHex(m_version, HASH_SIZE, out, size);
    } else if (size > 0) {
        out[0] = '\0';
    }
    xSemaphoreGive(m_mutex);
}

bool AccessCache::loadSlot(uint8_t slot) {
    if (!m_preferencesOpen || slot > 1) {
        return false;
    }

    const char* key = slot == 0 ? "list_a" : "list_b";
    const std::size_t size = m_preferences.getBytes(key, m_blob.data(), m_blob.size());
    if (size < HEADER_SIZE) {
        return false;
    }

    if (readU32(m_blob.data(), 0) != MAGIC || readU16(m_blob.data(), 4) != FORMAT_VERSION) {
        return false;
    }
    const std::size_t count = readU16(m_blob.data(), 6);
    if (count > ACCESS_LIST_MAX || size != HEADER_SIZE + count * HASH_SIZE) {
        return false;
    }
    if (std::memcmp(m_blob.data() + 8, m_deviceIdHash, HASH_SIZE) != 0) {
        return false;
    }

    const uint32_t storedCrc = readU32(m_blob.data(), 72);
    uint32_t crc = esp_crc32_le(0, m_blob.data(), 72);
    crc = esp_crc32_le(crc, m_blob.data() + HEADER_SIZE, count * HASH_SIZE);
    if (crc != storedCrc) {
        return false;
    }

    std::memcpy(m_hashes[slot], m_blob.data() + HEADER_SIZE, count * HASH_SIZE);
    m_counts[slot] = count;
    std::memcpy(m_version, m_blob.data() + 40, HASH_SIZE);
    return true;
}

bool AccessCache::saveSlot(uint8_t slot, const AccessListData& list) {
    if (!m_preferencesOpen || slot > 1 || list.count > ACCESS_LIST_MAX) {
        return false;
    }

    writeU32(m_blob.data(), 0, MAGIC);
    writeU16(m_blob.data(), 4, FORMAT_VERSION);
    writeU16(m_blob.data(), 6, static_cast<uint16_t>(list.count));
    std::memcpy(m_blob.data() + 8, m_deviceIdHash, HASH_SIZE);
    std::memcpy(m_blob.data() + 40, list.version.data(), HASH_SIZE);
    if (list.count > 0) {
        std::memcpy(m_blob.data() + HEADER_SIZE, list.hashes.data(), list.count * HASH_SIZE);
    }

    uint32_t crc = esp_crc32_le(0, m_blob.data(), 72);
    crc = esp_crc32_le(crc, m_blob.data() + HEADER_SIZE, list.count * HASH_SIZE);
    writeU32(m_blob.data(), 72, crc);

    const char* key = slot == 0 ? "list_a" : "list_b";
    return m_preferences.putBytes(key, m_blob.data(), HEADER_SIZE + list.count * HASH_SIZE) ==
           HEADER_SIZE + list.count * HASH_SIZE;
}
