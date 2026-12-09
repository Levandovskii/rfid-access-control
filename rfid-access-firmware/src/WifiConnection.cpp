#include "WifiConnection.h"

#include <Arduino.h>
#include <WiFi.h>
#include <esp_log.h>

WifiConnection::WifiConnection(const WifiCredentials& credentials) : m_credentials(credentials) {
}

void WifiConnection::begin() const {
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    WiFi.begin(m_credentials.ssid, m_credentials.password);
}

void WifiConnection::update() {
    const bool connected = isConnected();
    if (connected != m_wasConnected) {
        m_wasConnected = connected;
        if (connected) {
            ESP_LOGI("wifi-client", "connected ip=%s", WiFi.localIP().toString().c_str());
        } else {
            ESP_LOGW("wifi-client", "disconnected");
        }
    }
    if (connected || !m_retryInterval.isDue()) {
        return;
    }
    WiFi.reconnect();
}

bool WifiConnection::isConnected() const {
    return WiFi.status() == WL_CONNECTED;
}
