// SMBus read-word transaction with repeated START and a final STOP.
#pragma once
#include "Mlx90614.h"
#include <Wire.h>
namespace onstep { namespace environment {
class Mlx90614Wire : public Mlx90614 {
  public:
    // Zero leaves bus timing to the caller. Otherwise temporarily constrain the
    // configured bus clock to 10..100 kHz for each transaction, then restore it.
    explicit Mlx90614Wire(TwoWire &wire, uint32_t busClock = 0) : Mlx90614(this, read), wire(wire), busClock(busClock) {}
  private:
    static bool read(void *context, uint8_t targetAddress, uint8_t command, uint8_t *data) {
      Mlx90614Wire &device = *static_cast<Mlx90614Wire *>(context);
      const uint32_t compatibleClock = device.busClock < 10000UL ? 10000UL : device.busClock > 100000UL ? 100000UL : device.busClock;
      const bool adjustClock = device.busClock && compatibleClock != device.busClock;
      if (adjustClock) device.wire.setClock(compatibleClock);
      const bool result = device.transaction(targetAddress, command, data);
      if (adjustClock) device.wire.setClock(device.busClock);
      return result;
    }
    bool transaction(uint8_t targetAddress, uint8_t command, uint8_t *data) {
      wire.beginTransmission(targetAddress);
      if (wire.write(command) != 1) { wire.endTransmission(true); return false; }
      if (wire.endTransmission(false) != 0) { wire.endTransmission(true); return false; }
      // requestFrom sends the repeated START and terminates the read with STOP.
      if (wire.requestFrom((int)targetAddress, 3) != 3) return false;
      for (uint8_t i = 0; i < 3; i++) {
        const int value = wire.read();
        if (value < 0) return false;
        data[i] = (uint8_t)value;
      }
      return true;
    }
    TwoWire &wire;
    uint32_t busClock;
};
} }
