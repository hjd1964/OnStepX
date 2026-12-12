// TSL2591 register driver, written from ams OSRAM DS000338 v3-00.
// Raw ADC results only; exposure selection and photometry belong to the caller.
#pragma once
#include <Arduino.h>

namespace onstep { namespace environment {
class Tsl2591 {
  public:
    using Read = bool (*)(void *, uint8_t, uint8_t *, uint8_t);
    using Write = bool (*)(void *, uint8_t, uint8_t);
    enum class Result : uint8_t { Pending, Ready, Failed };
    // CONFIG.AGAIN encodings, datasheet Control Register (0x01).
    enum class Gain : uint8_t { Low, Medium, High, Maximum };
    struct Reading {
      uint16_t channel0 = 0; // Broadband photodiode ADC count.
      uint16_t channel1 = 0; // Infrared photodiode ADC count.
      Gain gain = Gain::Low;
      uint16_t integrationMs = 0; // Nominal integration time, 100..600 ms.
      uint32_t capturedAt = 0;
      bool saturated = false; // Either channel reached the exposure's ADC limit.
    };
    Tsl2591(void *bus, Read read, Write write) : bus(bus), readRegister(read), writeRegister(write) {}
    bool begin();
    bool start(Gain gain = Gain::Medium, uint16_t integrationMs = 300);
    Result poll(Reading &adcReading);
    // Abandon an acquisition. Power-down is best effort on a broken bus;
    // local state is always released for the next acquisition.
    bool stop();
    bool isBusy() const { return measuring; }

  private:
    Result fail();
    void *bus;
    Read readRegister;
    Write writeRegister;
    bool initialized = false, measuring = false;
    Gain selectedGain = Gain::Low;
    uint16_t selectedTime = 0;
    uint8_t selectedControl = 0;
    uint32_t startedAt = 0;
};
} }
