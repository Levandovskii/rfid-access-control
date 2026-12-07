#include "AccessController.h"

#include <cstring>

#include <Arduino.h>
#include <esp_log.h>

namespace {

constexpr const char* TAG = "access";

const char* toString(OfflineCause cause) {
    switch (cause) {
    case OfflineCause::WIFI_DOWN:
        return "wifi-down";
    case OfflineCause::SERVER_UNAVAILABLE:
        return "server-unavailable";
    case OfflineCause::TIMEOUT:
        return "timeout";
    case OfflineCause::QUEUE_FULL:
        return "queue-full";
    }
    return "unknown";
}

} // namespace

AccessController::AccessController(RfidReader& reader, Indicator& indicator, Lock& lock,
                                   AccessCache& cache, OfflineJournal& journal, SharedState& shared,
                                   QueueHandle_t requestQueue, QueueHandle_t resultQueue,
                                   QueueHandle_t commandQueue)
    : m_reader(reader), m_indicator(indicator), m_lock(lock), m_cache(cache), m_journal(journal),
      m_shared(shared), m_requestQueue(requestQueue), m_resultQueue(resultQueue),
      m_commandQueue(commandQueue) {
}

void AccessController::update() {
    m_lock.update();
    m_indicator.setUnlocked(m_lock.isOpen());
    m_indicator.update();
    handleResult();
    handleCommand();
    handleTimeout();
    if (!m_lock.isOpen()) {
        handleCard();
    }
}

void AccessController::handleCard() {
    if (m_waiting || m_cooldown.isRunning()) {
        return;
    }

    const std::optional<RfidUid> uid = m_reader.readUid();
    if (!uid.has_value()) {
        return;
    }
    m_cooldown.start(config::CARD_COOLDOWN_MS);
    ESP_LOGD(TAG, "card uid=%s", uid->value);

    if (!m_shared.wifiConnected.load()) {
        handleOffline(uid->value, OfflineCause::WIFI_DOWN);
        return;
    }

    if (m_nextRequestId == 0) {
        m_nextRequestId = 1;
    }
    const uint32_t requestId = m_nextRequestId;
    m_nextRequestId = (m_nextRequestId == UINT32_MAX) ? 1 : m_nextRequestId + 1;

    AccessRequest request{};
    request.requestId = requestId;
    std::strncpy(request.uid, uid->value, UID_TEXT_CAPACITY - 1);
    if (xQueueSend(m_requestQueue, &request, 0) != pdTRUE) {
        ESP_LOGW(TAG, "request-queue full uid=%s", uid->value);
        handleOffline(uid->value, OfflineCause::QUEUE_FULL);
        return;
    }

    m_pendingRequestId = requestId;
    std::strncpy(m_pendingUid, uid->value, UID_TEXT_CAPACITY - 1);
    m_waiting = true;
    m_timeout.start(config::ACCESS_RESPONSE_TIMEOUT_MS);
}

void AccessController::handleResult() {
    AccessResult result{};
    if (xQueueReceive(m_resultQueue, &result, 0) != pdTRUE) {
        return;
    }
    if (!m_waiting || result.requestId != m_pendingRequestId) {
        return;
    }
    if (std::strncmp(result.uid, m_pendingUid, UID_TEXT_CAPACITY) != 0) {
        return;
    }

    m_waiting = false;
    m_timeout.stop();
    switch (result.status) {
    case AccessStatus::ALLOWED:
        ESP_LOGI(TAG, "uid=%s decision=granted source=online request=%u", result.uid,
                 static_cast<unsigned>(result.requestId));
        m_lock.open(config::UNLOCK_DURATION_MS);
        m_indicator.showGranted();
        break;
    case AccessStatus::DENIED:
        ESP_LOGI(TAG, "uid=%s decision=denied source=online request=%u", result.uid,
                 static_cast<unsigned>(result.requestId));
        m_indicator.showDenied();
        break;
    case AccessStatus::UNAVAILABLE:
        handleOffline(result.uid, OfflineCause::SERVER_UNAVAILABLE);
        break;
    }
}

void AccessController::handleOffline(const char* uid, OfflineCause cause) {
    switch (m_cache.check(uid)) {
    case CacheResult::ALLOWED:
        ESP_LOGI(TAG, "uid=%s decision=granted source=offline cause=%s reason=local_allowed", uid,
                 toString(cause));
        m_journal.add(uid, OfflineDecision::ALLOWED, OfflineReason::LOCAL_ALLOWED);
        m_lock.open(config::UNLOCK_DURATION_MS);
        m_indicator.showGranted();
        break;
    case CacheResult::DENIED:
        ESP_LOGI(TAG, "uid=%s decision=denied source=offline cause=%s reason=unknown_uid", uid,
                 toString(cause));
        m_journal.add(uid, OfflineDecision::DENIED, OfflineReason::UNKNOWN_UID);
        m_indicator.showDenied();
        break;
    case CacheResult::UNAVAILABLE:
        ESP_LOGE(TAG, "uid=%s decision=error source=offline cause=%s reason=cache_unavailable",
                 uid, toString(cause));
        m_journal.add(uid, OfflineDecision::ERROR, OfflineReason::CACHE_UNAVAILABLE);
        m_indicator.showError();
        break;
    }
}

void AccessController::handleCommand() {
    RemoteOpenCommand command{};
    if (xQueueReceive(m_commandQueue, &command, 0) != pdTRUE) {
        return;
    }
    if (m_lock.isOpen()) {
        ESP_LOGW(TAG, "remote-open command=%u ignored=lock-open",
                 static_cast<unsigned>(command.commandId));
        return;
    }
    if (command.durationMs < 100 || command.durationMs > config::MAX_UNLOCK_DURATION_MS) {
        ESP_LOGW(TAG, "remote-open command=%u rejected=duration value=%u",
                 static_cast<unsigned>(command.commandId),
                 static_cast<unsigned>(command.durationMs));
        m_indicator.showError();
        return;
    }

    m_waiting = false;
    m_timeout.stop();
    ESP_LOGI(TAG, "remote-open command=%u duration=%u", static_cast<unsigned>(command.commandId),
             static_cast<unsigned>(command.durationMs));
    m_lock.open(command.durationMs);
    m_indicator.showGranted();
}

void AccessController::handleTimeout() {
    if (m_waiting && !m_timeout.isRunning()) {
        m_waiting = false;
        handleOffline(m_pendingUid, OfflineCause::TIMEOUT);
    }
}
