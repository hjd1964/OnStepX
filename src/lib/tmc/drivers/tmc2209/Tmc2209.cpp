// TMC2209 register implementation. See the chip datasheet; no cross-chip bitfields.
#include "Tmc2209.h"

namespace onstep { namespace tmc {
namespace {
enum Register : uint8_t {
  REG_GCONF = 0x00,
  REG_GSTAT = 0x01,
  REG_SLAVECONF = 0x03,
  REG_IOIN = 0x06,
  REG_IHOLD_IRUN = 0x10,
  REG_TPOWERDOWN = 0x11,
  REG_TPWMTHRS = 0x13,
  REG_TCOOLTHRS = 0x14,
  REG_VACTUAL = 0x22,
  REG_SGTHRS = 0x40,
  REG_SG_RESULT = 0x41,
  REG_COOLCONF = 0x42,
  REG_CHOPCONF = 0x6C,
  REG_DRV_STATUS = 0x6F,
  REG_PWMCONF = 0x70
};
}


bool Tmc2209::begin(Transport &transport) {
  beginTransport(transport);
  enabled = false;
  gconf = 0x1C0UL; // UART register control and multistep filtering
  chop = 0x10008053UL; // TBL=01: retain the previous 24-clock blanking time.
  pwm = 0xC10D0024UL;
  current = 4UL << 16;
  cool = 0;
  runCurrent = 1;
  // Keep the power stage off until current and microstep setup are complete.
  if (!write(REG_CHOPCONF, 0) || !write(REG_GSTAT, 7)) return false;
  // The chip can stay powered across a controller reset. Restore STEP input
  // before enabling outputs, even if its internal pulse generator was running.
  if (!write(REG_VACTUAL, 0)) return false;
  if (!write(REG_GCONF, gconf) || !write(REG_IHOLD_IRUN, current) || !write(REG_PWMCONF, pwm)) return false;
  if (!write(REG_TPOWERDOWN, 20) || !write(REG_TPWMTHRS, 0)) return false;
  // Minimum reply delay allows the master to turn the line around.
  if (!write(REG_SLAVECONF, 2UL << 8)) return false;
  if (!write(REG_TCOOLTHRS, 0xFFFFF) || !write(REG_COOLCONF, cool)) return false;
  return writeChop();
}

bool Tmc2209::writeChop() {
  return write(REG_CHOPCONF, enabled && runCurrent > 0 && !hasWriteError() ? chop : (chop & ~15UL));
}

void Tmc2209::setMicrosteps(uint16_t subdivisions) {
  chop = (chop & ~(15UL << 24)) | ((uint32_t)microstepCode(subdivisions) << 24);
  writeChop();
}

void Tmc2209::setInterpolation(bool state) {
  chop = (chop & ~(1UL << 28)) | (state ? 1UL << 28 : 0);
  writeChop();
}

void Tmc2209::setEnabled(bool state) {
  enabled = state;
  writeChop();
}

void Tmc2209::setStealthChop(bool state) {
  gconf = (gconf & ~(1UL << 2)) | (!state ? 1UL << 2 : 0);
  write(REG_GCONF, gconf);
}

void Tmc2209::setCurrent(float peak, float holdRatio, float rSense, bool byPot) {
  runCurrent = peak;
  const float resistance = rSense + 0.02F;
  bool lowSense = !byPot && (32.0F * peak * resistance / 325.0F - 1 < 16);
  const uint8_t run = byPot ? 31 : currentCode(32.0F * peak * resistance / (lowSense ? 180.0F : 325.0F) - 1);
  const uint8_t hold = currentCode((run + 1) * ratio(holdRatio) - 1);
  chop = (chop & ~(1UL << 17)) | (lowSense ? 1UL << 17 : 0);
  // VREF potentiometer control is explicit; use external sense resistors.
  gconf = (gconf & ~3UL) | (byPot ? 1UL : 0);
  write(REG_GCONF, gconf);
  current = (4UL << 16) | ((uint32_t)run << 8) | hold;
  write(REG_IHOLD_IRUN, current);
  writeChop();
}

bool Tmc2209::readStatus(Status &status) {
  uint32_t identity, value;
  if (!read(REG_IOIN, identity) || (identity >> 24) != 0x21 || !read(REG_DRV_STATUS, value)) return false;
  Status next;
  next.shortA = (value & ((1UL << 2) | (1UL << 4))) != 0;
  next.shortB = (value & ((1UL << 3) | (1UL << 5))) != 0;
  next.openA = (value & (1UL << 6)) != 0;
  next.openB = (value & (1UL << 7)) != 0;
  next.temperatureWarning = (value & (1UL << 0)) != 0;
  next.temperatureShutdown = (value & (1UL << 1)) != 0;
  next.standstill = (value & (1UL << 31)) != 0;
  status = next;
  return true;
}

// [改动 2026-12-17 14:05] 回读 IOIN 寄存器：先校验版本号 0x21，再返回原始位值。
// 数据手册 Rev1.08：bit7=STEP 输入、bit9=DIR 输入电平。
bool Tmc2209::readInputs(uint32_t &value) {
  if (!read(REG_IOIN, value) || (value >> 24) != 0x21) return false;
  return true;
}

void Tmc2209::setPwmAutoscale(bool state) {
  pwm = (pwm & ~(1UL << 18)) | (state ? 1UL << 18 : 0);
  write(REG_PWMCONF, pwm);
}

void Tmc2209::setPwmAutograd(bool state) {
  pwm = (pwm & ~(1UL << 19)) | (state ? 1UL << 19 : 0);
  write(REG_PWMCONF, pwm);
}

void Tmc2209::setPwmOffset(uint8_t offset) {
  pwm = (pwm & ~255UL) | offset;
  write(REG_PWMCONF, pwm);
}

void Tmc2209::setPwmGradient(uint8_t gradient) {
  pwm = (pwm & ~(255UL << 8)) | ((uint32_t)gradient << 8);
  write(REG_PWMCONF, pwm);
}

void Tmc2209::setPwmThreshold(uint32_t threshold) {
  write(REG_TPWMTHRS, threshold & 0xFFFFF);
}

void Tmc2209::setStallThreshold(uint8_t percent) {
  if (percent > 100) percent = 100;
  write(REG_SGTHRS, (uint32_t)(percent * 255U + 50U) / 100U);
}
bool Tmc2209::readStallResult(uint32_t &result) {
  uint32_t identity;
  if (!read(REG_IOIN, identity) || (identity >> 24) != 0x21) return false;
  return read(REG_SG_RESULT, result);
}
bool Tmc2209::setVelocityMode() { return write(REG_VACTUAL, 0); }
void Tmc2209::setVelocity(int32_t velocity) {
  if (velocity > 0x7FFFFF) velocity = 0x7FFFFF;
  if (velocity < -0x7FFFFF) velocity = -0x7FFFFF;
  write(REG_VACTUAL, (uint32_t)velocity & 0xFFFFFF);
}
} }
