// Concrete OnStepX driver types, backed by independent native chip implementations.
#pragma once
#include "TmcStepDirNative.h"
#include "../../../../tmc/drivers/tmc2130/Tmc2130.h"
#include "../../../../tmc/drivers/tmc2160/Tmc2160.h"
#include "../../../../tmc/drivers/tmc2660/Tmc2660.h"
#include "../../../../tmc/drivers/tmc5160/Tmc5160.h"
#include "../../../../tmc/drivers/tmc5161/Tmc5161.h"
#include "../../../../tmc/drivers/tmc2208/Tmc2208.h"
#include "../../../../tmc/drivers/tmc2225/Tmc2225.h"
#include "../../../../tmc/drivers/tmc2209/Tmc2209.h"
#include "../../../../tmc/drivers/tmc2226/Tmc2226.h"
#include "../../../../tmc/drivers/tmc2240/Tmc2240.h"

#ifndef TMC2240_RREF
  #define TMC2240_RREF 12000
#endif
#if defined(TMC2240_PRESENT) && (TMC2240_RREF < 12000 || TMC2240_RREF > 60000)
  #error "TMC2240_RREF must be from 12000 to 60000 ohms."
#endif
#ifdef STEP_DIR_MOTOR_PRESENT
class StepDirTmc2130 : public StepDirTmcNativeSG {
  public:
    StepDirTmc2130(uint8_t axisNumber, const StepDirDriverPins *Pins, const StepDirDriverSettings *Settings,
                     int16_t currentHold, int16_t currentRun, int16_t currentSlewing, int8_t intpol)
      : StepDirTmcNativeSG(axisNumber, Pins, Settings, currentHold, currentRun, currentSlewing, intpol) {
      setNativeDriver(driver, false, true);
    }
  private:
    onstep::tmc::Tmc2130 driver;
};

class StepDirTmc2160 : public StepDirTmcNativeSG {
  public:
    StepDirTmc2160(uint8_t axisNumber, const StepDirDriverPins *Pins, const StepDirDriverSettings *Settings,
                     int16_t currentHold, int16_t currentRun, int16_t currentSlewing, int8_t intpol)
      : StepDirTmcNativeSG(axisNumber, Pins, Settings, currentHold, currentRun, currentSlewing, intpol) {
      setNativeDriver(driver, false, true);
    }
  private:
    onstep::tmc::Tmc2160 driver;
};

class StepDirTmc2660 : public StepDirTmcNativeNSG {
  public:
    StepDirTmc2660(uint8_t axisNumber, const StepDirDriverPins *Pins, const StepDirDriverSettings *Settings,
                     int16_t currentHold, int16_t currentRun, int16_t currentSlewing, int8_t intpol)
      : StepDirTmcNativeNSG(axisNumber, Pins, Settings, currentHold, currentRun, currentSlewing, intpol) {
      setNativeDriver(driver, false, true);
      decay.valueDefault = decaySlewing.valueDefault = SPREADCYCLE;
      decay.min = decay.max = decaySlewing.min = decaySlewing.max = SPREADCYCLE;
    }
  private:
    onstep::tmc::Tmc2660 driver;
};

class StepDirTmc5160 : public StepDirTmcNativeSG {
  public:
    StepDirTmc5160(uint8_t axisNumber, const StepDirDriverPins *Pins, const StepDirDriverSettings *Settings,
                     int16_t currentHold, int16_t currentRun, int16_t currentSlewing, int8_t intpol)
      : StepDirTmcNativeSG(axisNumber, Pins, Settings, currentHold, currentRun, currentSlewing, intpol) {
      setNativeDriver(driver, false, true);
    }
  private:
    onstep::tmc::Tmc5160 driver;
};

class StepDirTmc5161 : public StepDirTmcNativeSG {
  public:
    StepDirTmc5161(uint8_t axisNumber, const StepDirDriverPins *Pins, const StepDirDriverSettings *Settings,
                     int16_t currentHold, int16_t currentRun, int16_t currentSlewing, int8_t intpol)
      : StepDirTmcNativeSG(axisNumber, Pins, Settings, currentHold, currentRun, currentSlewing, intpol) {
      setNativeDriver(driver, false, true);
    }
  private:
    onstep::tmc::Tmc5161 driver;
};

class StepDirTmc2208 : public StepDirTmcNativeNSG {
  public:
    StepDirTmc2208(uint8_t axisNumber, const StepDirDriverPins *Pins, const StepDirDriverSettings *Settings,
                     int16_t currentHold, int16_t currentRun, int16_t currentSlewing, int8_t intpol)
      : StepDirTmcNativeNSG(axisNumber, Pins, Settings, currentHold, currentRun, currentSlewing, intpol) {
      setNativeDriver(driver, true, false);
    }
  private:
    onstep::tmc::Tmc2208 driver;
};

class StepDirTmc2225 : public StepDirTmcNativeNSG {
  public:
    StepDirTmc2225(uint8_t axisNumber, const StepDirDriverPins *Pins, const StepDirDriverSettings *Settings,
                     int16_t currentHold, int16_t currentRun, int16_t currentSlewing, int8_t intpol)
      : StepDirTmcNativeNSG(axisNumber, Pins, Settings, currentHold, currentRun, currentSlewing, intpol) {
      setNativeDriver(driver, true, false);
    }
  private:
    onstep::tmc::Tmc2225 driver;
};

class StepDirTmc2209 : public StepDirTmcNativeSG {
  public:
    StepDirTmc2209(uint8_t axisNumber, const StepDirDriverPins *Pins, const StepDirDriverSettings *Settings,
                     int16_t currentHold, int16_t currentRun, int16_t currentSlewing, int8_t intpol)
      : StepDirTmcNativeSG(axisNumber, Pins, Settings, currentHold, currentRun, currentSlewing, intpol) {
      setNativeDriver(driver, true, true);
    }
  private:
    onstep::tmc::Tmc2209 driver;
};

class StepDirTmc2226 : public StepDirTmcNativeSG {
  public:
    StepDirTmc2226(uint8_t axisNumber, const StepDirDriverPins *Pins, const StepDirDriverSettings *Settings,
                     int16_t currentHold, int16_t currentRun, int16_t currentSlewing, int8_t intpol)
      : StepDirTmcNativeSG(axisNumber, Pins, Settings, currentHold, currentRun, currentSlewing, intpol) {
      setNativeDriver(driver, true, true);
    }
  private:
    onstep::tmc::Tmc2226 driver;
};

class StepDirTmc2240 : public StepDirTmcNativeSG {
  public:
    StepDirTmc2240(uint8_t axisNumber, const StepDirDriverPins *Pins, const StepDirDriverSettings *Settings,
                     int16_t currentHold, int16_t currentRun, int16_t currentSlewing, int8_t intpol)
      : StepDirTmcNativeSG(axisNumber, Pins, Settings, currentHold, currentRun, currentSlewing, intpol) {
      setNativeDriver(driver, false, true);
      driver.setReferenceResistance(TMC2240_RREF);
      const int16_t limit = 36000000UL / TMC2240_RREF;
      if (currentMax > limit) currentMax = limit;
      this->currentHold.max = this->currentRun.max = this->currentSlewing.max = currentMax;
      this->currentRun.min = this->currentSlewing.min = 1;
    }
  private:
    onstep::tmc::Tmc2240 driver;
};

#endif
