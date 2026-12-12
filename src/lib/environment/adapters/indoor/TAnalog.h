// -----------------------------------------------------------------------------------------------------------------------------
// Analog for inside Temperature (TMP36, LM35, etc.)
#pragma once

#include "../../../../Common.h"
#include "../../Selection.h"

#if defined(THERMOSTAT_SENSOR_T_ANALOG) && THERMOSTAT_SENSOR_T_ANALOG != OFF

#ifndef THERMOSTAT_SENSOR_T_ANALOG2DEGC
  #error "Define THERMOSTAT_SENSOR_T_ANALOG2DEGC(x) to convert a normalized analog reading to Celsius."
#endif

class AnalogTemperaturet {
  public:
    bool init();
    void poll();

  private:
    bool active = false;
};

extern AnalogTemperaturet analogTemperaturet;

#endif
