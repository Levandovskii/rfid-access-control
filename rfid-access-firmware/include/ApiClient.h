#pragma once

#include <cstddef>
#include <cstdint>

#include <Arduino.h>
#include <HTTPClient.h>
#include <WiFiClient.h>

#include "AccessList.h"
#include "Config.h"
#include "OfflineJournal.h"

enum class CheckStatus {
    ALLOWED,
    DENIED,
    FAILED,
};

struct CheckResult {
    CheckStatus status;
};

struct Command {
    uint32_t id;
    String type;
    uint32_t durationMs;
};

enum class PollStatus {
    COMMAND,
    NO_COMMAND,
    FAILED,
};

struct PollResult {
    PollStatus status;
    Command command;
};

enum class AccessListStatus {
    UPDATED,
    NOT_MODIFIED,
    FAILED,
};

enum class EventUploadStatus {
    OK,
    REJECTED,
    FAILED,
};

class ApiClient {
  public:
    explicit ApiClient(const ServerSettings& settings);
    void resolveServer();
    [[nodiscard]] CheckResult checkAccess(const String& uid);
    [[nodiscard]] PollResult pollCommand();
    [[nodiscard]] AccessListStatus fetchAccessList(const char* currentVersion, AccessListData& out);
    [[nodiscard]] EventUploadStatus sendEvents(const char* bootId, const OfflineEvent* events,
                                               std::size_t count);

  private:
    bool prepare(HTTPClient& http, const String& path);

    ServerSettings m_settings;
    WiFiClient m_client;
    String m_baseUrl;
    bool m_mdnsStarted = false;
};
