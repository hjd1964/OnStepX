#include "Bmp085.h"

namespace onstep { namespace environment {
namespace {
uint16_t bmp085Word(const uint8_t *data) {
  return ((uint16_t)data[0] << 8) | data[1];
}
// Match the datasheet's arithmetic right shifts, including negative values,
// without shifting negative signed operands. Intermediates stay within int64_t.
int64_t bmp085Shift(int64_t value, uint8_t bits) {
  const int64_t divisor = (int64_t)1 << bits;
  return value >= 0 ? value/divisor : -((-value + divisor - 1)/divisor);
}
}

bool Bmp085::begin(uint8_t oversampling) {
  initialized = false;
  if (!readRegister || !writeRegister || !wait || oversampling > 3) return false;
  uint8_t id;
  if (!readRegister(bus, 0xD0, &id, 1) || id != 0x55) return false;
  if (!writeRegister(bus, 0xE0, 0xB6)) return false;
  wait(10); // Allow the power-on reset sequence and factory trimming load.
  uint8_t calibration[22];
  if (!readRegister(bus, 0xAA, calibration, sizeof(calibration))) return false;
  // Bosch recommends checking every calibration word for zero/all-ones.
  for (uint8_t i = 0; i < sizeof(calibration); i += 2) {
    const uint16_t word = bmp085Word(calibration + i);
    if (word == 0 || word == 0xFFFF) return false;
  }
  ac1 = (int16_t)bmp085Word(calibration);
  ac2 = (int16_t)bmp085Word(calibration + 2);
  ac3 = (int16_t)bmp085Word(calibration + 4);
  ac4 = bmp085Word(calibration + 6);
  ac5 = bmp085Word(calibration + 8);
  ac6 = bmp085Word(calibration + 10);
  b1 = (int16_t)bmp085Word(calibration + 12);
  b2 = (int16_t)bmp085Word(calibration + 14);
  // MB (offset 16) is read and validated but is not used by the algorithm.
  mc = (int16_t)bmp085Word(calibration + 18);
  md = (int16_t)bmp085Word(calibration + 20);
  oversamplingSetting = oversampling;
  initialized = true;
  return true;
}

bool Bmp085::convert(uint8_t command, uint8_t milliseconds) {
  if (!writeRegister(bus, 0xF4, command)) return false;
  wait(milliseconds);
  // Check conversion completion and the latched command. A reset or bus error
  // must not turn old/reset data into a fresh reading.
  for (uint8_t attempt = 0; attempt < 10; attempt++) {
    uint8_t control;
    if (!readRegister(bus, 0xF4, &control, 1)) return false;
    if (!(control & 0x20)) return control == (command & 0xDF);
    wait(1);
  }
  return false;
}

bool Bmp085::readSample(Bmp085Sample &sample) {
  // Keep the pair's earliest acquisition time across cooperative conversion waits.
  sample = Sample(capabilities(), (uint32_t)millis());
  if (!initialized || !convert(0x2E, 5)) return false;
  uint8_t data[3];
  if (!readRegister(bus, 0xF6, data, 2)) return false;
  const int64_t rawTemperature = bmp085Word(data);
  // Bosch BMP085/BMP180 fixed-point compensation. Use wide intermediates to
  // handle corrupt input safely while preserving the specified integer rounding.
  const int64_t temperatureBase = bmp085Shift((rawTemperature - ac6)*ac5, 15);
  const int64_t temperatureDivisor = temperatureBase + md;
  if (temperatureDivisor == 0) return false;
  const int64_t fine = temperatureBase + (int64_t)mc*2048/temperatureDivisor;
  const float temperature = (float)bmp085Shift(fine + 8, 4)/10.0F;
  if (temperature < -40.0F || temperature > 85.0F) return false;

  const uint8_t pressureWait[] = {5, 8, 14, 26};
  if (!convert((uint8_t)(0x34 | (oversamplingSetting << 6)), pressureWait[oversamplingSetting]) ||
      !readRegister(bus, 0xF6, data, 3)) return false;
  const int64_t rawPressure = (((uint32_t)data[0] << 16) | ((uint32_t)data[1] << 8) | data[2]) >> (8 - oversamplingSetting);
  const int64_t delta = fine - 4000;
  const int64_t square = bmp085Shift(delta*delta, 12);
  const int64_t pressureOffset = (((int64_t)ac1*4 + bmp085Shift((int64_t)b2*square, 11) +
                                 bmp085Shift((int64_t)ac2*delta, 11))*((int64_t)1 << oversamplingSetting) + 2)/4;
  const int64_t scaleBase = bmp085Shift(bmp085Shift((int64_t)ac3*delta, 13) +
                                      bmp085Shift((int64_t)b1*square, 16) + 2, 2) + 32768;
  if (scaleBase <= 0 || rawPressure <= pressureOffset) return false;
  const int64_t scale = bmp085Shift((int64_t)ac4*scaleBase, 15);
  if (scale == 0) return false;
  const int64_t numerator = (rawPressure - pressureOffset)*(50000 >> oversamplingSetting);
  int64_t pressure = numerator < 0x80000000LL ? numerator*2/scale : (numerator/scale)*2;
  // Bound the coarse result before its quadratic correction, guarding malformed
  // calibration and raw data while allowing ample margin around the sensor range.
  if (pressure < 10000 || pressure > 200000) return false;
  const int64_t rounded = bmp085Shift(pressure, 8);
  pressure += bmp085Shift(bmp085Shift(rounded*rounded*3038, 16) +
                          bmp085Shift(-7357*pressure, 16) + 3791, 4);
  if (pressure < 30000 || pressure > 110000) return false;
  sample.set(Metric::Temperature, temperature);
  sample.set(Metric::Pressure, (float)pressure/100.0F);
  return true;
}
} }
