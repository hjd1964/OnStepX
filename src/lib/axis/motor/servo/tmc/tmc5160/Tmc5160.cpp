// Native TMC5160 stepper servo.
#include "Tmc5160.h"
#ifdef SERVO_TMC5160_PRESENT
#include "../../../../../gpioEx/GpioEx.h"

ServoTmc5160::ServoTmc5160(uint8_t axisNumber, const ServoPins *Pins, const ServoSettings *Settings,
                              float countsToStepsRatio, int16_t microsteps, int16_t current, int8_t decay, int8_t decaySlewing)
  : TmcServoDriver(axisNumber, Pins, Settings, microsteps, current, decay, decaySlewing) {
  sstrcpy(axisPrefix, " Axis_ServoTmc5160, ");
  axisPrefix[5] = '0' + axisNumber;
  this->countsToStepsRatio.valueDefault = countsToStepsRatio;
}

bool ServoTmc5160::init(bool reverse) {
  if (initSucceeded && !driver.hasWriteError()) return true;
  initSucceeded = false;
  if (Pins->m3 == OFF || DRIVER_TMC_SPI_WRITE_ONLY == ON) return false;
  if (!TmcServoDriver::init(reverse)) return false;
  pinModeEx2(Pins->ph1, OUTPUT, LOW);
  pinModeEx2(Pins->ph2, OUTPUT, LOW);
  if (!onstep::tmc::beginSpi(spi, axisNumber, Pins->m0, Pins->m1, Pins->m2, Pins->m3) || !driver.begin(spi)) return false;
  status.communicationError = false;
  driver.setInterpolation(true);
  driver.setMicrosteps(256);
  driver.setCurrent(iRun, iHoldRatio, rSense);
  driver.setStealthChop(false);
  if (decay.value == STEALTHCHOP && decaySlewing.value == SPREADCYCLE && velocityThrs > 0)
    driver.setPwmThreshold(velocityThrs / 0.715F);
  if (!driver.setVelocityMode()) return false;
  #ifdef MOTOR_DRIVER_DETECT
    readStatus();
    if (status.communicationError || status.overTemperature ||
        status.outputA.shortToGround || status.outputB.shortToGround) return false;
  #endif
  if (!nativeTmcEnable(status, driver, true)) return false;
  initSucceeded = true;
  return true;
}

void ServoTmc5160::enable(bool state) {
  // Clear retained velocity before changing power.
  driver.setVelocity(0);
  ServoDriver::enable(state);
  if (state) {
    driver.setStealthChop(stealthChop());
    driver.setCurrent(iRun, iHoldRatio, rSense);
  }
  if (!nativeTmcEnable(status, driver, state)) ServoDriver::enable(false);
  velocityRamp = 0;
  ServoDriver::updateStatus();
}

float ServoTmc5160::setMotorVelocity(float velocity) {
  velocity = ServoDriver::setMotorVelocity(velocity);
  float command = velocity / 0.715F * countsToStepsRatio.value;
  if (reversed) command = -command;
  if (command > 8388607.0F) command = 8388607.0F;
  if (command < -8388607.0F) command = -8388607.0F;
  driver.setVelocity((int32_t)lroundf(command));
  return velocity;
}

void ServoTmc5160::readStatus() {
  nativeTmcReadStatus(status, driver);
}

void ServoTmc5160::calibrateDriver() {
  if (!stealthChop()) return;
  driver.setCurrent(iRun, 1.0F, rSense);
  driver.setPwmAutograd(DRIVER_TMC_STEPPER_AUTOGRAD);
  driver.setPwmAutoscale(true);
  driver.setStealthChop(true);
  delay(1000);
  driver.setCurrent(iRun, iHoldRatio, rSense);
}
#endif
