// -----------------------------------------------------------------------------------------------------------------------------
// BMP280 (I2C or SPI) for inside Temperature and Pressure
#pragma once

#include "../../../../Common.h"
#include "../../Selection.h"

#if THERMOSTAT_SENSOR_TP_BMP280 != OFF || THERMOSTAT_SENSOR_TP_BMP280_SPI != OFF

class Bmp280t {
  public:
    bool init();
    void poll();

  private:
    bool active = false;
};

extern Bmp280t bmp280t;

#endif
