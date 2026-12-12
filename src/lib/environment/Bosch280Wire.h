// Checked Wire transport. The caller initializes the shared bus and its clock.
#pragma once
#include "Environment.h"
#include <Wire.h>

namespace onstep { namespace environment {

template <class Sensor>
class Bosch280Wire : public Sensor {
  public:
    using Wait = typename Sensor::Wait;
    Bosch280Wire(TwoWire &wire, Wait wait) : Sensor(this, read, write, wait), wire(wire) {}
    bool begin(uint8_t busAddress) {
      if (busAddress != 0x76 && busAddress != 0x77) return false;
      address = busAddress;
      return Sensor::begin();
    }

  private:
    static bool read(void *context, uint8_t reg, uint8_t *data, uint8_t length) {
      Bosch280Wire &device = *static_cast<Bosch280Wire *>(context);
      device.wire.beginTransmission(device.address);
      const bool queued = device.wire.write(reg) == 1;
      const uint8_t result = device.wire.endTransmission();
      if (!queued || result != 0) return false;
      if (device.wire.requestFrom((int)device.address, (int)length) != length) return false;
      for (uint8_t i = 0; i < length; i++) {
        const int value = device.wire.read();
        if (value < 0) return false;
        data[i] = (uint8_t)value;
      }
      return true;
    }
    static bool write(void *context, uint8_t reg, uint8_t value) {
      Bosch280Wire &device = *static_cast<Bosch280Wire *>(context);
      device.wire.beginTransmission(device.address);
      const bool regQueued = device.wire.write(reg) == 1;
      const bool valueQueued = device.wire.write(value) == 1;
      const uint8_t result = device.wire.endTransmission();
      return regQueued && valueQueued && result == 0;
    }
    TwoWire &wire;
    uint8_t address = 0x76;
};

} }
