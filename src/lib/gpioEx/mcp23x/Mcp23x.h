// Native MCP23008/MCP23017 GPIO, implemented from Microchip's register descriptions.
#pragma once
#include "../GpioBase.h"

#if defined(GPIO_DEVICE) && (GPIO_DEVICE == MCP23008 || GPIO_DEVICE == MCP23017)
class GpioMcp23x : public Gpio {
  public:
    bool init() override;
    void pinMode(int pin, int mode) override;
    int digitalRead(int pin) override;
    void digitalWrite(int pin, int value) override;

  protected:
    GpioMcp23x(int i2cAddress, uint8_t count) : address(i2cAddress), pinCount(count) {}

  private:
    bool readRegister(uint8_t reg, uint8_t &value);
    bool writeRegister(uint8_t reg, uint8_t value);
    bool configure(uint8_t reg, uint8_t value);
    uint8_t regFor(uint8_t reg8, uint8_t port) const { return pinCount == 16 ? (uint8_t)(reg8*2 + port) : reg8; }
    bool valid(int pin) const { return found && pin >= 0 && pin < pinCount; }
    int address;
    uint8_t pinCount;
    bool found = false;
    uint8_t direction[2] = {0xFF, 0xFF};
    uint8_t pullup[2] = {0, 0};
    uint8_t latch[2] = {0, 0};
    uint16_t requestedState = 0;
};
#endif
