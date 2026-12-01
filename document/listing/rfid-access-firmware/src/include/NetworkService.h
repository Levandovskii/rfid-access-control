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
                   OfflineJournal& journal, QueueHandle_t requestQueue, QueueHandle_t resultQueue,
                   QueueHandle_t commandQueue, QueueHandle_t statusQueue);
    void begin();
    void update();

  private:
    void publishStatus();
    void handleAccessRequests();
    void handleAccessRequest(const AccessRequest& request);
    void handleAccessList();
    void pollCommands();
    void sendJournal();
    void sendResult(const AccessRequest& request, AccessStatus status);

    WifiConnection& m_wifi;
    ApiClient& m_api;
    AccessCache& m_cache;
    OfflineJournal& m_journal;
    QueueHandle_t m_requestQueue;
    QueueHandle_t m_resultQueue;
    QueueHandle_t m_commandQueue;
    QueueHandle_t m_statusQueue;
    Interval m_pollInterval{config::COMMAND_POLL_INTERVAL_MS};
    Interval m_listInterval{600000};
    Timer m_backoff;
    Timer m_listBackoff;
    Timer m_journalBackoff;
    AccessListData m_list;
    bool m_serverReachable = false;
    bool m_listDirty = true;
    bool m_wasWifiConnected = false;
    uint32_t m_lastSuccessMs = 0;
};
