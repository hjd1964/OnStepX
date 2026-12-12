// Native MLX90614 sky-temperature source.
#include "CloudMlx90614.h"
#include "../../Source.h"
#if WEATHER_SENSOR_CLOUD_MLX90614 != OFF
#include "../../../tasks/OnTask.h"
#include "../../mlx90614/Mlx90614Wire.h"
using namespace onstep::environment;
#ifndef WEATHER_SENSOR_CLOUD_MLX90614_WIRE
  #define WEATHER_SENSOR_CLOUD_MLX90614_WIRE HAL_WIRE
#endif
static Source sourceCloudMlx90614Outdoor(Slot::Outdoor, Mlx90614::capabilities(), "Melexis MLX90614");
#ifdef HAL_WIRE_CLOCK
  static Mlx90614Wire mlxSensor(WEATHER_SENSOR_CLOUD_MLX90614_WIRE, HAL_WIRE_CLOCK);
#else
  static Mlx90614Wire mlxSensor(WEATHER_SENSOR_CLOUD_MLX90614_WIRE);
#endif
void mlx90614Wrapper() { mlx90614w.poll(); }
bool Mlx90614w::init() {
  if (active) return true;
  if (!sourceCloudMlx90614Outdoor.available()) return false;
  WEATHER_SENSOR_CLOUD_MLX90614_WIRE.begin();
  #ifdef HAL_WIRE_CLOCK
    WEATHER_SENSOR_CLOUD_MLX90614_WIRE.setClock(HAL_WIRE_CLOCK);
  #endif
  tasks.yield(10); // Preserve the existing startup pause, with the bus released.
  const bool found = mlxSensor.begin(WEATHER_SENSOR_CLOUD_MLX90614);
  #ifdef HAL_WIRE_RESET_AFTER_CONNECT
    WEATHER_SENSOR_CLOUD_MLX90614_WIRE.end();
    WEATHER_SENSOR_CLOUD_MLX90614_WIRE.begin();
  #endif
  #ifdef HAL_WIRE_CLOCK
    WEATHER_SENSOR_CLOUD_MLX90614_WIRE.setClock(HAL_WIRE_CLOCK);
  #endif
  if (!found) { DLF("WRN: Mlx90614w.init(), MLX90614 not found or PEC failed"); return false; }
  if (!tasks.add(WEATHER_SENSOR_SAMPLE_PERIOD, 0, true, 7, mlx90614Wrapper, "weaMlx")) {
    DLF("WRN: Mlx90614w.init(), monitor task failed"); return false;
  }
  sourceCloudMlx90614Outdoor.attach();
  active = true;
  return true;
}
void Mlx90614w::poll() {
  if (!active) return;
  Sample sample;
  mlxSensor.readSample(sample);
  // Environment validation retains the existing -100..+100 C sky range.
  sourceCloudMlx90614Outdoor.publish(sample);
}
Mlx90614w mlx90614w;
#endif
