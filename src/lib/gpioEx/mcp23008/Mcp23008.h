// Native I2C MCP23008 GPIO support.
#pragma once
#include "../mcp23x/Mcp23x.h"
#if defined(GPIO_DEVICE) && GPIO_DEVICE == MCP23008
class GpioMcp23008 : public GpioMcp23x {
  public:
    GpioMcp23008();
};
extern GpioMcp23008 gpio;
#endif
