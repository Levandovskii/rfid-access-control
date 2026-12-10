#pragma once

#include <cstddef>
#include <cstdint>

#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

#include "JournalCore.h"

const char* offlineDecisionName(OfflineDecision decision);
const char* offlineReasonName(OfflineReason reason);

class OfflineJournal {
  public:
    static constexpr std::size_t CAPACITY = JournalRing::CAPACITY;

    void begin();
    void add(const char* uid, OfflineDecision decision, OfflineReason reason);
    [[nodiscard]] std::size_t snapshot(OfflineEvent* out, std::size_t max) const;
    void ackThrough(uint32_t lastEventId);
    [[nodiscard]] bool hasEvents() const;
    void bootId(char* out, std::size_t size) const;

  private:
    mutable SemaphoreHandle_t m_mutex = nullptr;
    JournalRing m_ring;
    bool m_overflowReported = false;
    char m_bootId[17] = {};
};
