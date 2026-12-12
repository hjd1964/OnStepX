// BMP280 temperature and pressure source.
#include "TpBmp280.h"
#include "../../Source.h"

#if THERMOSTAT_SENSOR_TP_BMP280 != OFF || THERMOSTAT_SENSOR_TP_BMP280_SPI != OFF
#include "../../../tasks/OnTask.h"
using namespace onstep::environment;
static Source sourceTpBmp280Indoor(Slot::Indoor,
  capability(Metric::Temperature) | capability(Metric::Pressure), "Bosch BMP280");
static void bmp280WaitT(unsigned long ms) { tasks.yield(ms); }
#if THERMOSTAT_SENSOR_TP_BMP280_SPI != OFF
  #include "../../bmp280/Bmp280Spi.h"
  #ifdef SSPI_SHARED
    static Bmp280Spi bmp280SensorT(THERMOSTAT_SENSOR_TP_BMP280_SPI, SSPI_MOSI, SSPI_MISO, SSPI_SCK, bmp280WaitT);
  #else
    static Bmp280Spi bmp280SensorT(SPI, THERMOSTAT_SENSOR_TP_BMP280_SPI, bmp280WaitT);
  #endif
#else
  #include "../../bmp280/Bmp280Wire.h"
  static Bmp280Wire bmp280SensorT(HAL_WIRE, bmp280WaitT);
#endif

void thermostatBmp280Wrapper() { bmp280t.poll(); }
bool Bmp280t::init() {
  if (active) return true;
  if (!sourceTpBmp280Indoor.available()) return false;
  #if THERMOSTAT_SENSOR_TP_BMP280_SPI != OFF
    bool found = bmp280SensorT.begin();
  #else
    HAL_WIRE.begin();
    HAL_WIRE_SET_CLOCK();
    bool found = bmp280SensorT.begin(THERMOSTAT_SENSOR_TP_BMP280);
    #ifdef HAL_WIRE_RESET_AFTER_CONNECT
      HAL_WIRE.end();
      HAL_WIRE.begin();
    #endif
    HAL_WIRE_SET_CLOCK();
  #endif
  if (!found) { DLF("WRN: Bmp280t.init(), BMP280 not found"); return false; }
  if (!tasks.add(30000, 0, true, 7, thermostatBmp280Wrapper, "thsBmp")) {
    DLF("WRN: Bmp280t.init(), monitor task failed"); return false;
  }
  sourceTpBmp280Indoor.attach();
  active = true;
  return true;
}
void Bmp280t::poll() {
  if (!active) return;
  Bmp280Sample sample;
  bmp280SensorT.readSample(sample);
  sourceTpBmp280Indoor.publish(sample);
}
Bmp280t bmp280t;
#endif
