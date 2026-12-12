// -----------------------------------------------------------------------------------
// axis servo TMC2130 DC motor driver
#pragma once

#include <Arduino.h>
#include "../../../../../../../Common.h"

#ifdef SERVO_TMC2130_DC_PRESENT

#include "../../DcServoDriver.h"

#include "../../../tmc/TmcNative.h"
#include "../../../../../../tmc/drivers/tmc2130/Tmc2130.h"

class ServoTmc2130DC : public ServoDcDriver {
  public:
    // constructor
    ServoTmc2130DC(uint8_t axisNumber, const ServoPins *Pins, const ServoSettings *Settings, float pwmMinimum, float pwmMaximum);

    // decodes driver model and sets up the pin modes
    bool init(bool reverse);

    // enable or disable the driver using the enable pin or other method
    void enable(bool state);

    // get the driver name
    const char* name() { return "DC TMC2130 (SPI)"; }

  private:
    // Preserve a working driver; failed startup reuses any allocated backend.
    bool initSucceeded = false;

    // motor control pwm update
    // \param power01 in -1.0 to 1.0 units
    void pwmUpdate(float power01);
    
    // read status info. from driver
    void readStatus();

    onstep::tmc::Tmc2130 driver;
    onstep::tmc::SpiTransport spi;
};

#endif
