#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include <Preferences.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

#include "AccessList.h"
#include "CacheBlob.h"

enum class CacheResult : uint8_t {
    ALLOWED,
    DENIED,
    UNAVAILABLE,
};

class AccessCache {
  public:
    void begin(const char* deviceId);
    [[nodiscard]] bool isLoaded() const;
    [[nodiscard]] CacheResult check(const char* uid);
    bool replace(const AccessListData& list);
    void versionHex(char* out, std::size_t size);

  private:
    bool loadSlot(uint8_t slot);
    bool saveSlot(uint8_t slot, const AccessListData& list);

    SemaphoreHandle_t m_mutex = nullptr;
    Preferences m_preferences;
    bool m_preferencesOpen = false;
    char m_deviceId[51] = {};
    std::array<uint8_t, HASH_SIZE> m_deviceIdHash{};
    std::array<std::array<uint8_t, HASH_SIZE>, ACCESS_LIST_MAX> m_hashes[2]{};
    std::array<uint8_t, cache_blob::MAX_BLOB_SIZE> m_blob{};
    std::size_t m_counts[2] = {};
    std::array<uint8_t, HASH_SIZE> m_version{};
    uint8_t m_active = 0;
    bool m_loaded = false;
};
