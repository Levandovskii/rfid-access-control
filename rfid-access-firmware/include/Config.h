#pragma once

#include <cstdint>

struct RfidPins {
    uint8_t ss;
    uint8_t sck;
    uint8_t mosi;
    uint8_t miso;
    uint8_t reset;
};

struct IndicatorPins {
    uint8_t green;
    uint8_t red;
    uint8_t buzzer;
};

struct WifiCredentials {
    const char* ssid;
    const char* password;
};

struct ServerSettings {
    const char* baseUrl;
    const char* mdnsHost;
    uint16_t port;
    const char* deviceId;
    const char* apiKey;
};

namespace config {

constexpr RfidPins RFID_PINS{.ss = 5, .sck = 18, .mosi = 23, .miso = 19, .reset = 22};
constexpr IndicatorPins INDICATOR_PINS{.green = 25, .red = 26, .buzzer = 27};
constexpr uint8_t RELAY_PIN = 33;

constexpr uint32_t UNLOCK_DURATION_MS = 3000;
constexpr uint32_t MAX_UNLOCK_DURATION_MS = 10000;
constexpr uint32_t ALERT_DURATION_MS = 1500;
constexpr uint32_t CARD_COOLDOWN_MS = 2000;
constexpr uint32_t COMMAND_POLL_INTERVAL_MS = 2000;
constexpr uint32_t COMMAND_BACKOFF_MS = 5000;
constexpr uint32_t ACCESS_RESPONSE_TIMEOUT_MS = 8000;
constexpr uint32_t WIFI_RETRY_INTERVAL_MS = 10000;
constexpr uint16_t HTTP_CONNECT_TIMEOUT_MS = 2000;
constexpr uint16_t HTTP_TIMEOUT_MS = 3000;
constexpr uint32_t TASK_WDT_TIMEOUT_MS = 10000;
constexpr uint32_t CONTROL_TASK_PERIOD_MS = 10;
constexpr uint32_t NETWORK_TASK_PERIOD_MS = 20;

} // namespace config
