// -----------------------------------------------------------------------------------------------------------------------------
// BME280 (I2C or SPI) for inside Temperature, Pressure, and Humidity
#pragma once

#include "../../../../Common.h"
#include "../../Selection.h"

#if THERMOSTAT_SENSOR_TPH_BME280 != OFF || THERMOSTAT_SENSOR_TPH_BME280_SPI != OFF

class Bme280t {
  public:
    bool init();
    void poll();

  private:
    bool active = false;
};

extern Bme280t bme280t;

#endif
