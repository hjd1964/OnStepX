// DS3231 register driver using the Arduino core's Wire interface.
#pragma once
#include <Wire.h>

namespace onstep { namespace rtc {

struct DateTime {
  int year, month, day, hour, minute, second;
};

class Ds3231Rtc {
  public:
    explicit Ds3231Rtc(TwoWire &wire) : wire(wire) {}

    // The caller initializes the shared I2C bus and its clock speed.
    // Starting the oscillator does not clear the lost-time flag.
    bool begin();
    bool readDateTime(DateTime &dateTime);
    bool writeDateTime(const DateTime &dateTime);
    bool enableOneHertz();
    static bool validDateTime(const DateTime &dateTime);

  private:
    bool readBytes(uint8_t reg, uint8_t *data, uint8_t length);
    bool writeBytes(uint8_t reg, const uint8_t *data, uint8_t length);
    TwoWire &wire;
};

} }
