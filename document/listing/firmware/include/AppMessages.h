#pragma once

#include <cstddef>
#include <cstdint>

constexpr std::size_t UID_TEXT_CAPACITY = 15;

struct AccessRequest {
    uint32_t requestId;
    char uid[UID_TEXT_CAPACITY];
};

enum class AccessStatus : uint8_t {
    ALLOWED,
    DENIED,
    UNAVAILABLE,
};

struct AccessResult {
    uint32_t requestId;
    char uid[UID_TEXT_CAPACITY];
    AccessStatus status;
};

struct RemoteOpenCommand {
    uint32_t commandId;
    uint32_t durationMs;
};

struct NetworkStatus {
    bool wifiConnected;
    bool serverReachable;
    uint32_t lastSuccessMs;
};
