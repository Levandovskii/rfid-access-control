#include "AccessController.h"

#include <cstring>

#include <Arduino.h>

AccessController::AccessController(RfidReader& reader, Indicator& indicator, Lock& lock,
                                   AccessCache& cache, OfflineJournal& journal,
                                   QueueHandle_t requestQueue, QueueHandle_t resultQueue,
                                   QueueHandle_t commandQueue, QueueHandle_t statusQueue)
    : m_reader(reader), m_indicator(indicator), m_lock(lock), m_cache(cache), m_journal(journal),
      m_requestQueue(requestQueue), m_resultQueue(resultQueue), m_commandQueue(commandQueue),
      m_statusQueue(statusQueue) {
}

void AccessController::update() {
    m_lock.update();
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
    Serial.printf("Card: %s\n", uid->value);

    NetworkStatus status{};
    if (xQueuePeek(m_statusQueue, &status, 0) != pdTRUE || !status.wifiConnected) {
        handleOffline(uid->value);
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
        Serial.println("Access request queue is full");
        handleOffline(uid->value);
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
        Serial.println("Access granted");
        m_lock.open(config::UNLOCK_DURATION_MS);
        m_indicator.showGranted();
        break;
    case AccessStatus::DENIED:
        Serial.println("Access denied");
        m_indicator.showDenied();
        break;
    case AccessStatus::UNAVAILABLE:
        Serial.println("Access unavailable");
        handleOffline(m_pendingUid);
        break;
    }
}

void AccessController::handleOffline(const char* uid) {
    switch (m_cache.check(uid)) {
    case CacheResult::ALLOWED:
        Serial.println("Offline access granted");
        m_journal.add(uid, OfflineDecision::ALLOWED, OfflineReason::LOCAL_ALLOWED);
        m_lock.open(config::UNLOCK_DURATION_MS);
        m_indicator.showGranted();
        break;
    case CacheResult::DENIED:
        Serial.println("Offline access denied");
        m_journal.add(uid, OfflineDecision::DENIED, OfflineReason::UNKNOWN_UID);
        m_indicator.showDenied();
        break;
    case CacheResult::UNAVAILABLE:
        Serial.println("Offline cache unavailable");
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
        Serial.println("Remote open ignored, lock is already open");
        return;
    }
    if (command.durationMs < 100 || command.durationMs > config::MAX_UNLOCK_DURATION_MS) {
        Serial.printf("Remote open rejected, duration %u\n",
                      static_cast<unsigned>(command.durationMs));
        m_indicator.showError();
        return;
    }

    m_waiting = false;
    m_timeout.stop();
    Serial.printf("Remote open command %u\n", static_cast<unsigned>(command.commandId));
    m_lock.open(command.durationMs);
    m_indicator.showGranted();
}

void AccessController::handleTimeout() {
    if (m_waiting && !m_timeout.isRunning()) {
        m_waiting = false;
        Serial.println("Access response timeout");
        handleOffline(m_pendingUid);
    }
}
