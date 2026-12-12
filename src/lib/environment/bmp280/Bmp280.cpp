#include "Bmp280.h"
#include <math.h>

namespace onstep { namespace environment {
namespace {
uint16_t bmpLittleEndian(const uint8_t *bytes) {
  return (uint16_t)bytes[0] | ((uint16_t)bytes[1] << 8);
}
}

bool Bmp280::waitForIdle(uint8_t mask) {
  // Bounded even when a device never finishes resetting or converting.
  for (uint8_t attempt = 0; attempt < 100; attempt++) {
    uint8_t status;
    if (!readRegister(bus, 0xF3, &status, 1)) return false;
    if (!(status & mask)) return true;
    wait(1);
  }
  return false;
}

bool Bmp280::checkConfiguration() {
  uint8_t control;
  if (!readRegister(bus, 0xF4, &control, 1) || control != 0x24) return false;
  // Check filter and SPI mode; standby time has no effect in forced mode.
  return readRegister(bus, 0xF5, &control, 1) && !(control & 0x1D);
}

bool Bmp280::begin() {
  initialized = false;
  if (!readRegister || !writeRegister || !wait) return false;
  uint8_t id;
  if (!readRegister(bus, 0xD0, &id, 1) || id != 0x58) return false;
  if (!writeRegister(bus, 0xE0, 0xB6)) return false;
  wait(3); // Allow reset/NVM copying to start before checking im_update.
  if (!waitForIdle(0x01)) return false;

  uint8_t calibration[24];
  if (!readRegister(bus, 0x88, calibration, sizeof(calibration))) return false;
  t1 = bmpLittleEndian(calibration);
  t2 = (int16_t)bmpLittleEndian(calibration + 2);
  t3 = (int16_t)bmpLittleEndian(calibration + 4);
  p1 = bmpLittleEndian(calibration + 6);
  p2 = (int16_t)bmpLittleEndian(calibration + 8);
  p3 = (int16_t)bmpLittleEndian(calibration + 10);
  p4 = (int16_t)bmpLittleEndian(calibration + 12);
  p5 = (int16_t)bmpLittleEndian(calibration + 14);
  p6 = (int16_t)bmpLittleEndian(calibration + 16);
  p7 = (int16_t)bmpLittleEndian(calibration + 18);
  p8 = (int16_t)bmpLittleEndian(calibration + 20);
  p9 = (int16_t)bmpLittleEndian(calibration + 22);
  if (t1 == 0 || t1 == 0xFFFF || p1 == 0 || p1 == 0xFFFF) return false;

  // x1 temperature/pressure, filter off, initially asleep to limit self-heating.
  if (!writeRegister(bus, 0xF5, 0x00) || !writeRegister(bus, 0xF4, 0x24)) return false;
  if (!checkConfiguration()) return false;
  initialized = true;
  return true;
}

bool Bmp280::readSample(Bmp280Sample &sample) {
  sample = Sample(capabilities(), (uint32_t)millis());
  if (!initialized || !writeRegister(bus, 0xF4, 0x25)) return false;
  // Date this conversion when triggered, not when a delayed task reads it.
  sample.capturedAt = (uint32_t)millis();
  // x1 temperature/pressure conversion takes at most 6.4 ms (datasheet 3.8.1).
  // Forced mode automatically returns to sleep after this one measurement.
  wait(7);
  if (!waitForIdle(0x09) || !checkConfiguration()) return false;
  uint8_t data[6];
  // A single burst keeps all channels on the same compensated sample.
  if (!readRegister(bus, 0xF7, data, sizeof(data))) return false;
  const uint32_t rawPressure = ((uint32_t)data[0] << 12) | ((uint32_t)data[1] << 4) | (data[2] >> 4);
  const uint32_t rawTemperature = ((uint32_t)data[3] << 12) | ((uint32_t)data[4] << 4) | (data[5] >> 4);
  if (rawTemperature == 0x80000 || rawPressure == 0x80000) return false;

  // Bosch BMP280 datasheet section 8.1: factory trimming compensation.
  const double temperatureDelta = rawTemperature / 131072.0 - t1 / 8192.0;
  const double temperatureFine = (rawTemperature / 16384.0 - t1 / 1024.0) * t2 +
                      temperatureDelta * temperatureDelta * t3;
  const double temperature = temperatureFine / 5120.0;
  const int32_t fine = (int32_t)temperatureFine;
  double pressureBase = fine / 2.0 - 64000.0;
  double pressureOffset = pressureBase * pressureBase * p6 / 32768.0 +
                          pressureBase * p5 * 2.0;
  pressureOffset = pressureOffset / 4.0 + p4 * 65536.0;
  const double divisor = (1.0 + (p3 * pressureBase * pressureBase / 524288.0 +
                                p2 * pressureBase) / 524288.0 / 32768.0) * p1;
  if (divisor <= 0.0) return false;
  double pressure = (1048576.0 - rawPressure - pressureOffset / 4096.0) * 6250.0 / divisor;
  pressure += (p9 * pressure * pressure / 2147483648.0 + p8 * pressure / 32768.0 + p7) / 16.0;
  pressure /= 100.0;
  if (!isfinite(temperature) || !isfinite(pressure) ||
      temperature < -40.0 || temperature > 85.0 || pressure < 300.0 || pressure > 1100.0) return false;
  sample.set(Metric::Temperature, (float)temperature);
  sample.set(Metric::Pressure, (float)pressure);
  return true;
}

} }
