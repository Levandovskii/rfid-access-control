#include "WifiConnection.h"

#include <Arduino.h>
#include <WiFi.h>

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
            Serial.printf("Wi-Fi connected, IP: %s\n", WiFi.localIP().toString().c_str());
        } else {
            Serial.println("Wi-Fi connection lost");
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
