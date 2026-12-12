#include "Mlx90614.h"
namespace onstep { namespace environment {
bool Mlx90614::readWord(uint8_t command, uint16_t &value) {
  uint8_t frame[3];
  if (!readFrame(bus, address, command, frame)) return false;
  // PEC covers both address bytes, the command, and little-endian data.
  const uint8_t data[] = {(uint8_t)(address << 1), command, (uint8_t)((address << 1) | 1), frame[0], frame[1]};
  uint8_t crc = 0;
  for (uint8_t byte : data) {
    crc ^= byte;
    for (uint8_t bit = 0; bit < 8; bit++) crc = (crc & 0x80) ? (uint8_t)((crc << 1) ^ 0x07) : (uint8_t)(crc << 1);
  }
  if (crc != frame[2]) return false;
  value = (uint16_t)frame[0] | ((uint16_t)frame[1] << 8);
  return true;
}
bool Mlx90614::begin(uint8_t deviceAddress) {
  initialized = false;
  if (!readFrame || deviceAddress == 0 || deviceAddress > 0x7F) return false;
  address = deviceAddress;
  uint16_t id;
  // Probe a read-only ID word instead of requiring a temperature during POR.
  initialized = readWord(0x3C, id);
  return initialized;
}
bool Mlx90614::readSample(Sample &sample) {
  sample = Sample(capabilities(), (uint32_t)millis());
  if (!initialized) return false;
  uint16_t raw;
  if (!readWord(0x07, raw) || raw == 0 || (raw & 0x8000)) return false;
  sample.set(Metric::SkyTemperature, raw*0.02F - 273.15F);
  sample.capturedAt = (uint32_t)millis();
  return true;
}
} }
