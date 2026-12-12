// Checked primary-address TSL2591 I2C transport, using the project's selected bus.
#pragma once
#include "Tsl2591.h"
#include <Wire.h>
namespace onstep { namespace environment {
class Tsl2591Wire : public Tsl2591 {
  public:
    explicit Tsl2591Wire(TwoWire &wire) : Tsl2591(this, read, write), wire(wire) {}
    bool begin(uint8_t address = 0x29) {
      // Old OCS configurations listed the secondary read-only address 0x28.
      // Accept that selection, but use primary 0x29 for control and ADC access.
      return (address == 0x29 || address == 0x28) && Tsl2591::begin();
    }
  private:
    static bool read(void *context, uint8_t reg, uint8_t *data, uint8_t length) {
      Tsl2591Wire &device = *static_cast<Tsl2591Wire *>(context);
      device.wire.beginTransmission(0x29);
      const bool queued = device.wire.write((uint8_t)(0xA0 | reg)) == 1;
      const uint8_t result = device.wire.endTransmission();
      if (!queued || result != 0 || device.wire.requestFrom(0x29, (int)length) != length) return false;
      for (uint8_t i = 0; i < length; i++) {
        const int value = device.wire.read();
        if (value < 0) return false;
        data[i] = (uint8_t)value;
      }
      return true;
    }
    static bool write(void *context, uint8_t reg, uint8_t value) {
      Tsl2591Wire &device = *static_cast<Tsl2591Wire *>(context);
      device.wire.beginTransmission(0x29);
      const bool regQueued = device.wire.write((uint8_t)(0xA0 | reg)) == 1;
      const bool valueQueued = device.wire.write(value) == 1;
      const uint8_t result = device.wire.endTransmission();
      return regQueued && valueQueued && result == 0;
    }
    TwoWire &wire;
};
} }
