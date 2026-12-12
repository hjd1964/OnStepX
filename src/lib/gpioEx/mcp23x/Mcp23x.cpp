// Microchip DS20001919 and DS20001952: byte transactions, no external GPIO library.
#include "Mcp23x.h"
#if defined(GPIO_DEVICE) && (GPIO_DEVICE == MCP23008 || GPIO_DEVICE == MCP23017)
#include <Wire.h>

namespace {
// MCP23008 addresses; MCP23017 BANK=0 pairs each A/B register at twice this address.
constexpr uint8_t REG_IODIR = 0x00, REG_IPOL = 0x01, REG_GPINTEN = 0x02;
constexpr uint8_t REG_IOCON = 0x05, REG_GPPU = 0x06, REG_GPIO = 0x09, REG_OLAT = 0x0A;
}

bool GpioMcp23x::writeRegister(uint8_t reg, uint8_t value) {
  HAL_WIRE.beginTransmission((uint8_t)address);
  const bool regQueued = HAL_WIRE.write(reg) == 1;
  const bool valueQueued = HAL_WIRE.write(value) == 1;
  const uint8_t result = HAL_WIRE.endTransmission();
  return regQueued && valueQueued && result == 0;
}

bool GpioMcp23x::readRegister(uint8_t reg, uint8_t &value) {
  HAL_WIRE.beginTransmission((uint8_t)address);
  const bool queued = HAL_WIRE.write(reg) == 1;
  const uint8_t result = HAL_WIRE.endTransmission(false);
  // Complete an unsuccessful address phase with STOP before returning.
  if (!queued || result != 0) {
    HAL_WIRE.beginTransmission((uint8_t)address);
    HAL_WIRE.endTransmission();
    return false;
  }
  if (HAL_WIRE.requestFrom((uint8_t)address, (uint8_t)1) != 1) return false;
  const int data = HAL_WIRE.read();
  if (data < 0) return false;
  value = (uint8_t)data;
  return true;
}

bool GpioMcp23x::configure(uint8_t reg, uint8_t value) {
  uint8_t actual;
  return writeRegister(reg, value) && readRegister(reg, actual) && actual == value;
}

bool GpioMcp23x::init() {
  if (found) return true;
  if (address < 0x20 || address > 0x27) return false;
  HAL_WIRE.begin();
  HAL_WIRE_SET_CLOCK();
  // At BANK=1, 0x05 is IOCON; at BANK=0 it is GPINTENB. Writing zero
  // therefore safely selects BANK=0 even after an MCU-only restart.
  if (pinCount == 16 && !writeRegister(0x05, 0)) return false;
  if (!configure(regFor(REG_IOCON, 0), 0)) return false;
  for (uint8_t port = 0; port < pinCount/8; port++) {
    // Release the port before clearing its output latch. No startup pulse.
    if (!configure(regFor(REG_IODIR, port), 0xFF) ||
        !configure(regFor(REG_GPINTEN, port), 0) ||
        !configure(regFor(REG_IPOL, port), 0) ||
        !configure(regFor(REG_GPPU, port), 0) ||
        !configure(regFor(REG_OLAT, port), 0)) {
      DLF("WRN: Gpio.init(), MCP23008/17 configuration failed");
      return false;
    }
    direction[port] = 0xFF;
    pullup[port] = latch[port] = 0;
  }
  requestedState = 0;
  found = true;
  return true;
}

void GpioMcp23x::pinMode(int pin, int mode) {
  if (!valid(pin)) return;
  #ifdef INPUT_PULLDOWN
    if (mode == INPUT_PULLDOWN) mode = INPUT;
  #endif
  if (mode != INPUT && mode != INPUT_PULLUP && mode != OUTPUT) return;
  const uint8_t port = (uint8_t)pin/8, mask = (uint8_t)(1U << (pin%8));
  if (mode == OUTPUT) {
    const uint8_t nextLatch = (uint8_t)((latch[port] & ~mask) | ((requestedState >> (port*8)) & mask));
    if (!writeRegister(regFor(REG_OLAT, port), nextLatch)) return;
    latch[port] = nextLatch;
    const uint8_t nextPullup = (uint8_t)(pullup[port] & ~mask);
    if (!writeRegister(regFor(REG_GPPU, port), nextPullup)) return;
    pullup[port] = nextPullup;
    const uint8_t nextDirection = (uint8_t)(direction[port] & ~mask);
    if (!writeRegister(regFor(REG_IODIR, port), nextDirection)) return;
    direction[port] = nextDirection;
  } else {
    const uint8_t nextDirection = (uint8_t)(direction[port] | mask);
    if (!writeRegister(regFor(REG_IODIR, port), nextDirection)) return;
    direction[port] = nextDirection;
    const uint8_t nextPullup = (uint8_t)((pullup[port] & ~mask) | (mode == INPUT_PULLUP ? mask : 0));
    if (!writeRegister(regFor(REG_GPPU, port), nextPullup)) return;
    pullup[port] = nextPullup;
  }
}

int GpioMcp23x::digitalRead(int pin) {
  if (!valid(pin)) return LOW;
  const uint8_t port = (uint8_t)pin/8, mask = (uint8_t)(1U << (pin%8));
  uint8_t value = latch[port];
  if ((direction[port] & mask) && !readRegister(regFor(REG_GPIO, port), value)) return LOW;
  return (value & mask) ? HIGH : LOW;
}

void GpioMcp23x::digitalWrite(int pin, int value) {
  if (!valid(pin)) return;
  const uint8_t port = (uint8_t)pin/8, mask = (uint8_t)(1U << (pin%8));
  const bool high = value != LOW;
  const uint16_t bit = (uint16_t)(1U << pin);
  const uint16_t nextRequested = (uint16_t)((requestedState & ~bit) | (high ? bit : 0));
  if (direction[port] & mask) {
    // Arduino input writes select the pullup and preload a future output.
    // Keep the preload intent even if the pullup transfer fails: a subsequent
    // OUTPUT request must not expose the old level after the bus recovers.
    requestedState = nextRequested;
    const uint8_t next = (uint8_t)((pullup[port] & ~mask) | (high ? mask : 0));
    if (!writeRegister(regFor(REG_GPPU, port), next)) return;
    pullup[port] = next;
  } else {
    // Read/modify the cached OLAT, never GPIO: externally driven input levels
    // must not alter adjacent output latches in the same port.
    const uint8_t next = (uint8_t)((latch[port] & ~mask) | (high ? mask : 0));
    if (!writeRegister(regFor(REG_OLAT, port), next)) return;
    latch[port] = next;
  }
  requestedState = nextRequested;
}
#endif
