#pragma once

#include "Config.h"
#include "Timer.h"

class WifiConnection {
public:
    explicit WifiConnection(const WifiCredentials& credentials);
    void begin() const;
    void update();
    [[nodiscard]] bool isConnected() const;

private:
    WifiCredentials m_credentials;
    Interval m_retryInterval{config::WIFI_RETRY_INTERVAL_MS};
    bool m_wasConnected = false;
};
