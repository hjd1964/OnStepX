// -----------------------------------------------------------------------------------
// axis servo TMC5160 DC motor driver

#include "Tmc5160.h"

#ifdef SERVO_TMC5160_DC_PRESENT

#include "../../../../../../tasks/OnTask.h"
#include "../../../../../../gpioEx/GpioEx.h"

// help with pin names
#define mosi m0
#define sck  m1
#define cs   m2
#define miso m3

ServoTmc5160DC::ServoTmc5160DC(uint8_t axisNumber, const ServoPins *Pins, const ServoSettings *Settings, float pwmMinimum, float pwmMaximum)
                               :ServoDcDriver(axisNumber, Pins, Settings, pwmMinimum, pwmMaximum) {
  if (axisNumber < 1 || axisNumber > 9) return;

  strcpy(axisPrefix, " Axis_ServoTmc5160DC, ");
  axisPrefix[5] = '0' + axisNumber;
 }

bool ServoTmc5160DC::init(bool reverse) {
  if (initSucceeded) return true;

  if (Pins->miso == OFF) { DF("ERR:"); D(axisPrefix); DLF("TMC servo requires bidirectional SPI (MISO)!"); return false; }
  if (!ServoDcDriver::init(reverse)) return false;

  // get TMC SPI driver ready
  // Set S/D motion pins to known, fixed states before enabling outputs.
  pinModeEx2(Pins->ph1, OUTPUT, LOW); // step
  pinModeEx2(Pins->ph2, OUTPUT, LOW); // dir

  VF("MSG:"); V(axisPrefix); VLF("TMC current control at max (IHOLD, IRUN, and IGOTO ignored)");

  if (driver == nullptr) driver = new TMC5160Stepper(Pins->cs, Pins->mosi, Pins->miso, Pins->sck);
  if (driver == nullptr) { DF("ERR:"); D(axisPrefix); DLF("couldn't allocate TMC driver!"); return false; }
  driver->begin();
  driver->direct_mode(true);
  driver->en_pwm_mode(true);
  driver->pwm_autoscale(false);
  driver->pwm_ofs(255);
  driver->pwm_grad(4);
  driver->ihold(0);
  driver->irun(31);
  driver->toff(5);

  driver->XTARGET((uint32_t)(lround(0) & 0b111111111));

  // check to see if the driver is there and ok
  #ifdef MOTOR_DRIVER_DETECT
    readStatus();
    if (!status.standstill || status.overTemperature) { DF("ERR:"); D(axisPrefix); DLF("no driver detected!"); return false; }
  #endif

  initSucceeded = true;
  return true;
}

// enable or disable the driver using the enable pin or other method
void ServoTmc5160DC::enable(bool state) {
  // Clear the retained command before changing power or the enable pin.
  driver->XTARGET(0);
  ServoDcDriver::enable(state);

  VF("MSG:"); V(axisPrefix); VF("powered "); if (state) { VF("up"); } else { VF("down"); } VLF(" using SPI");

  if (state) { driver->ihold(31); } else { driver->ihold(0); }

  ServoDriver::updateStatus();
}

void ServoTmc5160DC::pwmUpdate(float power01) {

  // signed 9-bit value: -255..+255
  int32_t power = (int32_t)lroundf(power01 * 255.0F);
  if (power > 255) power = 255; else
  if (power < -255) power = -255;
  if (reversed) power = -power;

  driver->XTARGET((uint32_t)(power & 0x1FF)); // 9-bit two's complement
}

// read status info. from driver
void ServoTmc5160DC::readStatus() {
  TMC2130_n::DRV_STATUS_t status_result;
  status_result.sr = 0;

  status_result.sr = driver->DRV_STATUS();

  // The shared TMC2130 bitfields omit phase A's short-to-supply bit.
  status.outputA.shortToGround = status_result.s2ga || (status_result.sr & (1UL << 12));
  status.outputA.openLoad      = status_result.ola;
  status.outputB.shortToGround = false;
  status.outputB.openLoad      = false;
  status.overTemperatureWarning= status_result.otpw;
  status.overTemperature       = status_result.ot;
  status.standstill            = status_result.stst;
}

#endif
