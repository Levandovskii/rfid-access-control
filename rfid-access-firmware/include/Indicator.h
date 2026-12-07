#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

#include "Config.h"
#include "Timer.h"

class Indicator {
public:
    explicit Indicator(const IndicatorPins& pins);
    void begin() const;
    void update();
    void setUnlocked(bool unlocked);
    void showGranted();
    void showDenied();
    void showError();

private:
    void startBeeps(std::span<const uint16_t> pattern);
    void updateBuzzer();

    IndicatorPins m_pins;
    Timer m_redTimer;
    Timer m_beepTimer;
    std::span<const uint16_t> m_pattern;
    size_t m_patternIndex = 0;
};
