#pragma once

#include <cstdint>

class Timer {
  public:
    void start(uint32_t durationMs);
    void stop();
    [[nodiscard]] bool isRunning() const;

  private:
    uint32_t m_startMs = 0;
    uint32_t m_durationMs = 0;
    bool m_active = false;
};

class Interval {
  public:
    explicit Interval(uint32_t periodMs);
    [[nodiscard]] bool isDue();
    void reset();

  private:
    uint32_t m_periodMs;
    uint32_t m_lastMs = 0;
};
