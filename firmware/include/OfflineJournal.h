#pragma once

#include <cstddef>
#include <cstdint>

#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

#include "AppMessages.h"

enum class OfflineDecision : uint8_t {
    ALLOWED,
    DENIED,
    ERROR,
};

enum class OfflineReason : uint8_t {
    LOCAL_ALLOWED,
    UNKNOWN_UID,
    CACHE_UNAVAILABLE,
};

struct OfflineEvent {
    uint32_t eventId;
    uint32_t uptimeMs;
    char uid[UID_TEXT_CAPACITY];
    OfflineDecision decision;
    OfflineReason reason;
};

const char* offlineDecisionName(OfflineDecision decision);
const char* offlineReasonName(OfflineReason reason);

class OfflineJournal {
  public:
    static constexpr std::size_t CAPACITY = 64;

    void begin();
    void add(const char* uid, OfflineDecision decision, OfflineReason reason);
    [[nodiscard]] std::size_t snapshot(OfflineEvent* out, std::size_t max) const;
    void ackThrough(uint32_t lastEventId);
    [[nodiscard]] bool hasEvents() const;
    [[nodiscard]] std::size_t count() const;
    [[nodiscard]] std::size_t dropped() const;
    void bootId(char* out, std::size_t size) const;

  private:
    mutable SemaphoreHandle_t m_mutex = nullptr;
    OfflineEvent m_events[CAPACITY] = {};
    std::size_t m_head = 0;
    std::size_t m_count = 0;
    std::size_t m_dropped = 0;
    uint32_t m_nextEventId = 1;
    char m_bootId[17] = {};
};
