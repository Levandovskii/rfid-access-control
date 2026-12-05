#include "WifiConnection.h"

#include <Arduino.h>
#include <WiFi.h>

namespace {

void handleWifiEvent(WiFiEvent_t event, WiFiEventInfo_t info) {
    if (event != ARDUINO_EVENT_WIFI_STA_DISCONNECTED) {
        return;
    }
    Serial.printf("Wi-Fi disconnected, reason %u\n",
                  static_cast<unsigned>(info.wifi_sta_disconnected.reason));
}

} // namespace

WifiConnection::WifiConnection(const WifiCredentials& credentials) : m_credentials(credentials) {
}

void WifiConnection::begin() const {
    WiFi.onEvent(handleWifiEvent);
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    WiFi.begin(m_credentials.ssid, m_credentials.password);
}

void WifiConnection::update() {
    const bool connected = isConnected();
    if (connected != m_wasConnected) {
        m_wasConnected = connected;
        if (connected) {
            Serial.printf("Wi-Fi connected, IP: %s\n", WiFi.localIP().toString().c_str());
        } else {
            Serial.println("Wi-Fi connection lost");
        }
    }
    if (connected || !m_retryInterval.isDue()) {
        return;
    }
    Serial.printf("Wi-Fi retry, status %d\n", static_cast<int>(WiFi.status()));
    WiFi.disconnect(false, false);
    WiFi.begin(m_credentials.ssid, m_credentials.password);
}

bool WifiConnection::isConnected() const {
    return WiFi.status() == WL_CONNECTED;
}
