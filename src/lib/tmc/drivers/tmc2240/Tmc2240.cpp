// TMC2240 register implementation; current uses IREF rather than RSENSE.
#include "Tmc2240.h"
namespace onstep { namespace tmc {
namespace {
enum Register : uint8_t {
  REG_GCONF = 0x00,
  REG_GSTAT = 0x01,
  REG_IOIN = 0x04,
  REG_DRV_CONF = 0x0A,
  REG_GLOBAL_SCALER = 0x0B,
  REG_IHOLD_IRUN = 0x10,
  REG_TPOWERDOWN = 0x11,
  REG_TPWMTHRS = 0x13,
  REG_TCOOLTHRS = 0x14,
  REG_CHOPCONF = 0x6C,
  REG_COOLCONF = 0x6D,
  REG_DRV_STATUS = 0x6F,
  REG_PWMCONF = 0x70
};
}

bool Tmc2240::begin(Transport &transport) {
  beginTransport(transport);
  enabled = false;
  runCurrent = 1;
  gconf = 8; // multistep filter
  chop = 0x00010153UL;
  pwm = 0xC40C001EUL;
  cool = 0;
  if (!write(REG_CHOPCONF, 0) || !write(REG_GSTAT, 0x1F)) return false;
  if (!write(REG_GCONF, gconf) || !write(REG_IHOLD_IRUN, (4UL << 24) | (4UL << 16)) ||
      !write(REG_PWMCONF, pwm) || !write(REG_TPOWERDOWN, 20) || !write(REG_TPWMTHRS, 0) ||
      !write(REG_TCOOLTHRS, 0xFFFFF) || !write(REG_COOLCONF, cool)) return false;
  return writeChop();
}
bool Tmc2240::writeChop() { return write(REG_CHOPCONF, enabled && runCurrent > 0 && !hasWriteError() ? chop : (chop & ~15UL)); }
void Tmc2240::setEnabled(bool state) { enabled = state; writeChop(); }
void Tmc2240::setMicrosteps(uint16_t subdivisions) {
  chop = (chop & ~(15UL << 24)) | ((uint32_t)microstepCode(subdivisions) << 24);
  writeChop();
}
void Tmc2240::setInterpolation(bool state) {
  chop = (chop & ~(1UL << 28)) | (state ? 1UL << 28 : 0);
  writeChop();
}
void Tmc2240::setStealthChop(bool state) {
  gconf = (gconf & ~(1UL << 2)) | (state ? 1UL << 2 : 0);
  write(REG_GCONF, gconf);
}
void Tmc2240::setCurrent(float peak, float holdRatio, float rSense, bool byPot) {
  (void)rSense;
  (void)byPot;
  runCurrent = peak;
  const float fullScale[3] = {11750000.0F / referenceResistance,
                             24000000.0F / referenceResistance,
                             36000000.0F / referenceResistance};
  uint8_t range = 0;
  while (range < 2 && peak > fullScale[range]) range++;
  long scaler = lroundf(peak * 256.0F / fullScale[range]);
  if (scaler < 32) scaler = 32;
  if (scaler > 256) scaler = 256;
  const uint8_t run = currentCode(peak * 8192.0F / (scaler * fullScale[range]) - 1);
  const uint8_t hold = currentCode((run + 1) * ratio(holdRatio) - 1);
  write(REG_DRV_CONF, range);
  write(REG_GLOBAL_SCALER, scaler == 256 ? 0 : (uint32_t)scaler);
  write(REG_IHOLD_IRUN, (4UL << 24) | (4UL << 16) | ((uint32_t)run << 8) | hold);
  writeChop();
}
bool Tmc2240::readStatus(Status &status) {
  uint32_t identity, value;
  if (!read(REG_IOIN, identity) || (identity >> 24) != 0x40 || !read(REG_DRV_STATUS, value)) return false;
  Status next;
  next.shortA = (value & ((1UL << 27) | (1UL << 12))) != 0;
  next.shortB = (value & ((1UL << 28) | (1UL << 13))) != 0;
  next.openA = (value & (1UL << 29)) != 0;
  next.openB = (value & (1UL << 30)) != 0;
  next.temperatureWarning = (value & (1UL << 26)) != 0;
  next.temperatureShutdown = (value & (1UL << 25)) != 0;
  next.standstill = (value & (1UL << 31)) != 0;
  status = next;
  return true;
}
void Tmc2240::setPwmAutoscale(bool state) {
  pwm = (pwm & ~(1UL << 18)) | (state ? 1UL << 18 : 0);
  write(REG_PWMCONF, pwm);
}
void Tmc2240::setPwmAutograd(bool state) {
  pwm = (pwm & ~(1UL << 19)) | (state ? 1UL << 19 : 0);
  write(REG_PWMCONF, pwm);
}
void Tmc2240::setPwmOffset(uint8_t offset) {
  pwm = (pwm & ~255UL) | offset;
  write(REG_PWMCONF, pwm);
}
void Tmc2240::setPwmGradient(uint8_t gradient) {
  pwm = (pwm & ~(255UL << 8)) | ((uint32_t)gradient << 8);
  write(REG_PWMCONF, pwm);
}
void Tmc2240::setPwmThreshold(uint32_t threshold) { write(REG_TPWMTHRS, threshold & 0xFFFFF); }

void Tmc2240::setStallThreshold(uint8_t percent) {
  if (percent > 100) percent = 100;
  // SGT is signed: +63 is least sensitive, -64 is most sensitive.
  const int8_t sensitivity = 63 - ((percent * 127 + 50) / 100);
  cool = (cool & ~(127UL << 16)) | ((uint32_t)(sensitivity & 127) << 16);
  write(REG_COOLCONF, cool);
}

bool Tmc2240::readStallResult(uint32_t &result) {
  uint32_t identity;
  if (!read(REG_IOIN, identity) || (identity >> 24) != 0x40) return false;
  // Return the whole word so the existing helper retains its intentional
  // all-zero/all-one rejection before extracting the ten-bit SG_RESULT.
  return read(REG_DRV_STATUS, result);
}
} }
