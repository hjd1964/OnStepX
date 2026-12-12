#include "TmcPio.h"
#if defined(SERVO_TMC_PIO_PRESENT) && !defined(__MBED__) && (defined(ARDUINO_ARCH_RP2040) || defined(ARDUINO_ARCH_RP2350))
#include "../../../../../gpioEx/GpioEx.h"

ServoTmcPio::ServoTmcPio(uint8_t axisNumber, const ServoPins *pins, const ServoSettings *settings,
                        float countsToStepsRatio, int16_t microsteps, int16_t current, int8_t decay, int8_t decaySlewing)
  : TmcServoDriver(axisNumber, pins, settings, microsteps, current, decay, decaySlewing) {
  sstrcpy(axisPrefix, " Axis_ServoTmcPio, ");
  axisPrefix[5] = '0' + axisNumber;
  this->countsToStepsRatio.valueDefault = countsToStepsRatio;
}

bool ServoTmcPio::init(bool reverse) {
  if (initialized && !chip().hasWriteError() && !status.communicationError) return true;
  initialized = false;
  pulse.stop();
  if (!TmcServoDriver::init(reverse)) return false;
  if (Pins->ph2 == OFF || Pins->ph1 == Pins->ph2 || Pins->ph1State != LOW ||
      !isfinite(countsToStepsRatio.value) || countsToStepsRatio.value <= 0) return false;
  // LOW is inactive for STEP. Direction polarity is independent of pulse timing.
  pinModeEx2(Pins->ph2, OUTPUT, Pins->ph2State);
  outputReverse = false;
  if (!pulse.begin(Pins->ph1)) return false;
  if (!onstep::tmc::beginSpi(spi, axisNumber, Pins->m0, Pins->m1, Pins->m2, Pins->m3)) { pulse.end(); return false; }
  if (statusMode == ON && !spi.canRead()) { pulse.end(); return false; }
  if (!checkInterface(spi)) { pulse.end(); return false; }
  configureChip();
  if (!chip().begin(spi)) { pulse.end(); return false; }
  status.communicationError = false;
  chip().setInterpolation(true);
  chip().setMicrosteps(256);
  chip().setCurrent(iRun, iHoldRatio, rSense);
  chip().setStealthChop(decay.value == STEALTHCHOP);
  #ifdef MOTOR_DRIVER_DETECT
    if (spi.canRead()) {
      readStatus();
      if (status.communicationError || status.overTemperature ||
          status.outputA.shortToGround || status.outputB.shortToGround) { pulse.end(); return false; }
    }
  #endif
  // ServoMotor controls the enable pin after all initialization has completed.
  if (!nativeTmcEnable(status, chip(), true)) { pulse.end(); return false; }
  velocityRamp = 0;
  initialized = true;
  return true;
}

void ServoTmcPio::stopOutput() {
  pulse.stop();
  velocityRamp = 0;
}

void ServoTmcPio::enable(bool state) {
  stopOutput();
  if (!initialized) { ServoDriver::enable(false); return; }
  if (state) {
    chip().setStealthChop(decay.value == STEALTHCHOP);
    chip().setCurrent(iRun, iHoldRatio, rSense);
  }
  if (!nativeTmcEnable(status, chip(), state)) state = false;
  ServoDriver::enable(state);
  ServoDriver::updateStatus();
}

float ServoTmcPio::setMotorVelocity(float velocity) {
  if (!initialized || chip().hasWriteError() || status.communicationError || status.fault ||
      !isfinite(velocity) || !isfinite(countsToStepsRatio.value) || countsToStepsRatio.value <= 0) {
    stopOutput();
    return 0;
  }
  velocity = ServoDriver::setMotorVelocity(velocity);
  if (!enabled || velocity == 0) { stopOutput(); return 0; }
  const bool reverseOutput = (velocity < 0) != reversed;
  if (reverseOutput != outputReverse) {
    pulse.stop(); // Complete any HIGH pulse before touching DIR.
    digitalWriteEx(Pins->ph2, reverseOutput ? !Pins->ph2State : Pins->ph2State);
    delayMicroseconds(1); // DIR hold/setup margin for either supported chip.
    outputReverse = reverseOutput;
  }
  const float frequency = pulse.setFrequency(fabsf(velocity)*countsToStepsRatio.value);
  return (velocity < 0 ? -frequency : frequency)/countsToStepsRatio.value;
}

void ServoTmcPio::readStatus() {
  if (!nativeTmcReadStatus(status, chip())) stopOutput();
}

void ServoTmcPio::calibrateDriver() {
  if (!initialized || decay.value != STEALTHCHOP) return;
  stopOutput();
  chip().setCurrent(iRun, 1.0F, rSense);
  chip().setPwmAutograd(DRIVER_TMC_STEPPER_AUTOGRAD);
  chip().setPwmAutoscale(true);
  chip().setStealthChop(true);
  delay(1000);
  chip().setCurrent(iRun, iHoldRatio, rSense);
}
#endif
