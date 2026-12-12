// Native I2C MCP23017 GPIO support.
#pragma once
#include "../mcp23x/Mcp23x.h"
#if defined(GPIO_DEVICE) && GPIO_DEVICE == MCP23017
class GpioMcp23017 : public GpioMcp23x {
  public:
    GpioMcp23017();
};
extern GpioMcp23017 gpio;
#endif
