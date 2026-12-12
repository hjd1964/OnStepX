// BMP280 temperature and pressure source.
#include "TpBmp280.h"
#include "../../Source.h"

#if WEATHER_SENSOR_TP_BMP280 != OFF || WEATHER_SENSOR_TP_BMP280_SPI != OFF
#include "../../../tasks/OnTask.h"
using namespace onstep::environment;
static Source sourceTpBmp280Outdoor(Slot::Outdoor,
  capability(Metric::Temperature) | capability(Metric::Pressure), "Bosch BMP280");
static void bmp280WaitW(unsigned long ms) { tasks.yield(ms); }
#if WEATHER_SENSOR_TP_BMP280_SPI != OFF
  #include "../../bmp280/Bmp280Spi.h"
  #ifdef SSPI_SHARED
    static Bmp280Spi bmp280SensorW(WEATHER_SENSOR_TP_BMP280_SPI, SSPI_MOSI, SSPI_MISO, SSPI_SCK, bmp280WaitW);
  #else
    static Bmp280Spi bmp280SensorW(SPI, WEATHER_SENSOR_TP_BMP280_SPI, bmp280WaitW);
  #endif
#else
  #include "../../bmp280/Bmp280Wire.h"
  static Bmp280Wire bmp280SensorW(HAL_WIRE, bmp280WaitW);
#endif

void bmp280Wrapper() { bmp280w.poll(); }
bool Bmp280w::init() {
  if (active) return true;
  if (!sourceTpBmp280Outdoor.available()) return false;
  #if WEATHER_SENSOR_TP_BMP280_SPI != OFF
    bool found = bmp280SensorW.begin();
  #else
    HAL_WIRE.begin();
    HAL_WIRE_SET_CLOCK();
    bool found = bmp280SensorW.begin(WEATHER_SENSOR_TP_BMP280);
    #ifdef HAL_WIRE_RESET_AFTER_CONNECT
      HAL_WIRE.end();
      HAL_WIRE.begin();
    #endif
    HAL_WIRE_SET_CLOCK();
  #endif
  if (!found) { DLF("WRN: Bmp280w.init(), BMP280 not found"); return false; }
  if (!tasks.add(30000, 0, true, 7, bmp280Wrapper, "weaBmp")) {
    DLF("WRN: Bmp280w.init(), monitor task failed"); return false;
  }
  sourceTpBmp280Outdoor.attach();
  active = true;
  return true;
}
void Bmp280w::poll() {
  if (!active) return;
  Bmp280Sample sample;
  bmp280SensorW.readSample(sample);
  sourceTpBmp280Outdoor.publish(sample);
}
Bmp280w bmp280w;
#endif
