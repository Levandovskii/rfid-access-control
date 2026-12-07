#pragma once

#include <cstdint>

#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>

#include "AccessCache.h"
#include "AppMessages.h"
#include "Config.h"
#include "Indicator.h"
#include "Lock.h"
#include "OfflineJournal.h"
#include "RfidReader.h"
#include "Timer.h"

enum class OfflineCause : uint8_t {
    WIFI_DOWN,
    SERVER_UNAVAILABLE,
    TIMEOUT,
    QUEUE_FULL,
};

class AccessController {
  public:
    AccessController(RfidReader& reader, Indicator& indicator, Lock& lock, AccessCache& cache,
                     OfflineJournal& journal, SharedState& shared, QueueHandle_t requestQueue,
                     QueueHandle_t resultQueue, QueueHandle_t commandQueue);
    void update();

  private:
    void handleCard();
    void handleResult();
    void handleCommand();
    void handleTimeout();
    void handleOffline(const char* uid, OfflineCause cause);

    RfidReader& m_reader;
    Indicator& m_indicator;
    Lock& m_lock;
    AccessCache& m_cache;
    OfflineJournal& m_journal;
    SharedState& m_shared;
    QueueHandle_t m_requestQueue;
    QueueHandle_t m_resultQueue;
    QueueHandle_t m_commandQueue;
    Timer m_cooldown;
    Timer m_timeout;
    uint32_t m_nextRequestId = 1;
    uint32_t m_pendingRequestId = 0;
    bool m_waiting = false;
    char m_pendingUid[UID_TEXT_CAPACITY] = {};
};
