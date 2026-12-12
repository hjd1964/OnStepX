#include "Si7021.h"
namespace onstep { namespace environment {
bool Si7021::readConfiguration(uint8_t &value) {
  const uint8_t command = 0xE7;
  return writeBytes(bus, &command, 1) && readBytes(bus, &value, 1);
}
bool Si7021::begin() {
  initialized = measuring = false;
  if (!readBytes || !writeBytes || !wait) return false;
  const uint8_t reset = 0xFE;
  if (!writeBytes(bus, &reset, 1)) return false;
  wait(20); // HTU21D reset <15 ms; bus is released during this initialization wait.
  uint8_t configuration;
  // Bit 1 resets to one on both devices (HTU21D: OTP reload disabled).
  // Requiring it also rejects all-zero bus replies, whose CRC would be valid.
  if (!readConfiguration(configuration) || (configuration & 0x83) != 0x02) return false;
  // HTU21D soft reset can retain its heater bit. Clear it explicitly and keep
  // every reserved bit as read; both families now use 14-bit T / 12-bit RH.
  const uint8_t desired = configuration & (uint8_t)~0x85;
  const uint8_t command[] = {0xE6, desired};
  if (!writeBytes(bus, command, sizeof(command)) || !readConfiguration(configuration) ||
      (configuration & 0xBF) != (desired & 0xBF)) return false;
  initialized = true;
  return true;
}
bool Si7021::start(Metric requested) {
  if (!initialized || measuring || (requested != Metric::Temperature && requested != Metric::Humidity)) return false;
  uint8_t configuration;
  if (!readConfiguration(configuration) || (configuration & 0x87) != 0x02) return false;
  const uint8_t command = requested == Metric::Temperature ? 0xF3 : 0xF5;
  if (!writeBytes(bus, &command, 1)) return false;
  metric = requested;
  startedAt = (uint32_t)millis();
  measuring = true;
  return true;
}
uint8_t Si7021::checksum(const uint8_t *data) {
  uint8_t crc = 0;
  for (uint8_t i = 0; i < 2; i++) {
    crc ^= data[i];
    for (uint8_t bit = 0; bit < 8; bit++) crc = (crc & 0x80) ? (uint8_t)((crc << 1) ^ 0x31) : (uint8_t)(crc << 1);
  }
  return crc;
}
Si7021::Result Si7021::poll(Sample &sample) {
  const uint32_t now = (uint32_t)millis();
  sample = Sample(capability(metric), now);
  if (!measuring) return Result::Failed;
  const uint32_t conversionElapsed = now - startedAt;
  // HTU21D needs up to 50 ms for temperature. Si7021 RH also performs an
  // automatic temperature conversion (12 + 10.8 ms); allow 30 ms for humidity.
  const uint32_t conversionWait = metric == Metric::Temperature ? 55UL : 30UL;
  if (conversionElapsed < conversionWait) return Result::Pending;
  measuring = false;
  if (conversionElapsed >= 20000UL) return Result::Failed;
  uint8_t data[3];
  if (!readBytes(bus, data, sizeof(data)) || checksum(data) != data[2]) return Result::Failed;
  // Check the type before clearing status bits, and CRC the unmodified frame.
  const uint8_t status = metric == Metric::Humidity ? 0x02 : 0x00;
  if ((data[1] & 0x02) != status) return Result::Failed;
  uint8_t configuration;
  if (!readConfiguration(configuration) || (configuration & 0x87) != 0x02) return Result::Failed;
  const uint16_t raw = ((uint16_t)data[0] << 8) | (data[1] & 0xFC);
  float value;
  if (metric == Metric::Temperature) {
    value = raw*(175.72F/65536.0F) - 46.85F;
    if (value < -40.0F || value > 125.0F) return Result::Failed;
  } else {
    value = raw*(125.0F/65536.0F) - 6.0F;
    if (value < 0) value = 0;
    if (value > 100) value = 100;
  }
  sample.set(metric, value);
  // This one-shot result belongs to its command, even if polling was delayed.
  sample.capturedAt = startedAt;
  return Result::Ready;
}
} }
