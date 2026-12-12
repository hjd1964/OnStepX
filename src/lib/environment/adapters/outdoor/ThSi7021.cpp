// Native Si7021/HTU21D outdoor source.
#include "ThSi7021.h"
#if WEATHER_SENSOR_TH_SI7021 != OFF
#include "../../si7021/Si7021Source.h"
#ifndef WEATHER_SENSOR_TH_SI7021_WIRE
  #define WEATHER_SENSOR_TH_SI7021_WIRE HAL_WIRE
#endif
static onstep::environment::Si7021Source si7021Outdoor(onstep::environment::Slot::Outdoor, WEATHER_SENSOR_TH_SI7021_WIRE);
void si7021Wrapper() { si7021w.poll(); }
bool Si7021w::init() { return si7021Outdoor.begin(WEATHER_SENSOR_TH_SI7021, si7021Wrapper, "weaSi7"); }
void Si7021w::poll() { si7021Outdoor.poll(); }
Si7021w si7021w;
#endif
