// TMC2208 register implementation. See the chip datasheet; no cross-chip bitfields.
#include "Tmc2208.h"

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
  REG_VACTUAL = 0x22,
  REG_CHOPCONF = 0x6C,
  REG_DRV_STATUS = 0x6F,
  REG_PWMCONF = 0x70
};
}


bool Tmc2208::begin(Transport &transport) {
  beginTransport(transport);
  enabled = false;
  gconf = 0x1C0UL; // UART register control and multistep filtering
  chop = 0x10008053UL; // TBL=01: retain the previous 24-clock blanking time.
  pwm = 0xC10D0024UL;
  current = 4UL << 16;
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
  return writeChop();
}

bool Tmc2208::writeChop() {
  return write(REG_CHOPCONF, enabled && runCurrent > 0 && !hasWriteError() ? chop : (chop & ~15UL));
}

void Tmc2208::setMicrosteps(uint16_t subdivisions) {
  chop = (chop & ~(15UL << 24)) | ((uint32_t)microstepCode(subdivisions) << 24);
  writeChop();
}

void Tmc2208::setInterpolation(bool state) {
  chop = (chop & ~(1UL << 28)) | (state ? 1UL << 28 : 0);
  writeChop();
}

void Tmc2208::setEnabled(bool state) {
  enabled = state;
  writeChop();
}

void Tmc2208::setStealthChop(bool state) {
  gconf = (gconf & ~(1UL << 2)) | (!state ? 1UL << 2 : 0);
  write(REG_GCONF, gconf);
}

void Tmc2208::setCurrent(float peak, float holdRatio, float rSense, bool byPot) {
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

bool Tmc2208::readStatus(Status &status) {
  uint32_t identity, value;
  if (!read(REG_IOIN, identity) || (identity >> 24) != 0x20 || !read(REG_DRV_STATUS, value)) return false;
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

void Tmc2208::setPwmAutoscale(bool state) {
  pwm = (pwm & ~(1UL << 18)) | (state ? 1UL << 18 : 0);
  write(REG_PWMCONF, pwm);
}

void Tmc2208::setPwmAutograd(bool state) {
  pwm = (pwm & ~(1UL << 19)) | (state ? 1UL << 19 : 0);
  write(REG_PWMCONF, pwm);
}

void Tmc2208::setPwmOffset(uint8_t offset) {
  pwm = (pwm & ~255UL) | offset;
  write(REG_PWMCONF, pwm);
}

void Tmc2208::setPwmGradient(uint8_t gradient) {
  pwm = (pwm & ~(255UL << 8)) | ((uint32_t)gradient << 8);
  write(REG_PWMCONF, pwm);
}

void Tmc2208::setPwmThreshold(uint32_t threshold) {
  write(REG_TPWMTHRS, threshold & 0xFFFFF);
}

} }

