// Native TCA9555 register interface, TI SCPS200E sections 9.5 and 9.6.
#include "Tca9555.h"

#if defined(GPIO_DEVICE) && GPIO_DEVICE == X9555
#include <Wire.h>

#ifndef GPIO_TCA9555_I2C_ADDRESS
  #define GPIO_TCA9555_I2C_ADDRESS 0x27
#endif

namespace {
constexpr int TCA_ADDRESS = GPIO_TCA9555_I2C_ADDRESS;
constexpr uint8_t TCA_REG_INPUT = 0x00, TCA_REG_OUTPUT = 0x02;
constexpr uint8_t TCA_REG_POLARITY = 0x04, TCA_REG_CONFIG = 0x06;
}

bool GpioTca9555::writeRegister(uint8_t reg, uint8_t value) {
  HAL_WIRE.beginTransmission((uint8_t)TCA_ADDRESS);
  const bool regQueued = HAL_WIRE.write(reg) == 1;
  const bool valueQueued = HAL_WIRE.write(value) == 1;
  const uint8_t result = HAL_WIRE.endTransmission();
  return regQueued && valueQueued && result == 0;
}

bool GpioTca9555::readRegister(uint8_t reg, uint8_t &value) {
  HAL_WIRE.beginTransmission((uint8_t)TCA_ADDRESS);
  const bool queued = HAL_WIRE.write(reg) == 1;
  const uint8_t result = HAL_WIRE.endTransmission(false);
  if (!queued || result != 0) {
    // Finish a failed address phase with STOP before returning.
    HAL_WIRE.beginTransmission((uint8_t)TCA_ADDRESS);
    HAL_WIRE.endTransmission();
    return false;
  }
  if (HAL_WIRE.requestFrom((uint8_t)TCA_ADDRESS, (uint8_t)1) != 1) return false;
  const int data = HAL_WIRE.read();
  if (data < 0) return false;
  value = (uint8_t)data;
  return true;
}

bool GpioTca9555::configure(uint8_t reg, uint8_t value) {
  uint8_t actual;
  return writeRegister(reg, value) && readRegister(reg, actual) && actual == value;
}

bool GpioTca9555::init() {
  if (found) return true;
  if (TCA_ADDRESS < 0x20 || TCA_ADDRESS > 0x27) return false;
  HAL_WIRE.begin();
  HAL_WIRE_SET_CLOCK();
  // Release both ports before changing old latches after an MCU-only restart.
  if (!configure(TCA_REG_CONFIG, 0xFF) || !configure(TCA_REG_CONFIG + 1, 0xFF)) return false;
  for (uint8_t port = 0; port < 2; port++) {
    if (!configure(TCA_REG_POLARITY + port, 0) || !configure(TCA_REG_OUTPUT + port, 0)) {
      DLF("WRN: Gpio.init(), TCA9555 configuration failed");
      return false;
    }
    direction[port] = 0xFF;
    latch[port] = 0;
  }
  requestedState = 0;
  found = true;
  return true;
}

// set GPIO pin (0 to 15) mode for INPUT, INPUT_PULLUP, or OUTPUT
void GpioTca9555::pinMode(int pin, int mode) {
  if (!valid(pin)) return;
  #ifdef INPUT_PULLDOWN
    if (mode == INPUT_PULLDOWN) mode = INPUT;
  #endif
  // Pull-ups are fixed in hardware; the device has no pull configuration.
  if (mode == INPUT_PULLUP) mode = INPUT;
  if (mode != INPUT && mode != OUTPUT) return;
  const uint8_t port = (uint8_t)pin/8, mask = (uint8_t)(1U << (pin%8));
  if (mode == OUTPUT) {
    const uint8_t nextLatch = (uint8_t)((latch[port] & ~mask) | ((requestedState >> (port*8)) & mask));
    if (!writeRegister(TCA_REG_OUTPUT + port, nextLatch)) return;
    latch[port] = nextLatch;
  }
  const uint8_t nextDirection = mode == OUTPUT ? (uint8_t)(direction[port] & ~mask) :
                                                (uint8_t)(direction[port] | mask);
  if (!writeRegister(TCA_REG_CONFIG + port, nextDirection)) return;
  direction[port] = nextDirection;
}

// Outputs report the acknowledged latch; inputs sample the physical port.
int GpioTca9555::digitalRead(int pin) {
  if (!valid(pin)) return LOW;
  const uint8_t port = (uint8_t)pin/8, mask = (uint8_t)(1U << (pin%8));
  uint8_t value = latch[port];
  if ((direction[port] & mask) && !readRegister(TCA_REG_INPUT + port, value)) return LOW;
  return (value & mask) ? HIGH : LOW;
}

// Set an output, or preload an input for its next OUTPUT selection.
void GpioTca9555::digitalWrite(int pin, int value) {
  if (!valid(pin)) return;
  const uint8_t port = (uint8_t)pin/8, mask = (uint8_t)(1U << (pin%8));
  const bool high = value != LOW;
  if (!(direction[port] & mask)) {
    // Modify the acknowledged output latch, never externally driven inputs.
    const uint8_t next = (uint8_t)((latch[port] & ~mask) | (high ? mask : 0));
    if (!writeRegister(TCA_REG_OUTPUT + port, next)) return;
    latch[port] = next;
  }
  // Input writes only remember the level for a future OUTPUT selection.
  const uint16_t bit = (uint16_t)(1U << pin);
  requestedState = (uint16_t)((requestedState & ~bit) | (high ? bit : 0));
}

GpioTca9555 gpio;

#endif
