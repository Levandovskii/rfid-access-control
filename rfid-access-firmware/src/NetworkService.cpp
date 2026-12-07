#include "NetworkService.h"

#include <cstring>

#include <Arduino.h>
#include <esp_log.h>

NetworkService::NetworkService(WifiConnection& wifi, ApiClient& api, AccessCache& cache,
                               OfflineJournal& journal, SharedState& shared,
                               QueueHandle_t requestQueue, QueueHandle_t resultQueue,
                               QueueHandle_t commandQueue)
    : m_wifi(wifi), m_api(api), m_cache(cache), m_journal(journal), m_shared(shared),
      m_requestQueue(requestQueue), m_resultQueue(resultQueue), m_commandQueue(commandQueue) {
}

void NetworkService::begin() {
    m_wifi.begin();
}

void NetworkService::update() {
    m_wifi.update();
    const bool wifiConnected = m_wifi.isConnected();
    const bool reconnected = wifiConnected && !m_wasWifiConnected;
    if (reconnected || (wifiConnected && m_resolveInterval.isDue())) {
        m_api.resolveServer();
    }
    if (reconnected) {
        m_listDirty = true;
    }
    m_wasWifiConnected = wifiConnected;
    m_shared.wifiConnected.store(wifiConnected);

    if (handleAccessRequests()) {
        return;
    }
    if (!wifiConnected) {
        return;
    }
    if (handleAccessList()) {
        return;
    }
    if (!m_backoff.isRunning() && pollCommands()) {
        return;
    }
    sendJournal();
}

bool NetworkService::handleAccessRequests() {
    AccessRequest request{};
    if (xQueueReceive(m_requestQueue, &request, 0) != pdTRUE) {
        return false;
    }
    handleAccessRequest(request);
    return true;
}

void NetworkService::handleAccessRequest(const AccessRequest& request) {
    if (!m_wifi.isConnected()) {
        sendResult(request, AccessStatus::UNAVAILABLE);
        return;
    }

    const CheckResult result = m_api.checkAccess(String(request.uid));
    switch (result.status) {
    case CheckStatus::ALLOWED:
        sendResult(request, AccessStatus::ALLOWED);
        break;
    case CheckStatus::DENIED:
        sendResult(request, AccessStatus::DENIED);
        break;
    case CheckStatus::FAILED:
        sendResult(request, AccessStatus::UNAVAILABLE);
        break;
    }
}

bool NetworkService::handleAccessList() {
    if (!m_listDirty && m_cache.isLoaded() && !m_listInterval.isDue()) {
        return false;
    }
    if (m_listBackoff.isRunning()) {
        return false;
    }

    char version[65] = {};
    m_cache.versionHex(version, sizeof(version));
    const AccessListStatus status = m_api.fetchAccessList(version, m_list);
    switch (status) {
    case AccessListStatus::UPDATED:
        if (m_cache.replace(m_list)) {
            ESP_LOGI("net", "access-list updated cards=%u", static_cast<unsigned>(m_list.count));
            m_listDirty = false;
            m_listInterval.reset();
        } else {
            ESP_LOGE("net", "access-list store failed");
            m_listDirty = true;
            m_listBackoff.start(30000);
        }
        break;
    case AccessListStatus::NOT_MODIFIED:
        m_listDirty = false;
        m_listInterval.reset();
        break;
    case AccessListStatus::FAILED:
        m_listDirty = true;
        m_listBackoff.start(30000);
        break;
    }
    return true;
}

bool NetworkService::pollCommands() {
    if (!m_pollInterval.isDue()) {
        return false;
    }

    const PollResult result = m_api.pollCommand();
    switch (result.status) {
    case PollStatus::COMMAND:
        if (result.command.type != "open") {
            ESP_LOGW("net", "unsupported-command type=%s", result.command.type.c_str());
            return true;
        }
        if (result.command.durationMs < 100 ||
            result.command.durationMs > config::MAX_UNLOCK_DURATION_MS) {
            ESP_LOGW("net", "command rejected duration=%u",
                 static_cast<unsigned>(result.command.durationMs));
            return true;
        }
        {
            const RemoteOpenCommand command{
                .commandId = result.command.id,
                .durationMs = result.command.durationMs,
            };
            if (xQueueSend(m_commandQueue, &command, 0) != pdTRUE) {
                ESP_LOGW("net", "command-queue full");
            }
        }
        return true;
    case PollStatus::NO_COMMAND:
        return true;
    case PollStatus::FAILED:
        m_backoff.start(config::COMMAND_BACKOFF_MS);
        return true;
    }
    return true;
}

bool NetworkService::sendJournal() {
    if (!m_journal.hasEvents() || m_journalBackoff.isRunning()) {
        return false;
    }

    OfflineEvent batch[10] = {};
    const std::size_t count = m_journal.snapshot(batch, 10);
    if (count == 0) {
        return false;
    }

    char bootId[17] = {};
    m_journal.bootId(bootId, sizeof(bootId));
    const EventUploadStatus status = m_api.sendEvents(bootId, batch, count);
    if (status == EventUploadStatus::OK) {
        m_journal.ackThrough(batch[count - 1].eventId);
        ESP_LOGI("net", "offline-events uploaded count=%u", static_cast<unsigned>(count));
        return true;
    }
    if (status == EventUploadStatus::REJECTED) {
        m_journal.ackThrough(batch[count - 1].eventId);
        ESP_LOGW("net", "offline-events rejected count=%u", static_cast<unsigned>(count));
        return true;
    }

    m_journalBackoff.start(30000);
    return true;
}

void NetworkService::sendResult(const AccessRequest& request, AccessStatus status) {
    AccessResult result{};
    result.requestId = request.requestId;
    result.status = status;
    std::strncpy(result.uid, request.uid, UID_TEXT_CAPACITY - 1);
    if (xQueueSend(m_resultQueue, &result, 0) != pdTRUE) {
        ESP_LOGW("net", "result-queue full");
    }
}
