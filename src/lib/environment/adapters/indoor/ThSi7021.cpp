// Native Si7021/HTU21D indoor source.
#include "ThSi7021.h"
#if THERMOSTAT_SENSOR_TH_SI7021 != OFF
#include "../../si7021/Si7021Source.h"
#ifndef THERMOSTAT_SENSOR_TH_SI7021_WIRE
  #define THERMOSTAT_SENSOR_TH_SI7021_WIRE HAL_WIRE
#endif
static onstep::environment::Si7021Source si7021Indoor(onstep::environment::Slot::Indoor, THERMOSTAT_SENSOR_TH_SI7021_WIRE);
void thermostatSi7021Wrapper() { si7021t.poll(); }
bool Si7021t::init() { return si7021Indoor.begin(THERMOSTAT_SENSOR_TH_SI7021, thermostatSi7021Wrapper, "thsSi7"); }
void Si7021t::poll() { si7021Indoor.poll(); }
Si7021t si7021t;
#endif
