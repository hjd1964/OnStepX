// -----------------------------------------------------------------------------------------------------------------------------
// BMP280 (I2C or SPI) for Temperature and Pressure
#pragma once

#include "../../../../Common.h"
#include "../../Selection.h"

#if WEATHER_SENSOR_TP_BMP280 != OFF || WEATHER_SENSOR_TP_BMP280_SPI != OFF

class Bmp280w {
  public:
    bool init();
    void poll();

  private:
    bool active = false;
};

extern Bmp280w bmp280w;

#endif
