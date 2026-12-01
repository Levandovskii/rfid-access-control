#pragma once

#include <cstdint>
#include <optional>

#include <MFRC522.h>

#include "Config.h"

struct RfidUid {
    char value[15];
};

class RfidReader {
  public:
    explicit RfidReader(const RfidPins& pins);
    void begin();
    [[nodiscard]] std::optional<RfidUid> readUid();

  private:
    RfidPins m_pins;
    MFRC522 m_reader;
};
