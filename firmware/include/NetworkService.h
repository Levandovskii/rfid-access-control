#pragma once

#include <cstdint>

#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>

#include "ApiClient.h"
#include "AppMessages.h"
#include "Config.h"
#include "Timer.h"
#include "WifiConnection.h"

class NetworkService {
  public:
    NetworkService(WifiConnection& wifi, ApiClient& api, QueueHandle_t requestQueue,
                   QueueHandle_t resultQueue, QueueHandle_t commandQueue,
                   QueueHandle_t statusQueue);
    void begin();
    void update();

  private:
    void publishStatus();
    void handleAccessRequests();
    void handleAccessRequest(const AccessRequest& request);
    void pollCommands();
    void sendResult(const AccessRequest& request, AccessStatus status);

    WifiConnection& m_wifi;
    ApiClient& m_api;
    QueueHandle_t m_requestQueue;
    QueueHandle_t m_resultQueue;
    QueueHandle_t m_commandQueue;
    QueueHandle_t m_statusQueue;
    Interval m_pollInterval{config::COMMAND_POLL_INTERVAL_MS};
    Timer m_backoff;
    bool m_serverReachable = false;
    uint32_t m_lastSuccessMs = 0;
};
