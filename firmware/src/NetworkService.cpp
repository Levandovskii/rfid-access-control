#include "NetworkService.h"

#include <cstring>

#include <Arduino.h>

NetworkService::NetworkService(WifiConnection& wifi, ApiClient& api, QueueHandle_t requestQueue,
                               QueueHandle_t resultQueue, QueueHandle_t commandQueue,
                               QueueHandle_t statusQueue)
    : m_wifi(wifi), m_api(api), m_requestQueue(requestQueue), m_resultQueue(resultQueue),
      m_commandQueue(commandQueue), m_statusQueue(statusQueue) {
}

void NetworkService::begin() {
    m_wifi.begin();
}

void NetworkService::update() {
    m_wifi.update();
    const bool wifiConnected = m_wifi.isConnected();
    if (!wifiConnected) {
        m_serverReachable = false;
    }
    publishStatus();
    handleAccessRequests();
    if (wifiConnected && !m_backoff.isRunning()) {
        pollCommands();
    }
}

void NetworkService::publishStatus() {
    const NetworkStatus status{
        .wifiConnected = m_wifi.isConnected(),
        .serverReachable = m_serverReachable,
        .lastSuccessMs = m_lastSuccessMs,
    };
    xQueueOverwrite(m_statusQueue, &status);
}

void NetworkService::handleAccessRequests() {
    AccessRequest request{};
    while (xQueueReceive(m_requestQueue, &request, 0) == pdTRUE) {
        handleAccessRequest(request);
    }
}

void NetworkService::handleAccessRequest(const AccessRequest& request) {
    if (!m_wifi.isConnected()) {
        sendResult(request, AccessStatus::UNAVAILABLE);
        return;
    }

    const CheckResult result = m_api.checkAccess(String(request.uid));
    switch (result.status) {
    case CheckStatus::ALLOWED:
        m_serverReachable = true;
        m_lastSuccessMs = millis();
        sendResult(request, AccessStatus::ALLOWED);
        break;
    case CheckStatus::DENIED:
        m_serverReachable = true;
        m_lastSuccessMs = millis();
        sendResult(request, AccessStatus::DENIED);
        break;
    case CheckStatus::FAILED:
        m_serverReachable = false;
        sendResult(request, AccessStatus::UNAVAILABLE);
        break;
    }
}

void NetworkService::pollCommands() {
    if (!m_pollInterval.isDue()) {
        return;
    }

    const PollResult result = m_api.pollCommand();
    switch (result.status) {
    case PollStatus::COMMAND:
        m_serverReachable = true;
        m_lastSuccessMs = millis();
        if (result.command.type != "open") {
            Serial.printf("Unsupported command: %s\n", result.command.type.c_str());
            return;
        }
        if (result.command.durationMs < 100 ||
            result.command.durationMs > config::MAX_UNLOCK_DURATION_MS) {
            Serial.printf("Command rejected, duration %u\n",
                          static_cast<unsigned>(result.command.durationMs));
            return;
        }
        {
            const RemoteOpenCommand command{
                .commandId = result.command.id,
                .durationMs = result.command.durationMs,
            };
            if (xQueueSend(m_commandQueue, &command, 0) != pdTRUE) {
                Serial.println("Command queue is full");
            }
        }
        break;
    case PollStatus::NO_COMMAND:
        m_serverReachable = true;
        m_lastSuccessMs = millis();
        break;
    case PollStatus::FAILED:
        m_serverReachable = false;
        m_backoff.start(config::COMMAND_BACKOFF_MS);
        break;
    }
}

void NetworkService::sendResult(const AccessRequest& request, AccessStatus status) {
    AccessResult result{};
    result.requestId = request.requestId;
    result.status = status;
    std::strncpy(result.uid, request.uid, UID_TEXT_CAPACITY - 1);
    if (xQueueSend(m_resultQueue, &result, 0) != pdTRUE) {
        Serial.println("Access result queue is full");
    }
}
