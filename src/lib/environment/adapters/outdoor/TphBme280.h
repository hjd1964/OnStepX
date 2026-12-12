// -----------------------------------------------------------------------------------------------------------------------------
// BME280 (I2C or SPI) for Temperature, Pressure, and Humidity
#pragma once

#include "../../../../Common.h"
#include "../../Selection.h"

#if WEATHER_SENSOR_TPH_BME280 != OFF || WEATHER_SENSOR_TPH_BME280_SPI != OFF

class Bme280w {
  public:
    bool init();
    void poll();

  private:
    bool active = false;
};

extern Bme280w bme280w;

#endif
