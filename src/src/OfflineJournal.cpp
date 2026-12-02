#include "OfflineJournal.h"

#include <algorithm>
#include <cstdio>
#include <cstring>

#include <Arduino.h>
#include <esp_random.h>

const char* offlineDecisionName(OfflineDecision decision) {
    switch (decision) {
    case OfflineDecision::ALLOWED:
        return "allowed";
    case OfflineDecision::DENIED:
        return "denied";
    case OfflineDecision::ERROR:
        return "error";
    }
    return "error";
}

const char* offlineReasonName(OfflineReason reason) {
    switch (reason) {
    case OfflineReason::LOCAL_ALLOWED:
        return "local_allowed";
    case OfflineReason::UNKNOWN_UID:
        return "unknown_uid";
    case OfflineReason::CACHE_UNAVAILABLE:
        return "cache_unavailable";
    }
    return "cache_unavailable";
}

void OfflineJournal::begin() {
    m_mutex = xSemaphoreCreateMutex();
    const uint64_t value = (static_cast<uint64_t>(esp_random()) << 32) | esp_random();
    std::snprintf(m_bootId, sizeof(m_bootId), "%016llx", static_cast<unsigned long long>(value));
}

void OfflineJournal::add(const char* uid, OfflineDecision decision, OfflineReason reason) {
    if (m_mutex == nullptr || xSemaphoreTake(m_mutex, pdMS_TO_TICKS(10)) != pdTRUE) {
        return;
    }

    if (m_count == CAPACITY) {
        m_head = (m_head + 1) % CAPACITY;
        --m_count;
        ++m_dropped;
    }

    const std::size_t index = (m_head + m_count) % CAPACITY;
    OfflineEvent& event = m_events[index];
    event.eventId = m_nextEventId++;
    event.uptimeMs = millis();
    std::strncpy(event.uid, uid, UID_TEXT_CAPACITY - 1);
    event.uid[UID_TEXT_CAPACITY - 1] = '\0';
    event.decision = decision;
    event.reason = reason;
    ++m_count;
    xSemaphoreGive(m_mutex);
}

std::size_t OfflineJournal::snapshot(OfflineEvent* out, std::size_t max) const {
    if (m_mutex == nullptr || out == nullptr ||
        xSemaphoreTake(m_mutex, pdMS_TO_TICKS(10)) != pdTRUE) {
        return 0;
    }

    const std::size_t count = std::min(max, m_count);
    for (std::size_t i = 0; i < count; ++i) {
        out[i] = m_events[(m_head + i) % CAPACITY];
    }
    xSemaphoreGive(m_mutex);
    return count;
}

void OfflineJournal::ackThrough(uint32_t lastEventId) {
    if (m_mutex == nullptr || xSemaphoreTake(m_mutex, pdMS_TO_TICKS(10)) != pdTRUE) {
        return;
    }

    while (m_count > 0 && m_events[m_head].eventId <= lastEventId) {
        m_head = (m_head + 1) % CAPACITY;
        --m_count;
    }
    xSemaphoreGive(m_mutex);
}

bool OfflineJournal::hasEvents() const {
    if (m_mutex == nullptr || xSemaphoreTake(m_mutex, pdMS_TO_TICKS(10)) != pdTRUE) {
        return false;
    }
    const bool hasEvents = m_count > 0;
    xSemaphoreGive(m_mutex);
    return hasEvents;
}

std::size_t OfflineJournal::count() const {
    if (m_mutex == nullptr || xSemaphoreTake(m_mutex, pdMS_TO_TICKS(10)) != pdTRUE) {
        return 0;
    }
    const std::size_t value = m_count;
    xSemaphoreGive(m_mutex);
    return value;
}

std::size_t OfflineJournal::dropped() const {
    if (m_mutex == nullptr || xSemaphoreTake(m_mutex, pdMS_TO_TICKS(10)) != pdTRUE) {
        return 0;
    }
    const std::size_t value = m_dropped;
    xSemaphoreGive(m_mutex);
    return value;
}

void OfflineJournal::bootId(char* out, std::size_t size) const {
    if (out == nullptr || size == 0) {
        return;
    }
    std::strncpy(out, m_bootId, size - 1);
    out[size - 1] = '\0';
}
