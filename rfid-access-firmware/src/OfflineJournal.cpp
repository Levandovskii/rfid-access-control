#include "OfflineJournal.h"

#include <cstring>

#include <Arduino.h>
#include <esp_log.h>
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
    formatBootId(value, m_bootId, sizeof(m_bootId));
}

void OfflineJournal::add(const char* uid, OfflineDecision decision, OfflineReason reason) {
    if (m_mutex == nullptr || xSemaphoreTake(m_mutex, pdMS_TO_TICKS(10)) != pdTRUE) {
        return;
    }

    const JournalAddStatus status = m_ring.add(millis(), uid, decision, reason);
    if (status == JournalAddStatus::STORED_DROPPED_OLDEST && !m_overflowReported) {
        ESP_LOGW("journal", "overflow dropping oldest events");
        m_overflowReported = true;
    }
    xSemaphoreGive(m_mutex);
}

std::size_t OfflineJournal::snapshot(OfflineEvent* out, std::size_t max) const {
    if (m_mutex == nullptr || out == nullptr ||
        xSemaphoreTake(m_mutex, pdMS_TO_TICKS(10)) != pdTRUE) {
        return 0;
    }

    const std::size_t count = m_ring.snapshot(out, max);
    xSemaphoreGive(m_mutex);
    return count;
}

void OfflineJournal::ackThrough(uint32_t lastEventId) {
    if (m_mutex == nullptr || xSemaphoreTake(m_mutex, pdMS_TO_TICKS(10)) != pdTRUE) {
        return;
    }

    m_ring.ackThrough(lastEventId);
    if (m_ring.size() < CAPACITY) {
        m_overflowReported = false;
    }
    xSemaphoreGive(m_mutex);
}

bool OfflineJournal::hasEvents() const {
    if (m_mutex == nullptr || xSemaphoreTake(m_mutex, pdMS_TO_TICKS(10)) != pdTRUE) {
        return false;
    }
    const bool hasEvents = m_ring.hasEvents();
    xSemaphoreGive(m_mutex);
    return hasEvents;
}

void OfflineJournal::bootId(char* out, std::size_t size) const {
    if (out == nullptr || size == 0) {
        return;
    }
    std::strncpy(out, m_bootId, size - 1);
    out[size - 1] = '\0';
}
