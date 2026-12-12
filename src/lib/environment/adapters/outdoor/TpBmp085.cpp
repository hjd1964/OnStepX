// BMP085/BMP180 temperature and pressure source.
#include "TpBmp085.h"
#include "../../Source.h"
#if WEATHER_SENSOR_TP_BMP085 != OFF
#include "../../../tasks/OnTask.h"
#include "../../bmp085/Bmp085Wire.h"
using namespace onstep::environment;
static Source sourceTpBmp085Outdoor(Slot::Outdoor,
  capability(Metric::Temperature) | capability(Metric::Pressure), "Bosch BMP085/BMP180");
static void bmp085WaitW(unsigned long ms) { tasks.yield(ms); }
static Bmp085Wire bmp085SensorW(HAL_WIRE, bmp085WaitW);
void bmp085Wrapper() { bmp085w.poll(); }

bool Bmp085w::init() {
  if (active) return true;
  if (!sourceTpBmp085Outdoor.available()) return false;
  HAL_WIRE.begin();
  HAL_WIRE_SET_CLOCK();
  const bool found = bmp085SensorW.begin(WEATHER_SENSOR_TP_BMP085);
  #ifdef HAL_WIRE_RESET_AFTER_CONNECT
    HAL_WIRE.end();
    HAL_WIRE.begin();
  #endif
  HAL_WIRE_SET_CLOCK();
  if (!found) { DLF("WRN: Bmp085w.init(), BMP085/BMP180 not found"); return false; }
  if (!tasks.add(30000, 0, true, 7, bmp085Wrapper, "wea085")) {
    DLF("WRN: Bmp085w.init(), monitor task failed"); return false;
  }
  sourceTpBmp085Outdoor.attach();
  active = true;
  return true;
}
void Bmp085w::poll() {
  if (!active) return;
  Bmp085Sample sample;
  bmp085SensorW.readSample(sample);
  sourceTpBmp085Outdoor.publish(sample);
}
Bmp085w bmp085w;
#endif
