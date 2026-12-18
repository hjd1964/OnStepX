// TMC2209: chip-local register shadows and bit positions.
#pragma once
#include "../../Driver.h"

namespace onstep { namespace tmc {
class Tmc2209 : public Driver {
  public:
    bool begin(Transport &transport) override;
    void setMicrosteps(uint16_t subdivisions) override;
    void setInterpolation(bool enabled) override;
    void setCurrent(float peak, float holdRatio, float rSense, bool byPot = false) override;
    void setStealthChop(bool enabled) override;
    void setEnabled(bool enabled) override;
    bool readStatus(Status &status) override;
    // [改动 2026-12-17 14:05] 回读 IOIN 原始值（bit7=STEP、bit9=DIR），供接线自检使用
    bool readInputs(uint32_t &value) override;
    void setPwmAutoscale(bool enabled) override;
    void setPwmAutograd(bool enabled) override;
    void setPwmOffset(uint8_t offset) override;
    void setPwmGradient(uint8_t gradient) override;
    void setPwmThreshold(uint32_t threshold) override;
    bool hasStallGuard() const override { return true; }
    bool stallGuardUsesStealthChop() const override { return true; }
    void setStallThreshold(uint8_t percent) override;
    bool readStallResult(uint32_t &result) override;
    bool setVelocityMode() override;
    void setVelocity(int32_t velocity) override;
  private:
    bool writeChop();
    uint32_t gconf = 0, chop = 0x10008053UL, pwm = 0xC10D0024UL;
    uint32_t current = 0, cool = 0;
    bool enabled = false;
    float runCurrent = 1;
};
} }

