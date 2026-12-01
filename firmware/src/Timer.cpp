#include "Timer.h"

#include <Arduino.h>

void Timer::start(uint32_t durationMs) {
    m_startMs = millis();
    m_durationMs = durationMs;
    m_active = true;
}

void Timer::stop() {
    m_active = false;
}

bool Timer::isRunning() const {
    return m_active && millis() - m_startMs < m_durationMs;
}

Interval::Interval(uint32_t periodMs) : m_periodMs(periodMs) {
}

bool Interval::isDue() {
    const uint32_t nowMs = millis();
    if (nowMs - m_lastMs < m_periodMs) {
        return false;
    }
    m_lastMs = nowMs;
    return true;
}

void Interval::reset() {
    m_lastMs = millis();
}
