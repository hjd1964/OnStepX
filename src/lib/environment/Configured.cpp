#include "Selection.h"
#include "Environment.h"
#include "adapters/outdoor/CloudMlx90614.h"
#include "adapters/outdoor/RainDigital.h"
#include "adapters/outdoor/RainGeneric.h"
#include "adapters/outdoor/SkyQTsl2591.h"
#include "adapters/outdoor/TAnalog.h"
#include "adapters/outdoor/ThDht.h"
#include "adapters/outdoor/ThSi7021.h"
#include "adapters/outdoor/TpBmp085.h"
#include "adapters/outdoor/TpBmp280.h"
#include "adapters/outdoor/TphBme280.h"
#include "adapters/outdoor/WindCupAnem.h"
#include "adapters/outdoor/WindModernRevP.h"
#include "adapters/indoor/TAnalog.h"
#include "adapters/indoor/ThDht.h"
#include "adapters/indoor/ThSi7021.h"
#include "adapters/indoor/TpBmp085.h"
#include "adapters/indoor/TpBmp280.h"
#include "adapters/indoor/TphBme280.h"

namespace onstep { namespace environment {
void Environment::init() {
  if (initialized) return;
  initialized = true;

  setMaxAge(Slot::Outdoor, WEATHER_SENSOR_TIMEOUT*1000UL);

  #if WEATHER_SENSOR_TPH_BME280 != OFF || WEATHER_SENSOR_TPH_BME280_SPI != OFF
    bme280w.init();
  #endif

  #if WEATHER_SENSOR_TP_BMP280 != OFF || WEATHER_SENSOR_TP_BMP280_SPI != OFF
    bmp280w.init();
  #endif

  #if defined(WEATHER_SENSOR_TP_BMP085) && WEATHER_SENSOR_TP_BMP085 != OFF
    bmp085w.init();
  #endif

  #if defined(WEATHER_SENSOR_TH_SI7021) && WEATHER_SENSOR_TH_SI7021 != OFF
    si7021w.init();
  #endif

  #if defined(WEATHER_SENSOR_T_ANALOG) && WEATHER_SENSOR_T_ANALOG != OFF
    analogTemperaturew.init();
  #endif

  #if defined(WEATHER_SENSOR_TH_DHT) && WEATHER_SENSOR_TH_DHT != OFF
    dhtw.init();
  #endif

  #if defined(WEATHER_SENSOR_WIND_CUP) && WEATHER_SENSOR_WIND_CUP != OFF
    cupAnem.init();
  #endif

  #if defined(WEATHER_SENSOR_WIND_REV_P) && WEATHER_SENSOR_WIND_REV_P != OFF
    windRevP.init();
  #endif

  #if defined(WEATHER_SENSOR_RAIN_GENERIC) && WEATHER_SENSOR_RAIN_GENERIC != OFF
    rainGeneric.init();
  #endif

  #if defined(WEATHER_SENSOR_RAIN_DIGITAL) && WEATHER_SENSOR_RAIN_DIGITAL != OFF
    rainDigital.init();
  #endif

  #if defined(WEATHER_SENSOR_CLOUD_MLX90614) && WEATHER_SENSOR_CLOUD_MLX90614 != OFF
    mlx90614w.init();
  #endif

  #if defined(WEATHER_SENSOR_SKYQ_TSL2591) && WEATHER_SENSOR_SKYQ_TSL2591 != OFF
    tsl2591w.init();
  #endif

  setMaxAge(Slot::Indoor, THERMOSTAT_SENSOR_TIMEOUT*1000UL);

  #if THERMOSTAT_SENSOR_TPH_BME280 != OFF || THERMOSTAT_SENSOR_TPH_BME280_SPI != OFF
    bme280t.init();
  #endif

  #if THERMOSTAT_SENSOR_TP_BMP280 != OFF || THERMOSTAT_SENSOR_TP_BMP280_SPI != OFF
    bmp280t.init();
  #endif

  #if defined(THERMOSTAT_SENSOR_TP_BMP085) && THERMOSTAT_SENSOR_TP_BMP085 != OFF
    bmp085t.init();
  #endif

  #if defined(THERMOSTAT_SENSOR_TH_SI7021) && THERMOSTAT_SENSOR_TH_SI7021 != OFF
    si7021t.init();
  #endif

  #if defined(THERMOSTAT_SENSOR_TH_DHT) && THERMOSTAT_SENSOR_TH_DHT != OFF
    dhtt.init();
  #endif

  #if defined(THERMOSTAT_SENSOR_T_ANALOG) && THERMOSTAT_SENSOR_T_ANALOG != OFF
    analogTemperaturet.init();
  #endif
}
} }
