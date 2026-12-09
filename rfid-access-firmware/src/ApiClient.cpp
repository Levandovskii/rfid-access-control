#include "ApiClient.h"

#include <algorithm>
#include <cstdio>

#include <Arduino.h>
#include <ArduinoJson.h>
#include <ESPmDNS.h>
#include <esp_log.h>

#include "Crypto.h"

namespace {

CheckResult failedResult() {
    return {.status = CheckStatus::FAILED};
}

} // namespace

ApiClient::ApiClient(const ServerSettings& settings)
    : m_settings(settings), m_baseUrl(settings.baseUrl) {
}

void ApiClient::resolveServer() {
    const char* configured = m_settings.mdnsHost;
    if (configured == nullptr || configured[0] == '\0') {
        m_baseUrl = m_settings.baseUrl;
        return;
    }
    const String host(configured);
    String bare = host;
    if (bare.endsWith(".local")) {
        bare = bare.substring(0, bare.length() - 6);
    }

    if (!m_mdnsStarted) {
        m_mdnsStarted = MDNS.begin("rfid-access");
        if (!m_mdnsStarted) {
            ESP_LOGW("net", "mdns init failed, using fallback");
            m_baseUrl = m_settings.baseUrl;
            return;
        }
    }

    IPAddress address = MDNS.queryHost(bare.c_str(), 500);
    if ((address[0] == 0 || address[0] == 127) && bare != host) {
        address = MDNS.queryHost(host.c_str(), 500);
    }
    if (address[0] == 0 || address[0] == 127) {
        ESP_LOGW("net", "mdns unusable address host=%s ip=%s, using fallback", host.c_str(),
                 address.toString().c_str());
        m_baseUrl = m_settings.baseUrl;
        return;
    }

    const uint16_t port = m_settings.port == 0 ? 5155 : m_settings.port;
    char buffer[64] = {};
    std::snprintf(buffer, sizeof(buffer), "http://%u.%u.%u.%u:%u",
                  static_cast<unsigned>(address[0]), static_cast<unsigned>(address[1]),
                  static_cast<unsigned>(address[2]), static_cast<unsigned>(address[3]),
                  static_cast<unsigned>(port));
    m_baseUrl = buffer;
    ESP_LOGI("net", "mdns resolved host=%s url=%s", host.c_str(), m_baseUrl.c_str());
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
        ESP_LOGW("net", "access-check failed status=%d", statusCode);
        return failedResult();
    }

    JsonDocument response;
    if (deserializeJson(response, payload)) {
        ESP_LOGW("net", "access-check failed reason=invalid-json");
        return failedResult();
    }
    const JsonVariant allowed = response["allowed"];
    if (!allowed.is<bool>()) {
        ESP_LOGW("net", "access-check failed reason=missing-allowed");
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
        ESP_LOGW("net", "command-poll failed status=%d", statusCode);
        return {.status = PollStatus::FAILED, .command = {}};
    }

    JsonDocument response;
    if (deserializeJson(response, payload)) {
        ESP_LOGW("net", "command-poll failed reason=invalid-json");
        return {.status = PollStatus::FAILED, .command = {}};
    }
    const uint32_t id = response["id"] | 0U;
    const String type = String(response["type"] | "");
    const JsonVariant duration = response["durationMs"];
    if (id == 0 || type.isEmpty() || !duration.is<uint32_t>() || duration.as<uint32_t>() == 0) {
        ESP_LOGW("net", "command-poll failed reason=incomplete-command");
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
        ESP_LOGW("net", "access-list failed status=%d", statusCode);
        return AccessListStatus::FAILED;
    }

    JsonDocument response;
    if (deserializeJson(response, payload)) {
        ESP_LOGW("net", "access-list failed reason=invalid-json");
        return AccessListStatus::FAILED;
    }
    const char* version = response["version"].as<const char*>();
    if (version == nullptr ||
        !crypto::hexToBytes(version, out.version.data(), out.version.size())) {
        ESP_LOGW("net", "access-list failed reason=invalid-version");
        return AccessListStatus::FAILED;
    }

    JsonArray hashes = response["hashes"].as<JsonArray>();
    if (hashes.isNull() || hashes.size() > ACCESS_LIST_MAX) {
        ESP_LOGW("net", "access-list failed reason=invalid-hash-array");
        return AccessListStatus::FAILED;
    }

    out.count = 0;
    for (JsonVariant value : hashes) {
        const char* hex = value.as<const char*>();
        if (hex == nullptr || !crypto::hexToBytes(hex, out.hashes[out.count].data(), HASH_SIZE)) {
            ESP_LOGW("net", "access-list failed reason=invalid-hash");
            return AccessListStatus::FAILED;
        }
        ++out.count;
    }
    std::sort(out.hashes.begin(), out.hashes.begin() + out.count);
    return AccessListStatus::UPDATED;
}

EventUploadStatus ApiClient::sendEvents(const char* bootId, const OfflineEvent* events,
                                        std::size_t count) {
    JsonDocument request;
    request["bootId"] = bootId;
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
    ESP_LOGW("net", "event-upload failed status=%d", statusCode);
    if (statusCode == HTTP_CODE_BAD_REQUEST || statusCode == HTTP_CODE_CONFLICT) {
        return EventUploadStatus::REJECTED;
    }
    return EventUploadStatus::FAILED;
}

bool ApiClient::prepare(HTTPClient& http, const String& path) {
    http.setConnectTimeout(config::HTTP_CONNECT_TIMEOUT_MS);
    http.setTimeout(config::HTTP_TIMEOUT_MS);
    if (!http.begin(m_client, m_baseUrl + path)) {
        return false;
    }
    http.addHeader("Content-Type", "application/json");
    http.addHeader("X-Api-Key", m_settings.apiKey);
    return true;
}
