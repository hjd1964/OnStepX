#include "TmcStepDirNative.h"

#ifdef STEP_DIR_MOTOR_PRESENT
StepDirTmcNativeSG::StepDirTmcNativeSG(uint8_t axisNumber, const StepDirDriverPins *Pins, const StepDirDriverSettings *Settings,
                                    int16_t currentHold, int16_t currentRun, int16_t currentSlewing, int8_t intpol)
  : TmcStepDirDriverSG(axisNumber, Pins, Settings, currentHold, currentRun, currentSlewing, intpol) {
}
StepDirTmcNativeNSG::StepDirTmcNativeNSG(uint8_t axisNumber, const StepDirDriverPins *Pins, const StepDirDriverSettings *Settings,
                                      int16_t currentHold, int16_t currentRun, int16_t currentSlewing, int8_t intpol)
  : TmcStepDirDriverNSG(axisNumber, Pins, Settings, currentHold, currentRun, currentSlewing, intpol) {
}
bool StepDirTmcNativeSG::init() {
  return (nativeInitialized && !nativeChip->hasWriteError()) || (TmcStepDirDriverSG::init() && initNative());
}
bool StepDirTmcNativeNSG::init() {
  return (nativeInitialized && !nativeChip->hasWriteError()) || (TmcStepDirDriver::init() && initNative());
}

void TmcStepDirDriver::setNativeDriver(onstep::tmc::Driver &chip, bool uart, bool addressable) {
  nativeChip = &chip;
  nativeUart = uart;
  nativeAddressable = addressable;
  sstrcpy(axisPrefix, " Axis_TmcStepDir, ");
  axisPrefix[5] = '0' + axisNumber;
}

bool TmcStepDirDriver::initNative() {
  nativeInitialized = false;
  if (!nativeChip) return false;
  onstep::tmc::Transport *transport = &nativeSpi;
  if (nativeUart) {
    #if defined(STEP_DIR_TMC_UART_PRESENT) || defined(SERVO_TMC2209_PRESENT)
      if (!nativeSerial.begin(axisNumber, Pins->m0, Pins->m1, Pins->m2, Pins->m3, nativeAddressable)) return false;
      transport = &nativeSerial.transport;
    #else
      return false;
    #endif
  } else {
    if (!onstep::tmc::beginSpi(nativeSpi, axisNumber, Pins->m0, Pins->m1, Pins->m2, Pins->m3,
                               driverModel == TMC2660)) return false;
  }
  #ifdef TMC2160_RSENSE_KRAKEN
    if (driverModel == TMC2160 && axisNumber <= 4) rSense = TMC2160_RSENSE_KRAKEN;
  #endif
  if (!nativeChip->begin(*transport)) return false;
  status.communicationError = false;
  nativeChip->setInterpolation(intpol.value == ON);
  modeMicrostepTracking();
  modeDecayTracking();
  if (nativeChip->hasWriteError()) {
    nativeChip->setEnabled(false);
    status.communicationError = true;
    return false;
  }
  if (!nativeChip->canRead() && statusMode == ON) {
    statusMode = OFF;
    status.active = false;
  }
  #ifdef MOTOR_DRIVER_DETECT
    if (nativeChip->canRead()) {
      readStatus();
      if (status.communicationError || status.overTemperature || status.outputA.shortToGround ||
          status.outputB.shortToGround || (driverModel == TMC2660 && !status.standstill)) {
        nativeChip->setEnabled(false);
        DF("ERR:"); D(axisPrefix); DLF("motor driver communication/status check failed");
        return false;
      }
    }
  #endif
  if (!enable(true)) return false;
  nativeInitialized = true;
  return true;
}

