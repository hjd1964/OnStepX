// TMC2240: chip-local register shadows and current-reference control.
#pragma once
#include "../../Driver.h"
namespace onstep { namespace tmc {
class Tmc2240 : public Driver {
  public:
    bool begin(Transport &transport) override;
    void setMicrosteps(uint16_t subdivisions) override;
    void setInterpolation(bool state) override;
    void setCurrent(float peak, float holdRatio, float rSense, bool byPot = false) override;
    void setStealthChop(bool state) override;
    void setEnabled(bool state) override;
    bool readStatus(Status &status) override;
    // StallGuard2 load measurement in SpreadCycle.
    bool hasStallGuard() const override { return true; }
    bool stallGuardUsesStealthChop() const override { return false; }
    void setStallThreshold(uint8_t percent) override;
    bool readStallResult(uint32_t &result) override;
    void setPwmAutoscale(bool state) override;
    void setPwmAutograd(bool state) override;
    void setPwmOffset(uint8_t offset) override;
    void setPwmGradient(uint8_t gradient) override;
    void setPwmThreshold(uint32_t threshold) override;
    void setReferenceResistance(float ohms) {
      if (ohms >= 12000 && ohms <= 60000) referenceResistance = ohms;
    }
  private:
    bool writeChop();
    uint32_t gconf = 8, chop = 0x00010153UL, pwm = 0xC40C001EUL, cool = 0;
    bool enabled = false;
    float runCurrent = 1, referenceResistance = 12000;
};
} }
