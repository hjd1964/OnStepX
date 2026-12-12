#include "Tmc2660.h"
namespace onstep { namespace tmc {
namespace {
enum Register : uint8_t {
  REG_DRVCTRL = 0, REG_CHOPCONF = 4, REG_SMARTEN = 5,
  REG_SGCSCONF = 6, REG_DRVCONF = 7
};
}

bool Tmc2660::begin(Transport &transport) {
  beginTransport(transport);
  enabled = false;
  control = smart = current = configuration = 0;
  chop = 0x10155;
  runCurrent = 1;
  return write(REG_CHOPCONF, chop & ~15UL) && write(REG_DRVCTRL, control) && write(REG_SMARTEN, smart) &&
         write(REG_SGCSCONF, current) && write(REG_DRVCONF, configuration);
}
void Tmc2660::writeChop() { write(REG_CHOPCONF, enabled && runCurrent > 0 && !hasWriteError() ? chop : (chop & ~15UL)); }
void Tmc2660::setEnabled(bool state) { enabled = state; writeChop(); }
void Tmc2660::setMicrosteps(uint16_t subdivisions) {
  control = (control & ~15UL) | microstepCode(subdivisions);
  write(REG_DRVCTRL, control);
}
void Tmc2660::setInterpolation(bool state) {
  control = (control & ~(1UL << 9)) | (state ? 1UL << 9 : 0);
  write(REG_DRVCTRL, control);
}
void Tmc2660::setCurrent(float peak, float holdRatio, float rSense, bool byPot) {
  (void)holdRatio; // TMC2660 has no separate automatic hold-current register.
  (void)byPot;
  runCurrent = peak;
  const bool lowSense = 32.0F * peak * rSense / 310.0F - 1 < 16;
  const uint8_t scale = currentCode(32.0F * peak * rSense / (lowSense ? 165.0F : 310.0F) - 1);
  configuration = (configuration & ~(1UL << 6)) | (lowSense ? 1UL << 6 : 0);
  current = (current & ~31UL) | scale;
  write(REG_DRVCONF, configuration);
  write(REG_SGCSCONF, current);
  writeChop();
}
bool Tmc2660::readStatus(Status &status) {
  uint32_t value;
  // Re-send DRVCONF with RDSEL=0 twice so the pipelined response has the
  // requested interpretation. An all-high response indicates a disconnected SDO.
  if (!transport || !transport->exchange(REG_DRVCONF, configuration & ~(3UL << 4), value) ||
      value == 0xFFFFF) return false;
  Status next;
  next.shortA = (value & (1UL << 3)) != 0;
  next.shortB = (value & (1UL << 4)) != 0;
  next.openA = (value & (1UL << 5)) != 0;
  next.openB = (value & (1UL << 6)) != 0;
  next.temperatureWarning = (value & (1UL << 2)) != 0;
  next.temperatureShutdown = (value & (1UL << 1)) != 0;
  next.standstill = (value & (1UL << 7)) != 0;
  status = next;
  return true;
}
} }
