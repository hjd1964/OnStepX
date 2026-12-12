// Adapt the common native motor operations to the existing SG/non-SG bases.
#pragma once
#include "TmcStepDirDriverSG.h"
#include "TmcStepDirDriverNSG.h"

#ifdef STEP_DIR_MOTOR_PRESENT
class StepDirTmcNativeSG : public TmcStepDirDriverSG {
  public:
    StepDirTmcNativeSG(uint8_t axisNumber, const StepDirDriverPins *Pins, const StepDirDriverSettings *Settings,
                      int16_t currentHold, int16_t currentRun, int16_t currentSlewing, int8_t intpol);
    bool init() override;
    bool hasStallDetect() const override { return nativeInitialized && !nativeChip->hasWriteError() && nativeChip->canRead() && nativeChip->hasStallGuard(); }
  protected:
    uint32_t readSgRegister() override;
    bool stallGuardModeActive() const override;
    void applySgSensitivityPercent(uint8_t percent) override;
};

class StepDirTmcNativeNSG : public TmcStepDirDriverNSG {
  public:
    StepDirTmcNativeNSG(uint8_t axisNumber, const StepDirDriverPins *Pins, const StepDirDriverSettings *Settings,
                       int16_t currentHold, int16_t currentRun, int16_t currentSlewing, int8_t intpol);
    bool init() override;
};
#endif
