// TMC5161: chip-local register shadows and bit positions.
#pragma once
#include "../../Driver.h"

namespace onstep { namespace tmc {
class Tmc5161 : public Driver {
  public:
    bool begin(Transport &transport) override;
    void setMicrosteps(uint16_t subdivisions) override;
    void setInterpolation(bool enabled) override;
    void setCurrent(float peak, float holdRatio, float rSense, bool byPot = false) override;
    void setStealthChop(bool enabled) override;
    void setEnabled(bool enabled) override;
    bool readStatus(Status &status) override;
    void setPwmAutoscale(bool enabled) override;
    void setPwmAutograd(bool enabled) override;
    void setPwmOffset(uint8_t offset) override;
    void setPwmGradient(uint8_t gradient) override;
    void setPwmThreshold(uint32_t threshold) override;
    bool hasStallGuard() const override { return true; }
    bool stallGuardUsesStealthChop() const override { return false; }
    void setStallThreshold(uint8_t percent) override;
    bool readStallResult(uint32_t &result) override;
    bool setDirectMode(bool enabled) override;
    void setDirectCurrent(int16_t current) override;
    bool setVelocityMode() override;
    void setVelocity(int32_t velocity) override;
  private:
    bool writeChop();
    uint32_t gconf = 0, chop = 0x10410153UL, pwm = 0xC40C001EUL;
    uint32_t current = 0, cool = 0;
    bool enabled = false;
    float runCurrent = 1;
};
} }

