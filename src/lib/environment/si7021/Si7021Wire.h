// Checked I2C transport. Si7021 and HTU21D both have fixed address 0x40.
#pragma once
#include "Si7021.h"
#include <Wire.h>
namespace onstep { namespace environment {
class Si7021Wire : public Si7021 {
  public:
    Si7021Wire(TwoWire &wire, Wait wait) : Si7021(this, read, write, wait), wire(wire) {}
    bool begin(uint8_t address = 0x40) { return address == 0x40 && Si7021::begin(); }
  private:
    static bool read(void *context, uint8_t *data, uint8_t length) {
      Si7021Wire &device = *static_cast<Si7021Wire *>(context);
      if (device.wire.requestFrom(0x40, (int)length) != length) return false;
      for (uint8_t i = 0; i < length; i++) {
        const int value = device.wire.read();
        if (value < 0) return false;
        data[i] = (uint8_t)value;
      }
      return true;
    }
    static bool write(void *context, const uint8_t *data, uint8_t length) {
      Si7021Wire &device = *static_cast<Si7021Wire *>(context);
      device.wire.beginTransmission(0x40);
      bool queued = true;
      for (uint8_t i = 0; i < length; i++) if (device.wire.write(data[i]) != 1) queued = false;
      const uint8_t result = device.wire.endTransmission();
      return queued && result == 0;
    }
    TwoWire &wire;
};
} }
