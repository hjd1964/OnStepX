// BMP085/BMP180 temperature and pressure source.
#include "TpBmp085.h"
#include "../../Source.h"
#if THERMOSTAT_SENSOR_TP_BMP085 != OFF
#include "../../../tasks/OnTask.h"
#include "../../bmp085/Bmp085Wire.h"
using namespace onstep::environment;
static Source sourceTpBmp085Indoor(Slot::Indoor,
  capability(Metric::Temperature) | capability(Metric::Pressure), "Bosch BMP085/BMP180");
static void bmp085WaitT(unsigned long ms) { tasks.yield(ms); }
static Bmp085Wire bmp085SensorT(HAL_WIRE, bmp085WaitT);
void thermostatBmp085Wrapper() { bmp085t.poll(); }

bool Bmp085t::init() {
  if (active) return true;
  if (!sourceTpBmp085Indoor.available()) return false;
  HAL_WIRE.begin();
  HAL_WIRE_SET_CLOCK();
  const bool found = bmp085SensorT.begin(THERMOSTAT_SENSOR_TP_BMP085);
  #ifdef HAL_WIRE_RESET_AFTER_CONNECT
    HAL_WIRE.end();
    HAL_WIRE.begin();
  #endif
  HAL_WIRE_SET_CLOCK();
  if (!found) { DLF("WRN: Bmp085t.init(), BMP085/BMP180 not found"); return false; }
  if (!tasks.add(30000, 0, true, 7, thermostatBmp085Wrapper, "ths085")) {
    DLF("WRN: Bmp085t.init(), monitor task failed"); return false;
  }
  sourceTpBmp085Indoor.attach();
  active = true;
  return true;
}
void Bmp085t::poll() {
  if (!active) return;
  Bmp085Sample sample;
  bmp085SensorT.readSample(sample);
  sourceTpBmp085Indoor.publish(sample);
}
Bmp085t bmp085t;
#endif
