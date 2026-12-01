#include "Indicator.h"

#include <array>

#include <Arduino.h>

namespace {

constexpr std::array<uint16_t, 1> GRANTED_PATTERN{150};
constexpr std::array<uint16_t, 3> DENIED_PATTERN{150, 150, 150};
constexpr std::array<uint16_t, 5> ERROR_PATTERN{100, 100, 100, 100, 100};

}

Indicator::Indicator(const IndicatorPins& pins) : m_pins(pins) {
}

void Indicator::begin() const {
    pinMode(m_pins.green, OUTPUT);
    pinMode(m_pins.red, OUTPUT);
    pinMode(m_pins.buzzer, OUTPUT);
    digitalWrite(m_pins.green, LOW);
    digitalWrite(m_pins.red, LOW);
    digitalWrite(m_pins.buzzer, LOW);
}

void Indicator::update() {
    digitalWrite(m_pins.green, m_greenTimer.isRunning() ? HIGH : LOW);
    digitalWrite(m_pins.red, m_redTimer.isRunning() ? HIGH : LOW);
    updateBuzzer();
}

void Indicator::showGranted() {
    m_redTimer.stop();
    m_greenTimer.start(config::INDICATION_DURATION_MS);
    startBeeps(GRANTED_PATTERN);
}

void Indicator::showDenied() {
    m_greenTimer.stop();
    m_redTimer.start(config::INDICATION_DURATION_MS);
    startBeeps(DENIED_PATTERN);
}

void Indicator::showError() {
    m_greenTimer.stop();
    m_redTimer.start(config::INDICATION_DURATION_MS);
    startBeeps(ERROR_PATTERN);
}

void Indicator::startBeeps(std::span<const uint16_t> pattern) {
    m_pattern = pattern;
    m_patternIndex = 0;
    m_beepTimer.start(m_pattern.front());
}

void Indicator::updateBuzzer() {
    if (m_pattern.empty()) {
        digitalWrite(m_pins.buzzer, LOW);
        return;
    }
    if (!m_beepTimer.isRunning()) {
        ++m_patternIndex;
        if (m_patternIndex >= m_pattern.size()) {
            m_pattern = {};
            digitalWrite(m_pins.buzzer, LOW);
            return;
        }
        m_beepTimer.start(m_pattern[m_patternIndex]);
    }
    digitalWrite(m_pins.buzzer, m_patternIndex % 2 == 0 ? HIGH : LOW);
}
