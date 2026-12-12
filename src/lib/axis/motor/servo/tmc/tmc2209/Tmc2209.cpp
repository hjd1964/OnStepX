// Native TMC2209 stepper servo.
#include "Tmc2209.h"
#ifdef SERVO_TMC2209_PRESENT
#include "../../../../../gpioEx/GpioEx.h"

ServoTmc2209::ServoTmc2209(uint8_t axisNumber, const ServoPins *Pins, const ServoSettings *Settings,
                              float countsToStepsRatio, int16_t microsteps, int16_t current, int8_t decay, int8_t decaySlewing)
  : TmcServoDriver(axisNumber, Pins, Settings, microsteps, current, decay, decaySlewing) {
  sstrcpy(axisPrefix, " Axis_ServoTmc2209, ");
  axisPrefix[5] = '0' + axisNumber;
  this->countsToStepsRatio.valueDefault = countsToStepsRatio;
}

bool ServoTmc2209::init(bool reverse) {
  if (initSucceeded && !driver.hasWriteError()) return true;
  initSucceeded = false;
  if (!serial.begin(axisNumber, Pins->m0, Pins->m1, Pins->m2, Pins->m3, true, onstep::tmc::UartConnection::Readback::Required) ||
      !serial.transport.canRead()) return false;
  if (!TmcServoDriver::init(reverse)) return false;
  pinModeEx2(Pins->ph1, OUTPUT, LOW);
  pinModeEx2(Pins->ph2, OUTPUT, LOW);
  if (!driver.begin(serial.transport)) return false;
  status.communicationError = false;
  serial.listen();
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

void ServoTmc2209::enable(bool state) {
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

float ServoTmc2209::setMotorVelocity(float velocity) {
  velocity = ServoDriver::setMotorVelocity(velocity);
  float command = velocity / 0.715F * countsToStepsRatio.value;
  if (reversed) command = -command;
  if (command > 8388607.0F) command = 8388607.0F;
  if (command < -8388607.0F) command = -8388607.0F;
  driver.setVelocity((int32_t)lroundf(command));
  return velocity;
}

void ServoTmc2209::readStatus() {
  serial.listen();
  nativeTmcReadStatus(status, driver);
}

void ServoTmc2209::calibrateDriver() {
  if (!stealthChop()) return;
  driver.setCurrent(iRun, 1.0F, rSense);
  driver.setPwmAutograd(DRIVER_TMC_STEPPER_AUTOGRAD);
  driver.setPwmAutoscale(true);
  driver.setStealthChop(true);
  delay(1000);
  driver.setCurrent(iRun, iHoldRatio, rSense);
}
#endif
