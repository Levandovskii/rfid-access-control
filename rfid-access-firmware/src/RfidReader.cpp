#include "RfidReader.h"

#include <cstdio>

#include <Arduino.h>
#include <SPI.h>
#include <esp_log.h>

RfidReader::RfidReader(const RfidPins& pins) : m_pins(pins), m_reader(pins.ss, pins.reset) {
}

void RfidReader::begin() {
    SPI.begin(m_pins.sck, m_pins.miso, m_pins.mosi, m_pins.ss);
    m_reader.PCD_Init();
    const byte version = m_reader.PCD_ReadRegister(MFRC522::VersionReg);
    ESP_LOGI("rfid", "version=0x%02X", version);
}

std::optional<RfidUid> RfidReader::readUid() {
    if (!m_reader.PICC_IsNewCardPresent()) {
        return std::nullopt;
    }
    if (!m_reader.PICC_ReadCardSerial()) {
        return std::nullopt;
    }
    if (m_reader.uid.size == 0 || m_reader.uid.size > 7) {
        ESP_LOGW("rfid", "unsupported-uid length=%u",
                 static_cast<unsigned>(m_reader.uid.size));
        m_reader.PICC_HaltA();
        m_reader.PCD_StopCrypto1();
        return std::nullopt;
    }

    RfidUid uid{};
    for (byte i = 0; i < m_reader.uid.size; ++i) {
        std::snprintf(uid.value + i * 2, 3, "%02X", static_cast<unsigned>(m_reader.uid.uidByte[i]));
    }
    m_reader.PICC_HaltA();
    m_reader.PCD_StopCrypto1();
    return uid;
}
