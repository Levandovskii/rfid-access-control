#include "ApiClient.h"

#include <algorithm>

#include <ArduinoJson.h>

#include "Crypto.h"

namespace {

CheckResult failedResult() {
    return {.status = CheckStatus::FAILED};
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
    const JsonVariant allowed = response["allowed"];
    if (!allowed.is<bool>()) {
        Serial.println("Access check failed, missing allowed flag");
        return failedResult();
    }
    return {.status = allowed.as<bool>() ? CheckStatus::ALLOWED : CheckStatus::DENIED};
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
    const JsonVariant duration = response["durationMs"];
    if (id == 0 || type.isEmpty() || !duration.is<uint32_t>() || duration.as<uint32_t>() == 0) {
        Serial.println("Command poll failed, incomplete command");
        return {.status = PollStatus::FAILED, .command = {}};
    }
    const uint32_t durationMs = duration.as<uint32_t>();
    return {
        .status = PollStatus::COMMAND,
        .command = {.id = id, .type = type, .durationMs = durationMs},
    };
}

AccessListStatus ApiClient::fetchAccessList(const char* currentVersion, AccessListData& out) {
    String path = "/api/device/access-list";
    if (currentVersion != nullptr && currentVersion[0] != '\0') {
        path += "?currentVersion=";
        path += currentVersion;
    }

    HTTPClient http;
    if (!prepare(http, path)) {
        return AccessListStatus::FAILED;
    }
    const int statusCode = http.GET();
    const String payload = statusCode == HTTP_CODE_OK ? http.getString() : String();
    http.end();
    if (statusCode == HTTP_CODE_NO_CONTENT) {
        return AccessListStatus::NOT_MODIFIED;
    }
    if (statusCode != HTTP_CODE_OK) {
        Serial.printf("Access list failed, HTTP %d\n", statusCode);
        return AccessListStatus::FAILED;
    }

    JsonDocument response;
    if (deserializeJson(response, payload)) {
        Serial.println("Access list failed, invalid JSON");
        return AccessListStatus::FAILED;
    }
    const char* version = response["version"].as<const char*>();
    if (version == nullptr ||
        !crypto::hexToBytes(version, out.version.data(), out.version.size())) {
        Serial.println("Access list failed, invalid version");
        return AccessListStatus::FAILED;
    }

    JsonArray hashes = response["hashes"].as<JsonArray>();
    if (hashes.isNull() || hashes.size() > ACCESS_LIST_MAX) {
        Serial.println("Access list failed, invalid hash array");
        return AccessListStatus::FAILED;
    }

    out.count = 0;
    for (JsonVariant value : hashes) {
        const char* hex = value.as<const char*>();
        if (hex == nullptr || !crypto::hexToBytes(hex, out.hashes[out.count].data(), HASH_SIZE)) {
            Serial.println("Access list failed, invalid hash");
            return AccessListStatus::FAILED;
        }
        ++out.count;
    }
    std::sort(out.hashes.begin(), out.hashes.begin() + out.count);
    return AccessListStatus::UPDATED;
}

EventUploadStatus ApiClient::sendEvents(const char* bootId, uint32_t sentUptimeMs,
                                        const OfflineEvent* events, std::size_t count) {
    JsonDocument request;
    request["bootId"] = bootId;
    request["sentUptimeMs"] = sentUptimeMs;
    JsonArray items = request["events"].to<JsonArray>();
    for (std::size_t i = 0; i < count; ++i) {
        JsonObject item = items.add<JsonObject>();
        item["eventId"] = events[i].eventId;
        item["uid"] = events[i].uid;
        item["decision"] = offlineDecisionName(events[i].decision);
        item["reason"] = offlineReasonName(events[i].reason);
        item["uptimeMs"] = events[i].uptimeMs;
    }

    String body;
    serializeJson(request, body);
    HTTPClient http;
    if (!prepare(http, "/api/device/events")) {
        return EventUploadStatus::FAILED;
    }
    const int statusCode = http.POST(body);
    http.end();
    if (statusCode == HTTP_CODE_OK) {
        return EventUploadStatus::OK;
    }
    Serial.printf("Event upload failed, HTTP %d\n", statusCode);
    if (statusCode == HTTP_CODE_BAD_REQUEST || statusCode == HTTP_CODE_CONFLICT) {
        return EventUploadStatus::REJECTED;
    }
    return EventUploadStatus::FAILED;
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
