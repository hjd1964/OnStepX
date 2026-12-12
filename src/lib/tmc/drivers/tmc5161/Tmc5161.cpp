// TMC5161 register implementation. See the chip datasheet; no cross-chip bitfields.
#include "Tmc5161.h"

namespace onstep { namespace tmc {
namespace {
enum Register : uint8_t {
  REG_GCONF = 0x00,
  REG_GSTAT = 0x01,
  REG_IOIN = 0x04,
  REG_GLOBAL_SCALER = 0x0B,
  REG_IHOLD_IRUN = 0x10,
  REG_TPOWERDOWN = 0x11,
  REG_TPWMTHRS = 0x13,
  REG_TCOOLTHRS = 0x14,
  REG_RAMPMODE = 0x20,
  REG_AMAX = 0x26,
  REG_VMAX = 0x27,
  REG_XTARGET = 0x2D,
  REG_CHOPCONF = 0x6C,
  REG_COOLCONF = 0x6D,
  REG_DRV_STATUS = 0x6F,
  REG_PWMCONF = 0x70
};
}


bool Tmc5161::begin(Transport &transport) {
  beginTransport(transport);
  enabled = false;
  gconf = 0;
  chop = 0x10410153UL;
  pwm = 0xC40C001EUL;
  current = 4UL << 16;
  cool = 0;
  runCurrent = 1;
  // Keep the power stage off until current and microstep setup are complete.
  if (!write(REG_CHOPCONF, 0) || !write(REG_GSTAT, 7)) return false;
  if (!write(REG_GCONF, gconf) || !write(REG_IHOLD_IRUN, current) || !write(REG_PWMCONF, pwm)) return false;
  if (!write(REG_TPOWERDOWN, 20) || !write(REG_TPWMTHRS, 0)) return false;
  if (!write(REG_TCOOLTHRS, 0xFFFFF)) return false;
  if (!write(REG_COOLCONF, cool)) return false;
  return writeChop();
}

bool Tmc5161::writeChop() {
  return write(REG_CHOPCONF, enabled && runCurrent > 0 && !hasWriteError() ? chop : (chop & ~15UL));
}

void Tmc5161::setMicrosteps(uint16_t subdivisions) {
  chop = (chop & ~(15UL << 24)) | ((uint32_t)microstepCode(subdivisions) << 24);
  writeChop();
}

void Tmc5161::setInterpolation(bool state) {
  chop = (chop & ~(1UL << 28)) | (state ? 1UL << 28 : 0);
  writeChop();
}

void Tmc5161::setEnabled(bool state) {
  enabled = state;
  writeChop();
}

void Tmc5161::setStealthChop(bool state) {
  gconf = (gconf & ~(1UL << 2)) | (state ? 1UL << 2 : 0);
  write(REG_GCONF, gconf);
}

void Tmc5161::setCurrent(float peak, float holdRatio, float rSense, bool byPot) {
  runCurrent = peak;
  (void)byPot;
  // External MOSFET parts use GLOBAL_SCALER, not the internal-FET VSENSE bit.
  long scaler = lroundf(peak * rSense * 256.0F / 325.0F);
  if (scaler < 32) scaler = 32;
  if (scaler > 256) scaler = 256;
  const uint8_t run = currentCode(peak * rSense * 8192.0F / (325.0F * scaler) - 1);
  const uint8_t hold = currentCode((run + 1) * ratio(holdRatio) - 1);
  write(REG_GLOBAL_SCALER, scaler == 256 ? 0 : (uint32_t)scaler);
  current = (4UL << 16) | ((uint32_t)run << 8) | hold;
  write(REG_IHOLD_IRUN, current);
  writeChop();
}

bool Tmc5161::readStatus(Status &status) {
  uint32_t identity, value;
  if (!read(REG_IOIN, identity) || (identity >> 24) != 0x30 || !read(REG_DRV_STATUS, value)) return false;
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

void Tmc5161::setPwmAutoscale(bool state) {
  pwm = (pwm & ~(1UL << 18)) | (state ? 1UL << 18 : 0);
  write(REG_PWMCONF, pwm);
}

void Tmc5161::setPwmAutograd(bool state) {
  pwm = (pwm & ~(1UL << 19)) | (state ? 1UL << 19 : 0);
  write(REG_PWMCONF, pwm);
}

void Tmc5161::setPwmOffset(uint8_t offset) {
  pwm = (pwm & ~255UL) | offset;
  write(REG_PWMCONF, pwm);
}

void Tmc5161::setPwmGradient(uint8_t gradient) {
  pwm = (pwm & ~(255UL << 8)) | ((uint32_t)gradient << 8);
  write(REG_PWMCONF, pwm);
}

void Tmc5161::setPwmThreshold(uint32_t threshold) {
  write(REG_TPWMTHRS, threshold & 0xFFFFF);
}

void Tmc5161::setStallThreshold(uint8_t percent) {
  if (percent > 100) percent = 100;
  const int8_t sensitivity = 63 - ((percent * 127 + 50) / 100);
  cool = (cool & ~(127UL << 16)) | ((uint32_t)(sensitivity & 127) << 16);
  write(REG_COOLCONF, cool);
}

bool Tmc5161::readStallResult(uint32_t &result) {
  uint32_t identity;
  if (!read(REG_IOIN, identity) || (identity >> 24) != 0x30) return false;
  return read(REG_DRV_STATUS, result);
}

bool Tmc5161::setDirectMode(bool state) {
  // Clear the retained coil command before entering direct-current mode.
  if (!write(REG_XTARGET, 0)) return false;
  const uint32_t next = (gconf & ~(1UL << 16)) | (state ? 1UL << 16 : 0);
  if (!write(REG_GCONF, next)) return false;
  gconf = next;
  return true;
}

void Tmc5161::setDirectCurrent(int16_t current) {
  if (current > 255) current = 255;
  if (current < -255) current = -255;
  write(REG_XTARGET, (uint32_t)current & 0x1FF);
}

bool Tmc5161::setVelocityMode() {
  uint32_t mode;
  if (!read(REG_IOIN, mode) || (mode >> 24) != 0x30 || (mode & (1UL << 6))) return false;
  return write(REG_VMAX, 0) && write(REG_AMAX, 65535) && write(REG_RAMPMODE, 1);
}

void Tmc5161::setVelocity(int32_t velocity) {
  const uint32_t next = (gconf & ~(1UL << 4)) | (velocity < 0 ? 1UL << 4 : 0);
  // Do not apply a new speed if the direction command was not sent.
  if (!write(REG_GCONF, next)) return;
  gconf = next;
  const uint32_t speed = velocity < 0 ? (uint32_t)(-(int64_t)velocity) : (uint32_t)velocity;
  write(REG_VMAX, speed > 0x7FFFFF ? 0x7FFFFF : speed);
}

} }

