// -----------------------------------------------------------------------------------------------------------------------------
// Analog for Temperature (TMP36, LM35, etc.)
#pragma once

#include "../../../../Common.h"
#include "../../Selection.h"

#if defined(WEATHER_SENSOR_T_ANALOG) && WEATHER_SENSOR_T_ANALOG != OFF

#ifndef WEATHER_SENSOR_T_ANALOG2DEGC
  #error "Define WEATHER_SENSOR_T_ANALOG2DEGC(x) to convert a normalized analog reading to Celsius."
#endif

class AnalogTemperaturew {
  public:
    bool init();
    void poll();

  private:
    bool active = false;
};

extern AnalogTemperaturew analogTemperaturew;

#endif
