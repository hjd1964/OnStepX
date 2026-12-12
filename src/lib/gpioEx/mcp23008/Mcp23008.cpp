// Native I2C MCP23008 GPIO support.
#include "Mcp23008.h"
#if defined(GPIO_DEVICE) && GPIO_DEVICE == MCP23008
#ifndef GPIO_MCP23008_I2C_ADDRESS
  #define GPIO_MCP23008_I2C_ADDRESS 0x20
#endif
GpioMcp23008::GpioMcp23008() : GpioMcp23x(GPIO_MCP23008_I2C_ADDRESS, 8) {}
GpioMcp23008 gpio;
#endif
