// Independently implemented from ams OSRAM TSL2591 DS000338 v3-00,
// Electrical Characteristics and Register Description. No photometry model.
#include "Tsl2591.h"

namespace onstep { namespace environment {
namespace {
constexpr uint8_t ENABLE = 0x00, CONFIG = 0x01, ID = 0x12, STATUS = 0x13, ADC_DATA = 0x14;
constexpr uint8_t ALS_ON = 0x03, ADC_VALID = 0x01;
}

bool Tsl2591::stop() {
  measuring = false;
  return writeRegister && writeRegister(bus, ENABLE, 0);
}

bool Tsl2591::begin() {
  initialized = false;
  measuring = false;
  if (!readRegister || !writeRegister || !stop()) return false;
  uint8_t value;
  if (!readRegister(bus, ID, &value, 1) || value != 0x50 ||
      !readRegister(bus, ENABLE, &value, 1) || value != 0) return false;
  initialized = true;
  return true;
}

bool Tsl2591::start(Gain gain, uint16_t integrationMs) {
  if (!initialized || measuring || (uint8_t)gain > 3 ||
      integrationMs < 100 || integrationMs > 600 || integrationMs%100 != 0) return false;
  selectedGain = gain;
  selectedTime = integrationMs;
  selectedControl = (uint8_t)(((uint8_t)gain << 4) | (integrationMs/100 - 1));
  // AEN starts a new validity interval. Write reserved bits as zero, leave
  // interrupts disabled, and check the configuration before starting the ADCs.
  uint8_t value;
  if (!stop() || !writeRegister(bus, CONFIG, selectedControl) ||
      !readRegister(bus, CONFIG, &value, 1) || value != selectedControl ||
      !writeRegister(bus, ENABLE, ALS_ON)) { fail(); return false; }
  startedAt = (uint32_t)millis();
  measuring = true;
  return true;
}

Tsl2591::Result Tsl2591::fail() {
  stop();
  return Result::Failed;
}

Tsl2591::Result Tsl2591::poll(Reading &adcReading) {
  adcReading = Reading();
  if (!measuring) return Result::Failed;
  const uint32_t conversionElapsed = (uint32_t)millis() - startedAt;
  // Datasheet ALS Characteristics: each nominal 100 ms step takes 95..105 ms.
  // An extra 200 ms allows callback/bus scheduling before missing validity fails.
  const uint32_t maximumIntegration = (uint32_t)(selectedTime/100)*105UL;
  if (conversionElapsed >= 20000UL) return fail(); // Bound abandoned/delayed acquisitions.
  if (conversionElapsed < maximumIntegration) return Result::Pending;
  uint8_t value;
  if (!readRegister(bus, STATUS, &value, 1)) return fail();
  if (!(value & ADC_VALID)) return conversionElapsed < maximumIntegration + 200UL ? Result::Pending : fail();
  if (!readRegister(bus, CONFIG, &value, 1) || value != selectedControl ||
      !readRegister(bus, ENABLE, &value, 1) || value != ALS_ON) return fail();
  uint8_t bytes[4];
  // Datasheet ALS Data Register: low byte latches that channel's high byte;
  // Reading all four sequentially minimizes skew between the two channels.
  if (!readRegister(bus, ADC_DATA, bytes, sizeof(bytes))) return fail();
  const uint32_t capturedAt = (uint32_t)millis();
  if (!stop()) return Result::Failed;
  adcReading.channel0 = (uint16_t)bytes[0] | ((uint16_t)bytes[1] << 8);
  adcReading.channel1 = (uint16_t)bytes[2] | ((uint16_t)bytes[3] << 8);
  adcReading.gain = selectedGain;
  adcReading.integrationMs = selectedTime;
  adcReading.capturedAt = capturedAt;
  // Datasheet Control Register: 100 ms clips at 36863, longer times at 65535.
  const uint16_t limit = selectedTime == 100 ? 36863 : 65535;
  adcReading.saturated = adcReading.channel0 >= limit || adcReading.channel1 >= limit;
  return Result::Ready; // Zero and saturation are meaningful raw measurements.
}
} }
