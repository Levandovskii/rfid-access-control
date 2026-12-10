#pragma once

#include <cstddef>
#include <cstdint>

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

enum class JournalAddStatus : uint8_t {
    STORED,
    STORED_DROPPED_OLDEST,
};

void formatBootId(uint64_t value, char* out, std::size_t size);

class JournalRing {
  public:
    static constexpr std::size_t CAPACITY = 64;

    JournalAddStatus add(uint32_t uptimeMs, const char* uid, OfflineDecision decision,
                         OfflineReason reason);
    std::size_t snapshot(OfflineEvent* out, std::size_t max) const;
    void ackThrough(uint32_t lastEventId);
    [[nodiscard]] bool hasEvents() const;
    [[nodiscard]] std::size_t size() const;

  private:
    OfflineEvent m_events[CAPACITY] = {};
    std::size_t m_head = 0;
    std::size_t m_count = 0;
    uint32_t m_nextEventId = 1;
};
