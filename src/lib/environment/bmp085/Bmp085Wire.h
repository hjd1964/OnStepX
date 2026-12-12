// BMP085/BMP180 checked I2C transport; the sensor has fixed address 0x77.
#pragma once
#include "Bmp085.h"
#include <Wire.h>

namespace onstep { namespace environment {
class Bmp085Wire : public Bmp085 {
  public:
    Bmp085Wire(TwoWire &wire, Wait wait) : Bmp085(this, read, write, wait), wire(wire) {}
    bool begin(uint8_t address = 0x77, uint8_t oversampling = 3) {
      return address == 0x77 && Bmp085::begin(oversampling);
    }
  private:
    static bool read(void *context, uint8_t reg, uint8_t *data, uint8_t length) {
      Bmp085Wire &device = *static_cast<Bmp085Wire *>(context);
      device.wire.beginTransmission(0x77);
      const bool queued = device.wire.write(reg) == 1;
      const uint8_t result = device.wire.endTransmission();
      if (!queued || result != 0 || device.wire.requestFrom(0x77, (int)length) != length) return false;
      for (uint8_t i = 0; i < length; i++) {
        const int value = device.wire.read();
        if (value < 0) return false;
        data[i] = (uint8_t)value;
      }
      return true;
    }
    static bool write(void *context, uint8_t reg, uint8_t value) {
      Bmp085Wire &device = *static_cast<Bmp085Wire *>(context);
      device.wire.beginTransmission(0x77);
      const bool regQueued = device.wire.write(reg) == 1;
      const bool valueQueued = device.wire.write(value) == 1;
      const uint8_t result = device.wire.endTransmission();
      return regQueued && valueQueued && result == 0;
    }
    TwoWire &wire;
};
} }
