// -----------------------------------------------------------------------------------------------------------------------------
// Si7021 for inside Temperature and Relative Humidity
#pragma once

#include "../../../../Common.h"
#include "../../Selection.h"

#if defined(THERMOSTAT_SENSOR_TH_SI7021) && THERMOSTAT_SENSOR_TH_SI7021 != OFF

class Si7021t {
  public:
    bool init();
    void poll();

};

extern Si7021t si7021t;

#endif
