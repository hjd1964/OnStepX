// Native I2C TCA9555 GPIO support.
#pragma once

#include "../GpioBase.h"

#if defined(GPIO_DEVICE) && GPIO_DEVICE == X9555

class GpioTca9555 : public Gpio {
  public:
    bool init() override;
    void pinMode(int pin, int mode) override;
    int digitalRead(int pin) override;
    void digitalWrite(int pin, int value) override;

  private:
    bool readRegister(uint8_t reg, uint8_t &value);
    bool writeRegister(uint8_t reg, uint8_t value);
    bool configure(uint8_t reg, uint8_t value);
    bool valid(int pin) const { return found && pin >= 0 && pin < 16; }
    bool found = false;
    uint8_t direction[2] = {0xFF, 0xFF};
    uint8_t latch[2] = {0, 0};
    uint16_t requestedState = 0;
};

extern GpioTca9555 gpio;

#endif
