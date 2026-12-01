#pragma once

#include <cstdint>
#include <optional>

#include <Arduino.h>
#include <HTTPClient.h>
#include <WiFiClient.h>

#include "Config.h"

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

class ApiClient {
  public:
    explicit ApiClient(const ServerSettings& settings);
    [[nodiscard]] CheckResult checkAccess(const String& uid);
    [[nodiscard]] PollResult pollCommand();

  private:
    bool prepare(HTTPClient& http, const String& path);

    ServerSettings m_settings;
    WiFiClient m_client;
};
