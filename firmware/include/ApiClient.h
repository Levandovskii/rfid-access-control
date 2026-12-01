#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>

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
    String userName;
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
    FAILED,
};

class ApiClient {
  public:
    explicit ApiClient(const ServerSettings& settings);
    [[nodiscard]] CheckResult checkAccess(const String& uid);
    [[nodiscard]] PollResult pollCommand();
    [[nodiscard]] AccessListStatus fetchAccessList(const char* currentVersion, AccessListData& out);
    [[nodiscard]] EventUploadStatus sendEvents(const char* bootId, uint32_t sentUptimeMs,
                                               const OfflineEvent* events, std::size_t count);

  private:
    bool prepare(HTTPClient& http, const String& path);

    ServerSettings m_settings;
    WiFiClient m_client;
};