void TmcStepDirDriver::modeMicrostepTracking() { nativeChip->setMicrosteps(normalizedMicrosteps); }
int TmcStepDirDriver::modeMicrostepSlewing() {
  if (microstepRatio > 1) nativeChip->setMicrosteps(normalizedMicrostepsSlewing);
  return microstepRatio;
}
void TmcStepDirDriver::modeDecayTracking() {
  nativeChip->setCurrent(iRun, iHoldRatio, rSense, currentByPot && iRun == 2500.0F);
  nativeChip->setStealthChop(decay.value == STEALTHCHOP);
}
void TmcStepDirDriver::modeDecaySlewing() {
  nativeChip->setCurrent(iGoto, 1.0F, rSense, currentByPot && iGoto == 2500.0F);
  nativeChip->setStealthChop(decaySlewing.value == STEALTHCHOP);
}
bool TmcStepDirDriver::enable(bool state) {
  // Disabling only clears TOFF. Preserve the current/decay mode selected by
  // Axis, which can request a slew before waking a powered-down motor.
  nativeChip->setEnabled(state);
  if (nativeChip->hasWriteError()) {
    if (!status.communicationError) {
      DF("WRN:"); D(axisPrefix); DLF("driver write failed; reinitialization required");
    }
    nativeChip->setEnabled(false);
    status.communicationError = true;
    return false;
  }
  return true;
}
void TmcStepDirDriver::listenNative() {
  #if defined(STEP_DIR_TMC_UART_PRESENT) || defined(SERVO_TMC2209_PRESENT)
    if (nativeUart) nativeSerial.listen();
  #endif
}
// [改动 2026-12-17 14:05] 读取原生 TMC 芯片输入引脚状态（IOIN 原始值）。
// 未完成初始化或 UART 回读失败时返回 false，交由调用方判定 FAIL。
bool TmcStepDirDriver::readInputs(uint32_t &value) {
  if (!nativeInitialized || !nativeChip) return false;
  listenNative();
  return nativeChip->readInputs(value);
}
void TmcStepDirDriver::readStatus() {
  listenNative();
  onstep::tmc::Status next;
  const bool writeError = nativeChip->hasWriteError();
  const bool communicationError = writeError || !nativeChip->readStatus(next);
  if (communicationError && !status.communicationError) {
    DF("WRN:"); D(axisPrefix);
    if (writeError) { DLF("driver write failed; reinitialization required"); }
    else { DLF("driver status read failed"); }
    #if DEBUG != OFF && (defined(STEP_DIR_TMC_UART_PRESENT) || defined(SERVO_TMC2209_PRESENT))
      if (nativeUart && !writeError) {
        const auto &read = nativeSerial.transport.lastRead();
        char tail[17];
        for (uint8_t i = 0; i < read.tailSize; i++) {
          tail[2*i] = "0123456789ABCDEF"[read.tail[i] >> 4];
          tail[2*i + 1] = "0123456789ABCDEF"[read.tail[i] & 15];
        }
        tail[2*read.tailSize] = 0;
        char message[180];
        snprintf(message, sizeof(message), "UART node=%u reg=0x%02X %s tries=%u rx=%u stale=%u crc=%u us=%lu value=0x%08lX tail=%s",
          (unsigned)read.node, (unsigned)read.reg, nativeSerial.transport.lastReadResultName(),
          (unsigned)read.attempts, (unsigned)read.received, (unsigned)read.discarded,
          (unsigned)read.crcErrors, (unsigned long)read.elapsed, (unsigned long)read.value, tail);
        DF("WRN:"); D(axisPrefix); DL(message);
      }
    #endif
  }
  status.communicationError = communicationError;
  if (status.communicationError) return;
  status.outputA.shortToGround = next.shortA;
  status.outputA.openLoad = next.openA;
  status.outputB.shortToGround = next.shortB;
  status.outputB.openLoad = next.openB;
  status.overTemperatureWarning = next.temperatureWarning;
  status.overTemperature = next.temperatureShutdown;
  status.standstill = next.standstill;
}
uint32_t StepDirTmcNativeSG::readSgRegister() {
  if (!hasStallDetect()) return 0xFFFFFFFFUL;
  listenNative();
  uint32_t value;
  // Preserve the existing tested rejection of all-zero/all-one SG samples.
  return nativeChip->readStallResult(value) ? value : 0xFFFFFFFFUL;
}
bool StepDirTmcNativeSG::stallGuardModeActive() const {
  return hasStallDetect() && (decaySlewing.value ==
    (nativeChip->stallGuardUsesStealthChop() ? STEALTHCHOP : SPREADCYCLE));
}
void StepDirTmcNativeSG::applySgSensitivityPercent(uint8_t percent) {
  nativeChip->setStallThreshold(percent);
  sgAppliedReg = nativeChip->stallGuardUsesStealthChop() ? (percent * 255 + 50) / 100 : 63 - (percent * 127 + 50) / 100;
}
void TmcStepDirDriver::calibrateDriver() {
  if (decay.value != STEALTHCHOP && decaySlewing.value != STEALTHCHOP) return;
  nativeChip->setCurrent(iRun, 1.0F, rSense, currentByPot && iRun == 2500.0F);
  nativeChip->setPwmAutograd(DRIVER_TMC_STEPPER_AUTOGRAD);
  nativeChip->setPwmAutoscale(true);
  nativeChip->setStealthChop(true);
  delay(1000);
  modeDecayTracking();
}
#endif
