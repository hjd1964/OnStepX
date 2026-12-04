// -----------------------------------------------------------------------------------
// TMC2240 step/dir driver with software SPI configuration
#pragma once

#include "../../../../../../../Common.h"

#ifdef TMC2240_PRESENT

#include "../../TmcStepDirDriverNSG.h"
#include "../../../../../../softSpi/SoftSpi.h"

// IREF resistor in ohms, not a current-sense resistor.
#ifndef TMC2240_RREF
  #define TMC2240_RREF 12000
#endif
#if TMC2240_RREF < 12000 || TMC2240_RREF > 60000
  #error "TMC2240_RREF must be from 12000 to 60000 ohms."
#endif

class StepDirTmc2240 : public TmcStepDirDriverNSG {
  public:
    StepDirTmc2240(uint8_t axisNumber, const StepDirDriverPins *Pins, const StepDirDriverSettings *Settings,
                  int16_t currentHold, int16_t currentRun, int16_t currentSlewing, int8_t intpol);

    bool init() override;
    void modeMicrostepTracking() override;
    int modeMicrostepSlewing() override;
    void modeDecayTracking() override;
    void modeDecaySlewing() override;
    bool enable(bool state) override;
    void calibrateDriver() override;

  private:
    void readStatus() override;
    void setCurrent(float run, float hold);
    void setDecayMode(int mode);
    void writeChop();
    void writeReg(uint8_t address, uint32_t value);
    uint32_t readReg(uint8_t address);

    SoftSpi spi;
    uint32_t chop = 0;
    bool powered = true;
};

#endif
