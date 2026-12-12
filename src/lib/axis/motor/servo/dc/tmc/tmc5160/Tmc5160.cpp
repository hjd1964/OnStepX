// Native TMC5160 direct-current DC servo.
#include "Tmc5160.h"
#ifdef SERVO_TMC5160_DC_PRESENT
#include "../../../../../../gpioEx/GpioEx.h"

ServoTmc5160DC::ServoTmc5160DC(uint8_t axisNumber, const ServoPins *Pins, const ServoSettings *Settings, float pwmMinimum, float pwmMaximum)
  : ServoDcDriver(axisNumber, Pins, Settings, pwmMinimum, pwmMaximum) {
  sstrcpy(axisPrefix, " Axis_Tmc5160DC, ");
  axisPrefix[5] = '0' + axisNumber;
}

bool ServoTmc5160DC::init(bool reverse) {
  if (initSucceeded && !driver.hasWriteError()) return true;
  initSucceeded = false;
  if (Pins->m3 == OFF || DRIVER_TMC_SPI_WRITE_ONLY == ON) return false;
  if (!ServoDcDriver::init(reverse)) return false;
  pinModeEx2(Pins->ph1, OUTPUT, LOW);
  pinModeEx2(Pins->ph2, OUTPUT, LOW);
  if (!onstep::tmc::beginSpi(spi, axisNumber, Pins->m0, Pins->m1, Pins->m2, Pins->m3) || !driver.begin(spi)) return false;
  status.communicationError = false;
  if (!driver.setDirectMode(true)) return false;
  // Preserve the existing DC mode's full digital current scale.
  driver.setCurrent(325.0F / 0.075F, 1.0F, 0.075F);
  driver.setStealthChop(true);
  driver.setPwmAutoscale(false);
  driver.setPwmOffset(255);
  driver.setPwmGradient(4);
  driver.setDirectCurrent(0);
  #ifdef MOTOR_DRIVER_DETECT
    readStatus();
    if (status.communicationError || status.overTemperature ||
        status.outputA.shortToGround) return false;
  #endif
  if (!nativeTmcEnable(status, driver, true)) return false;
  initSucceeded = true;
  return true;
}

void ServoTmc5160DC::enable(bool state) {
  driver.setDirectCurrent(0);
  ServoDcDriver::enable(state);
  if (!nativeTmcEnable(status, driver, state)) ServoDcDriver::enable(false);
  ServoDriver::updateStatus();
}

void ServoTmc5160DC::pwmUpdate(float power01) {
  int32_t power = lroundf(power01 * 255.0F);
  if (power > 255) power = 255;
  if (power < -255) power = -255;
  if (reversed) power = -power;
  driver.setDirectCurrent((int16_t)power);
}

void ServoTmc5160DC::readStatus() { nativeTmcReadStatus(status, driver, false); }
#endif
