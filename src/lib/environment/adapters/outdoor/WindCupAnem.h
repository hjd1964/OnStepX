// -----------------------------------------------------------------------------------------------------------------
// gets windspeed in kph
// this is for a cup anemometer where each rotation causes switch (or hall effect) open/close event(s)
// counts the configured rising or falling edges to calculate wind speed
#pragma once

#include "../../../../Common.h"
#include "../../Selection.h"

#if defined(WEATHER_SENSOR_WIND_CUP) && WEATHER_SENSOR_WIND_CUP != OFF

// converts from PPM (pulses per minute) to KPH
#ifndef WEATHER_SENSOR_WIND_CUP2KPH
#define WEATHER_SENSOR_WIND_CUP2KPH(x) (x*0.086886F)
#endif

// setup anemometer
class CupAnem {
  public:
    bool init();
    void poll();

  private:
    bool active = false;
    uint32_t checkTime = 0, previousPulseCount = 0;

};

extern CupAnem cupAnem;

#endif
