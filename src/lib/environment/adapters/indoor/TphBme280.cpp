// BME280 temperature, pressure and humidity source.
#include "TphBme280.h"
#include "../../Source.h"

#if THERMOSTAT_SENSOR_TPH_BME280 != OFF || THERMOSTAT_SENSOR_TPH_BME280_SPI != OFF
#include "../../../tasks/OnTask.h"
using namespace onstep::environment;
static Source sourceTphBme280Indoor(Slot::Indoor,
  capability(Metric::Temperature) | capability(Metric::Pressure) | capability(Metric::Humidity), "Bosch BME280");
static void bme280WaitT(unsigned long ms) { tasks.yield(ms); }
#if THERMOSTAT_SENSOR_TPH_BME280_SPI != OFF
  #include "../../bme280/Bme280Spi.h"
  #ifdef SSPI_SHARED
    static Bme280Spi bme280SensorT(THERMOSTAT_SENSOR_TPH_BME280_SPI, SSPI_MOSI, SSPI_MISO, SSPI_SCK, bme280WaitT);
  #else
    static Bme280Spi bme280SensorT(SPI, THERMOSTAT_SENSOR_TPH_BME280_SPI, bme280WaitT);
  #endif
#else
  #include "../../bme280/Bme280Wire.h"
  static Bme280Wire bme280SensorT(HAL_WIRE, bme280WaitT);
#endif

void thermostatBme280Wrapper() { bme280t.poll(); }
bool Bme280t::init() {
  if (active) return true;
  if (!sourceTphBme280Indoor.available()) return false;
  #if THERMOSTAT_SENSOR_TPH_BME280_SPI != OFF
    bool found = bme280SensorT.begin();
  #else
    HAL_WIRE.begin();
    HAL_WIRE_SET_CLOCK();
    bool found = bme280SensorT.begin(THERMOSTAT_SENSOR_TPH_BME280);
    #ifdef HAL_WIRE_RESET_AFTER_CONNECT
      HAL_WIRE.end();
      HAL_WIRE.begin();
    #endif
    HAL_WIRE_SET_CLOCK();
  #endif
  if (!found) { DLF("WRN: Bme280t.init(), BME280 not found"); return false; }
  if (!tasks.add(30000, 0, true, 7, thermostatBme280Wrapper, "thsBme")) {
    DLF("WRN: Bme280t.init(), monitor task failed"); return false;
  }
  sourceTphBme280Indoor.attach();
  active = true;
  return true;
}
void Bme280t::poll() {
  if (!active) return;
  Bme280Sample sample;
  bme280SensorT.readSample(sample);
  sourceTphBme280Indoor.publish(sample);
}
Bme280t bme280t;
#endif
