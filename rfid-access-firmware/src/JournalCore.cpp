#include "JournalCore.h"

#include <algorithm>
#include <cstdio>
#include <cstring>

void formatBootId(uint64_t value, char* out, std::size_t size) {
    if (out == nullptr || size == 0) {
        return;
    }
    std::snprintf(out, size, "%016llx", static_cast<unsigned long long>(value));
}

JournalAddStatus JournalRing::add(uint32_t uptimeMs, const char* uid, OfflineDecision decision,
                                  OfflineReason reason) {
    bool dropped = false;
    if (m_count == CAPACITY) {
        m_head = (m_head + 1) % CAPACITY;
        --m_count;
        dropped = true;
    }

    const std::size_t index = (m_head + m_count) % CAPACITY;
    OfflineEvent& event = m_events[index];
    event.eventId = m_nextEventId++;
    event.uptimeMs = uptimeMs;
    std::strncpy(event.uid, uid, UID_TEXT_CAPACITY - 1);
    event.uid[UID_TEXT_CAPACITY - 1] = '\0';
    event.decision = decision;
    event.reason = reason;
    ++m_count;
    return dropped ? JournalAddStatus::STORED_DROPPED_OLDEST : JournalAddStatus::STORED;
}

std::size_t JournalRing::snapshot(OfflineEvent* out, std::size_t max) const {
    if (out == nullptr) {
        return 0;
    }

    const std::size_t count = std::min(max, m_count);
    for (std::size_t i = 0; i < count; ++i) {
        out[i] = m_events[(m_head + i) % CAPACITY];
    }
    return count;
}

void JournalRing::ackThrough(uint32_t lastEventId) {
    while (m_count > 0 && m_events[m_head].eventId <= lastEventId) {
        m_head = (m_head + 1) % CAPACITY;
        --m_count;
    }
}

bool JournalRing::hasEvents() const {
    return m_count > 0;
}

std::size_t JournalRing::size() const {
    return m_count;
}
