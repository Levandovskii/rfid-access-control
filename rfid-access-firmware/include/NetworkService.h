#pragma once

#include <cstdint>

#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>

#include "AccessCache.h"
#include "ApiClient.h"
#include "AppMessages.h"
#include "Config.h"
#include "OfflineJournal.h"
#include "Timer.h"
#include "WifiConnection.h"

class NetworkService {
  public:
    NetworkService(WifiConnection& wifi, ApiClient& api, AccessCache& cache,
                   OfflineJournal& journal, SharedState& shared, QueueHandle_t requestQueue,
                   QueueHandle_t resultQueue, QueueHandle_t commandQueue);
    void begin();
    void update();

  private:
    bool handleAccessRequests();
    void handleAccessRequest(const AccessRequest& request);
    bool handleAccessList();
    bool pollCommands();
    bool sendJournal();
    void sendResult(const AccessRequest& request, AccessStatus status);

    WifiConnection& m_wifi;
    ApiClient& m_api;
    AccessCache& m_cache;
    OfflineJournal& m_journal;
    SharedState& m_shared;
    QueueHandle_t m_requestQueue;
    QueueHandle_t m_resultQueue;
    QueueHandle_t m_commandQueue;
    Interval m_pollInterval{config::COMMAND_POLL_INTERVAL_MS};
    Interval m_listInterval{600000};
    Interval m_resolveInterval{300000};
    Timer m_backoff;
    Timer m_listBackoff;
    Timer m_journalBackoff;
    AccessListData m_list;
    bool m_listDirty = true;
    bool m_wasWifiConnected = false;
};
