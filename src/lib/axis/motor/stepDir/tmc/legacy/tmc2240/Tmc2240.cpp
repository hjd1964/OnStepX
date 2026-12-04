// -----------------------------------------------------------------------------------
// TMC2240 step/dir driver with software SPI configuration

#include "Tmc2240.h"

#ifdef TMC2240_PRESENT

StepDirTmc2240::StepDirTmc2240(uint8_t axisNumber, const StepDirDriverPins *Pins, const StepDirDriverSettings *Settings,
                             int16_t currentHold, int16_t currentRun, int16_t currentSlewing, int8_t intpol)
  : TmcStepDirDriverNSG(axisNumber, Pins, Settings, currentHold, currentRun, currentSlewing, intpol) {
  sstrcpy(axisPrefix, " Axis_Tmc2240StepDir, ");
  axisPrefix[5] = '0' + axisNumber;

  // A larger IREF resistor lowers the chip's maximum full-scale peak current.
  const int16_t limit = (int16_t)(36000000UL / TMC2240_RREF);
  if (currentMax > limit) currentMax = limit;
  this->currentHold.max = currentMax;
  this->currentRun.max = currentMax;
  this->currentSlewing.max = currentMax;
  this->currentRun.min = 1;
  this->currentSlewing.min = 1;
}

bool StepDirTmc2240::init() {
  if (!TmcStepDirDriver::init()) return false;
  if (Pins->m3 == OFF || !spi.init(Pins->m0, Pins->m1, Pins->m2, Pins->m3)) {
    DF("ERR:"); D(axisPrefix); DLF("SPI requires MOSI, SCK, CS and MISO pins");
    return false;
  }
  if ((readReg(0x04) >> 24) != 0x40) {
    DF("ERR:"); D(axisPrefix); DLF("no TMC2240 detected; check SPI wiring and module mode");
    return false;
  }

  writeReg(0x6C, 0);          // keep the chopper off during setup
  writeReg(0x01, 0x1F);       // clear startup GSTAT flags
  writeReg(0x11, 20);         // standstill current-reduction delay
  writeReg(0x13, 0);          // decay mode is selected explicitly
  writeReg(0x70, 0xC40C001E); // StealthChop2 automatic scaling and gradient tuning

  // TOFF=3, HSTRT=5, HEND=2, TBL=2; protections stay enabled.
  chop = 3UL | (5UL << 4) | (2UL << 7) | (2UL << 15);
  if (intpol.value == ON) chop |= 1UL << 28;
  chop |= (uint32_t)microstepCode << 24;
  modeDecayTracking();
  return true;
}

void StepDirTmc2240::modeMicrostepTracking() {
  chop = (chop & ~(15UL << 24)) | ((uint32_t)microstepCode << 24);
  writeChop();
}

int StepDirTmc2240::modeMicrostepSlewing() {
  if (microstepRatio > 1) {
    chop = (chop & ~(15UL << 24)) | ((uint32_t)microstepCodeSlewing << 24);
    writeChop();
  }
  return microstepRatio;
}

void StepDirTmc2240::modeDecayTracking() {
  setCurrent(iRun, iHold);
  setDecayMode(decay.value);
  writeChop();
}

void StepDirTmc2240::modeDecaySlewing() {
  setCurrent(iGoto, iHold);
  setDecayMode(decaySlewing.value);
  writeChop();
}

bool StepDirTmc2240::enable(bool state) {
  powered = state;
  writeChop();
  return true;
}

void StepDirTmc2240::writeChop() {
  writeReg(0x6C, powered ? chop : (chop & ~15UL));
}

void StepDirTmc2240::setDecayMode(int mode) {
  // Enable the multistep filter; bit 2 selects StealthChop2.
  writeReg(0x00, 8UL | (mode == STEALTHCHOP ? 4UL : 0UL));
}

void StepDirTmc2240::setCurrent(float run, float hold) {
  // Currents use peak mA, like the other OCS TMC drivers.
  const float fullScale[3] = {11750000.0F / TMC2240_RREF,
                             24000000.0F / TMC2240_RREF,
                             36000000.0F / TMC2240_RREF};
  uint8_t range = 0;
  while (range < 2 && run > fullScale[range]) range++;

  // Keep IRUN near full scale for microstep accuracy. GLOBALSCALER=0 means 256.
  long scaler = lroundf(run * 256.0F / fullScale[range]);
  if (scaler < 32) scaler = 32;
  if (scaler > 256) scaler = 256;
  const float scale = 8192.0F / (scaler * fullScale[range]);
  long irun = lroundf(run * scale) - 1;
  long ihold = lroundf(hold * scale) - 1;
  if (irun < 0) irun = 0;
  if (irun > 31) irun = 31;
  if (ihold < 0) ihold = 0;
  if (ihold > irun) ihold = irun;

  writeReg(0x0A, range);
  writeReg(0x0B, scaler == 256 ? 0 : (uint32_t)scaler);
  writeReg(0x10, (4UL << 24) | (4UL << 16) | ((uint32_t)irun << 8) | (uint32_t)ihold);
}

void StepDirTmc2240::readStatus() {
  const bool lost = (readReg(0x04) >> 24) != 0x40;
  const uint32_t value = readReg(0x6F);
  // Report short-to-supply as well as short-to-ground through the fault fields.
  status.outputA.shortToGround = lost || (value & ((1UL << 27) | (1UL << 12)));
  status.outputB.shortToGround = lost || (value & ((1UL << 28) | (1UL << 13)));
  status.outputA.openLoad = value & (1UL << 29);
  status.outputB.openLoad = value & (1UL << 30);
  status.overTemperatureWarning = value & (1UL << 26);
  status.overTemperature = value & (1UL << 25);
  status.standstill = value & (1UL << 31);
}

void StepDirTmc2240::calibrateDriver() {
  if (decay.value == STEALTHCHOP || decaySlewing.value == STEALTHCHOP) {
    setCurrent(iRun, iRun);
    setDecayMode(STEALTHCHOP);
    delay(1000);
    modeDecayTracking();
  }
}

void StepDirTmc2240::writeReg(uint8_t address, uint32_t value) {
  spi.begin();
  spi.transfer(address | 0x80);
  spi.transfer32(value);
  spi.end();
}

uint32_t StepDirTmc2240::readReg(uint8_t address) {
  spi.begin();
  spi.transfer(address);
  spi.transfer32(0);
  spi.pause();
  spi.transfer(address);
  const uint32_t value = spi.transfer32(0);
  spi.end();
  return value;
}

#endif
