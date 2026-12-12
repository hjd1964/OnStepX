// BMP280 forced-mode acquisition and compensation, independent of the bus.
#pragma once
#include "../Environment.h"

namespace onstep { namespace environment {

using Bmp280Sample = Sample;

class Bmp280 {
  public:
    using Read = bool (*)(void *, uint8_t, uint8_t *, uint8_t);
    using Write = bool (*)(void *, uint8_t, uint8_t);
    using Wait = void (*)(unsigned long);

    Bmp280(void *bus, Read read, Write write, Wait wait) :
      bus(bus), readRegister(read), writeRegister(write), wait(wait) {}
    static constexpr Capabilities capabilities() {
      return capability(Metric::Temperature) | capability(Metric::Pressure);
    }
    bool begin();
    // Starts a fresh x1 conversion. Wait must cooperate with the task scheduler.
    // Failure leaves both outputs NaN, never a cached or partial sample.
    bool readSample(Bmp280Sample &sample);

  private:
    bool waitForIdle(uint8_t mask);
    bool checkConfiguration();
    void *bus;
    Read readRegister;
    Write writeRegister;
    Wait wait;
    bool initialized = false;
    uint16_t t1 = 0, p1 = 0;
    int16_t t2 = 0, t3 = 0, p2 = 0, p3 = 0, p4 = 0, p5 = 0;
    int16_t p6 = 0, p7 = 0, p8 = 0, p9 = 0;
};

} }
