#pragma once

#include <cstdint>

#include "Timer.h"

class Lock {
public:
    explicit Lock(uint8_t pin);
    void begin() const;
    void open(uint32_t durationMs);
    void update();
    [[nodiscard]] bool isOpen() const;

private:
    uint8_t m_pin;
    Timer m_openTimer;
    bool m_isOpen = false;
};
