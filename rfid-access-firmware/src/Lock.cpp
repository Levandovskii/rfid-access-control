#include "Lock.h"

#include <algorithm>

#include <Arduino.h>

#include "Config.h"

Lock::Lock(uint8_t pin) : m_pin(pin) {
}

void Lock::begin() const {
    pinMode(m_pin, OUTPUT);
    digitalWrite(m_pin, LOW);
}

void Lock::open(uint32_t durationMs) {
    if (m_isOpen) {
        return;
    }
    m_openTimer.start(std::min(durationMs, config::MAX_UNLOCK_DURATION_MS));
    digitalWrite(m_pin, HIGH);
    m_isOpen = true;
}

void Lock::update() {
    if (m_isOpen && !m_openTimer.isRunning()) {
        digitalWrite(m_pin, LOW);
        m_isOpen = false;
    }
}

bool Lock::isOpen() const {
    return m_isOpen;
}
