// BMP085/BMP180 single-shot acquisition and compensation, independent of the bus.
#pragma once
#include "../Environment.h"

namespace onstep { namespace environment {
using Bmp085Sample = Sample;

class Bmp085 {
  public:
    using Read = bool (*)(void *, uint8_t, uint8_t *, uint8_t);
    using Write = bool (*)(void *, uint8_t, uint8_t);
    using Wait = void (*)(unsigned long);
    Bmp085(void *bus, Read read, Write write, Wait wait) :
      bus(bus), readRegister(read), writeRegister(write), wait(wait) {}
    static constexpr Capabilities capabilities() {
      return capability(Metric::Temperature) | capability(Metric::Pressure);
    }
    // OSS 3 retains the previous ultra-high-resolution pressure setting.
    bool begin(uint8_t oversampling = 3);
    // Performs one fresh temperature/pressure acquisition, then remains in standby.
    // Failure leaves both outputs NaN. Wait must cooperate with the task scheduler.
    bool readSample(Bmp085Sample &sample);

  private:
    bool convert(uint8_t command, uint8_t milliseconds);
    void *bus;
    Read readRegister;
    Write writeRegister;
    Wait wait;
    bool initialized = false;
    uint8_t oversamplingSetting = 3;
    int16_t ac1 = 0, ac2 = 0, ac3 = 0, b1 = 0, b2 = 0, mc = 0, md = 0;
    uint16_t ac4 = 0, ac5 = 0, ac6 = 0;
};
} }
