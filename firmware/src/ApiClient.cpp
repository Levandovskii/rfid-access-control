#include "ApiClient.h"

#include <ArduinoJson.h>

namespace {

CheckResult failedResult() {
    return {.status = CheckStatus::FAILED, .userName = String()};
}

} // namespace

ApiClient::ApiClient(const ServerSettings& settings) : m_settings(settings) {
}

CheckResult ApiClient::checkAccess(const String& uid) {
    JsonDocument request;
    request["deviceId"] = m_settings.deviceId;
    request["uid"] = uid;
    String requestBody;
    serializeJson(request, requestBody);

    HTTPClient http;
    if (!prepare(http, "/api/access/check")) {
        return failedResult();
    }
    const int statusCode = http.POST(requestBody);
    const String payload = statusCode == HTTP_CODE_OK ? http.getString() : String();
    http.end();
    if (statusCode != HTTP_CODE_OK) {
        Serial.printf("Access check failed, HTTP %d\n", statusCode);
        return failedResult();
    }

    JsonDocument response;
    if (deserializeJson(response, payload)) {
        Serial.println("Access check failed, invalid JSON");
        return failedResult();
    }
    const bool allowed = response["allowed"] | false;
    return {
        .status = allowed ? CheckStatus::ALLOWED : CheckStatus::DENIED,
        .userName = String(response["name"] | ""),
    };
}

PollResult ApiClient::pollCommand() {
    HTTPClient http;
    if (!prepare(http, String("/api/device/commands?deviceId=") + m_settings.deviceId)) {
        return {.status = PollStatus::FAILED, .command = {}};
    }
    const int statusCode = http.GET();
    const String payload = statusCode == HTTP_CODE_OK ? http.getString() : String();
    http.end();
    if (statusCode == HTTP_CODE_NO_CONTENT) {
        return {.status = PollStatus::NO_COMMAND, .command = {}};
    }
    if (statusCode != HTTP_CODE_OK) {
        Serial.printf("Command poll failed, HTTP %d\n", statusCode);
        return {.status = PollStatus::FAILED, .command = {}};
    }

    JsonDocument response;
    if (deserializeJson(response, payload)) {
        Serial.println("Command poll failed, invalid JSON");
        return {.status = PollStatus::FAILED, .command = {}};
    }
    const uint32_t id = response["id"] | 0U;
    const String type = String(response["type"] | "");
    const uint32_t durationMs = response["durationMs"] | config::UNLOCK_DURATION_MS;
    if (id == 0 || type.isEmpty()) {
        Serial.println("Command poll failed, incomplete command");
        return {.status = PollStatus::FAILED, .command = {}};
    }
    return {
        .status = PollStatus::COMMAND,
        .command = {.id = id, .type = type, .durationMs = durationMs},
    };
}

bool ApiClient::prepare(HTTPClient& http, const String& path) {
    http.setConnectTimeout(config::HTTP_CONNECT_TIMEOUT_MS);
    http.setTimeout(config::HTTP_TIMEOUT_MS);
    if (!http.begin(m_client, String(m_settings.baseUrl) + path)) {
        return false;
    }
    http.addHeader("Content-Type", "application/json");
    http.addHeader("X-Api-Key", m_settings.apiKey);
    return true;
}
