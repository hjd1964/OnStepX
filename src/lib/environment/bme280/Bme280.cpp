#include "Bme280.h"
#include <math.h>

namespace onstep { namespace environment {
namespace {
uint16_t littleEndian(const uint8_t *bytes) {
  return (uint16_t)bytes[0] | ((uint16_t)bytes[1] << 8);
}
int16_t signed12(uint16_t value) {
  return value & 0x800 ? (int16_t)(value - 4096) : (int16_t)value;
}
}

bool Bme280::waitForIdle(uint8_t mask) {
  // Bounded even when a device never finishes resetting or converting.
  for (uint8_t attempt = 0; attempt < 100; attempt++) {
    uint8_t status;
    if (!readRegister(bus, 0xF3, &status, 1)) return false;
    if (!(status & mask)) return true;
    wait(1);
  }
  return false;
}

bool Bme280::checkConfiguration() {
  uint8_t control;
  if (!readRegister(bus, 0xF4, &control, 1) || control != 0x24) return false;
  if (!readRegister(bus, 0xF2, &control, 1) || (control & 0x07) != 0x01) return false;
  // Check filter and SPI mode; standby time has no effect in forced mode.
  return readRegister(bus, 0xF5, &control, 1) && !(control & 0x1D);
}

bool Bme280::begin() {
  initialized = false;
  if (!readRegister || !writeRegister || !wait) return false;
  uint8_t id;
  if (!readRegister(bus, 0xD0, &id, 1) || id != 0x60) return false;
  if (!writeRegister(bus, 0xE0, 0xB6)) return false;
  wait(3); // Allow reset/NVM copying to start before checking im_update.
  if (!waitForIdle(0x01)) return false;

  uint8_t calibration[26], humidity[7];
  if (!readRegister(bus, 0x88, calibration, sizeof(calibration)) ||
      !readRegister(bus, 0xE1, humidity, sizeof(humidity))) return false;
  t1 = littleEndian(calibration);
  t2 = (int16_t)littleEndian(calibration + 2);
  t3 = (int16_t)littleEndian(calibration + 4);
  p1 = littleEndian(calibration + 6);
  p2 = (int16_t)littleEndian(calibration + 8);
  p3 = (int16_t)littleEndian(calibration + 10);
  p4 = (int16_t)littleEndian(calibration + 12);
  p5 = (int16_t)littleEndian(calibration + 14);
  p6 = (int16_t)littleEndian(calibration + 16);
  p7 = (int16_t)littleEndian(calibration + 18);
  p8 = (int16_t)littleEndian(calibration + 20);
  p9 = (int16_t)littleEndian(calibration + 22);
  h1 = calibration[25];
  h2 = (int16_t)littleEndian(humidity);
  h3 = humidity[2];
  h4 = signed12(((uint16_t)humidity[3] << 4) | (humidity[4] & 15));
  h5 = signed12(((uint16_t)humidity[5] << 4) | (humidity[4] >> 4));
  h6 = (int8_t)humidity[6];
  if (t1 == 0 || t1 == 0xFFFF || p1 == 0 || p1 == 0xFFFF) return false;

  // Humidity oversampling latches only when ctrl_meas is written afterwards.
  if (!writeRegister(bus, 0xF2, 0x01) || !writeRegister(bus, 0xF5, 0x00) ||
      !writeRegister(bus, 0xF4, 0x24)) return false;
  if (!checkConfiguration()) return false;
  initialized = true;
  return true;
}

bool Bme280::readSample(Bme280Sample &sample) {
  sample = Sample(capabilities(), (uint32_t)millis());
  if (!initialized || !writeRegister(bus, 0xF4, 0x25)) return false;
  // Date this conversion when triggered, not when a delayed task reads it.
  sample.capturedAt = (uint32_t)millis();
  // At x1 on all three channels the maximum conversion time is 9.3 ms.
  wait(10);
  if (!waitForIdle(0x09) || !checkConfiguration()) return false;
  uint8_t data[8];
  // A single burst keeps all channels on the same compensated sample.
  if (!readRegister(bus, 0xF7, data, sizeof(data))) return false;
  const uint32_t rawPressure = ((uint32_t)data[0] << 12) | ((uint32_t)data[1] << 4) | (data[2] >> 4);
  const uint32_t rawTemperature = ((uint32_t)data[3] << 12) | ((uint32_t)data[4] << 4) | (data[5] >> 4);
  const uint16_t rawHumidity = ((uint16_t)data[6] << 8) | data[7];
  if (rawTemperature == 0x80000 || rawPressure == 0x80000) return false;

  // Bosch BME280 datasheet section 8.1: factory trimming compensation.
  const double temperatureDelta = rawTemperature / 131072.0 - t1 / 8192.0;
  const double temperatureFine = (rawTemperature / 16384.0 - t1 / 1024.0) * t2 +
                      temperatureDelta * temperatureDelta * t3;
  const double temperature = temperatureFine / 5120.0;
  // Bosch carries an integer t_fine into pressure/humidity compensation.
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
  const double humidityBase = fine - 76800.0;
  double humidity = (rawHumidity - (h4 * 64.0 + h5 * humidityBase / 16384.0)) *
                    (h2 / 65536.0 * (1.0 + h6 * humidityBase / 67108864.0 *
                    (1.0 + h3 * humidityBase / 67108864.0)));
  humidity *= 1.0 - h1 * humidity / 524288.0;
  if (!isfinite(temperature) || !isfinite(pressure) || !isfinite(humidity) ||
      temperature < -40.0 || temperature > 85.0 || pressure < 300.0 || pressure > 1100.0) return false;
  if (humidity < 0.0) humidity = 0.0;
  if (humidity > 100.0) humidity = 100.0;
  sample.set(Metric::Temperature, (float)temperature);
  sample.set(Metric::Pressure, (float)pressure);
  sample.set(Metric::Humidity, (float)humidity);
  return true;
}

} }
