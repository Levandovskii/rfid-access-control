#include "AccessCache.h"

#include <algorithm>
#include <array>
#include <cstring>

#include <Arduino.h>
#include <esp_log.h>

#include "Crypto.h"

void AccessCache::begin(const char* deviceId) {
    std::strncpy(m_deviceId, deviceId, sizeof(m_deviceId) - 1);
    crypto::sha256DeviceId(m_deviceId, m_deviceIdHash.data());
    m_mutex = xSemaphoreCreateMutex();
    if (m_mutex == nullptr) {
        ESP_LOGE("cache", "mutex creation failed");
        return;
    }
    m_preferencesOpen = m_preferences.begin("access", false);
    if (!m_preferencesOpen) {
        ESP_LOGE("cache", "nvs open failed");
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

    std::array<uint8_t, HASH_SIZE> hash{};
    crypto::sha256Uid(m_deviceId, uid, hash.data());

    if (xSemaphoreTake(m_mutex, pdMS_TO_TICKS(10)) != pdTRUE) {
        return CacheResult::UNAVAILABLE;
    }

    const bool loaded = m_loaded;
    const uint8_t active = m_active;
    const std::size_t count = m_counts[active];
    bool found = false;
    if (loaded) {
        const auto begin = m_hashes[active].begin();
        const auto end = begin + count;
        found = std::binary_search(begin, end, hash, [](const auto& left, const auto& right) {
            return std::memcmp(left.data(), right.data(), HASH_SIZE) < 0;
        });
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
    if (m_preferencesOpen && m_preferences.putUChar("active", next) != 1) {
        ESP_LOGE("cache", "active slot marker write failed slot=%u", static_cast<unsigned>(next));
        return false;
    }

    if (xSemaphoreTake(m_mutex, pdMS_TO_TICKS(50)) != pdTRUE) {
        return false;
    }
    std::memcpy(m_hashes[next].data(), list.hashes.data(), list.count * HASH_SIZE);
    m_counts[next] = list.count;
    std::memcpy(m_version.data(), list.version.data(), HASH_SIZE);
    m_active = next;
    m_loaded = true;
    xSemaphoreGive(m_mutex);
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
        crypto::bytesToHex(m_version.data(), HASH_SIZE, out, size);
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
    return cache_blob::decode(
        m_blob.data(), size, m_deviceIdHash, m_version, m_hashes[slot], m_counts[slot]);
}

bool AccessCache::saveSlot(uint8_t slot, const AccessListData& list) {
    if (!m_preferencesOpen || slot > 1) {
        return false;
    }

    const std::size_t size = cache_blob::encode(
        m_deviceIdHash, list.version, list.hashes, list.count, m_blob.data(), m_blob.size());
    if (size == 0) {
        return false;
    }

    const char* key = slot == 0 ? "list_a" : "list_b";
    return m_preferences.putBytes(key, m_blob.data(), size) == size;
}
