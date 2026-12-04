// -----------------------------------------------------------------------------------
// axis step/dir motor driver, TMC2160Stepper

#include "Tmc2160.h"
 
#if defined(DRIVER_TMC_STEPPER) && defined(TMC2160_PRESENT)

#include "../../../../../../gpioEx/GpioEx.h"

// help with pin names
#define mosi m0
#define sck  m1
#define cs   m2
#define miso m3

// constructor
StepDirTmc2160::
StepDirTmc2160(uint8_t axisNumber, const StepDirDriverPins *Pins, const StepDirDriverSettings *Settings,
               int16_t currentHold, int16_t currentRun, int16_t currentSlewing, int8_t  intpol)
               :TmcStepDirDriverSG(axisNumber, Pins, Settings, currentHold, currentRun, currentSlewing, intpol) {
  strcpy(axisPrefix, " Axis_Tmc2160StepDir, ");
  axisPrefix[5] = '0' + axisNumber;
}

// setup driver
bool StepDirTmc2160::init() {
  if (initAllocated) return initSucceeded;
  if (!TmcStepDirDriverSG::init()) return false;

  #ifdef TMC2160_RSENSE_KRAKEN
    if (axisNumber <= 4) rSense = TMC2160_RSENSE_KRAKEN;
  #endif
  #ifdef DRIVER_TMC_STEPPER_HW_SPI
    driver = new TMC2160Stepper(Pins->cs, rSense);
  #else
    driver = new TMC2160Stepper(Pins->cs, rSense, Pins->mosi, Pins->miso, Pins->sck);
  #endif
  if (driver == nullptr) { DF("ERR:"); D(axisPrefix); DLF("couldn't allocate TMC driver!"); return false; }
  initAllocated = true;
  driver->begin();
  driver->intpol(intpol.value == ON);
  modeMicrostepTracking();
  driver->en_pwm_mode(false);

  current(iRun, iHoldRatio);

  // enable StallGuard / CoolStep speed threshold gating
  // common "don't-care yet" value: always enable while moving
  driver->TCOOLTHRS(0xFFFFF); // width depends on part; library handles masking

  // if you are NOT using CoolStep current scaling, keep it off
  // disable CoolStep
  driver->semin(0);

  // if we can, check to see if the driver is there
  // check to see if the driver is there and ok
  #ifdef MOTOR_DRIVER_DETECT
    #ifndef DRIVER_TMC_STEPPER_HW_SPI
      if (Pins->miso != OFF)
    #endif
    {
      readStatus();
      if (!status.standstill || status.overTemperature) {
        DF("ERR:"); D(axisPrefix); DLF("no motor driver device detected!");
        return false;
      } else { VF("MSG:"); V(axisPrefix); VLF("motor driver device detected"); }
    }
  #endif

  initSucceeded = true;
  return true;
}

void StepDirTmc2160::modeMicrostepTracking() {
  int16_t microsteps = 0;
  if (normalizedMicrosteps == 1) driver->microsteps(0); else driver->microsteps(normalizedMicrosteps);
}

int StepDirTmc2160::modeMicrostepSlewing() {
  if (microstepRatio > 1) {
    if (normalizedMicrostepsSlewing == 1) driver->microsteps(0); else driver->microsteps(normalizedMicrostepsSlewing);
  }
  return microstepRatio;
}

void StepDirTmc2160::modeDecayTracking() {
  setDecayMode(decay.value);
  current(iRun, iHoldRatio);
}

void StepDirTmc2160::modeDecaySlewing() {
  setDecayMode(decaySlewing.value);
  current(iGoto, 1.0F);
}

void StepDirTmc2160::readStatus() {
  TMC2130_n::DRV_STATUS_t status_result;
  status_result.sr = driver->DRV_STATUS();

  // The shared TMC2130 bitfields omit the newer chip's short-to-supply bits.
  status.outputA.shortToGround = status_result.s2ga || (status_result.sr & (1UL << 12));
  status.outputA.openLoad      = status_result.ola;
  status.outputB.shortToGround = status_result.s2gb || (status_result.sr & (1UL << 13));
  status.outputB.openLoad      = status_result.olb;
  status.overTemperatureWarning= status_result.otpw;
  status.overTemperature       = status_result.ot;
  status.standstill            = status_result.stst;
}

// secondary way to power down not using the enable pin
bool StepDirTmc2160::enable(bool state) {
  if (state) {
    modeDecayTracking();
  } else {
    setDecayMode(STEALTHCHOP);
    driver->ihold(0);
  }
  return true;
}

// calibrate the motor driver if required
void StepDirTmc2160::calibrateDriver() {
  if (decay.value == STEALTHCHOP || decaySlewing.value == STEALTHCHOP) {
    VF("MSG:"); V(axisPrefix); VL("standstill automatic current calibration");
    current(iRun, 1.0F);
    driver->pwm_autoscale(true);
    driver->en_pwm_mode(true);
    delay(1000);
    modeDecayTracking();
  }
}

// set the decay mode STEALTHCHOP or SPREADCYCLE
void StepDirTmc2160::setDecayMode(int decayMode) {
  driver->en_pwm_mode(decayMode != SPREADCYCLE);
}

#endif
