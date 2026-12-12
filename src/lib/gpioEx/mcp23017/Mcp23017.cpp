// Native I2C MCP23017 GPIO support.
#include "Mcp23017.h"
#if defined(GPIO_DEVICE) && GPIO_DEVICE == MCP23017
#ifndef GPIO_MCP23017_I2C_ADDRESS
  #define GPIO_MCP23017_I2C_ADDRESS 0x20
#endif
GpioMcp23017::GpioMcp23017() : GpioMcp23x(GPIO_MCP23017_I2C_ADDRESS, 16) {}
GpioMcp23017 gpio;
#endif
