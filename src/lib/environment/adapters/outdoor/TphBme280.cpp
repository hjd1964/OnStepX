// BME280 temperature, pressure and humidity source.
#include "TphBme280.h"
#include "../../Source.h"

#if WEATHER_SENSOR_TPH_BME280 != OFF || WEATHER_SENSOR_TPH_BME280_SPI != OFF
#include "../../../tasks/OnTask.h"
using namespace onstep::environment;
static Source sourceTphBme280Outdoor(Slot::Outdoor,
  capability(Metric::Temperature) | capability(Metric::Pressure) | capability(Metric::Humidity), "Bosch BME280");
static void bme280WaitW(unsigned long ms) { tasks.yield(ms); }
#if WEATHER_SENSOR_TPH_BME280_SPI != OFF
  #include "../../bme280/Bme280Spi.h"
  #ifdef SSPI_SHARED
    static Bme280Spi bme280SensorW(WEATHER_SENSOR_TPH_BME280_SPI, SSPI_MOSI, SSPI_MISO, SSPI_SCK, bme280WaitW);
  #else
    static Bme280Spi bme280SensorW(SPI, WEATHER_SENSOR_TPH_BME280_SPI, bme280WaitW);
  #endif
#else
  #include "../../bme280/Bme280Wire.h"
  static Bme280Wire bme280SensorW(HAL_WIRE, bme280WaitW);
#endif

void bme280Wrapper() { bme280w.poll(); }
bool Bme280w::init() {
  if (active) return true;
  if (!sourceTphBme280Outdoor.available()) return false;
  #if WEATHER_SENSOR_TPH_BME280_SPI != OFF
    bool found = bme280SensorW.begin();
  #else
    HAL_WIRE.begin();
    HAL_WIRE_SET_CLOCK();
    bool found = bme280SensorW.begin(WEATHER_SENSOR_TPH_BME280);
    #ifdef HAL_WIRE_RESET_AFTER_CONNECT
      HAL_WIRE.end();
      HAL_WIRE.begin();
    #endif
    HAL_WIRE_SET_CLOCK();
  #endif
  if (!found) { DLF("WRN: Bme280w.init(), BME280 not found"); return false; }
  if (!tasks.add(30000, 0, true, 7, bme280Wrapper, "weaBme")) {
    DLF("WRN: Bme280w.init(), monitor task failed"); return false;
  }
  sourceTphBme280Outdoor.attach();
  active = true;
  return true;
}
void Bme280w::poll() {
  if (!active) return;
  Bme280Sample sample;
  bme280SensorW.readSample(sample);
  sourceTphBme280Outdoor.publish(sample);
}
Bme280w bme280w;
#endif
