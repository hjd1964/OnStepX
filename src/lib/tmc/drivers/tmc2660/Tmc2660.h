// TMC2660 uses five write-only configuration registers and 20-bit SPI datagrams.
#pragma once
#include "../../Driver.h"
namespace onstep { namespace tmc {
class Tmc2660 : public Driver {
  public:
    bool begin(Transport &transport) override;
    void setMicrosteps(uint16_t subdivisions) override;
    void setInterpolation(bool state) override;
    void setCurrent(float peak, float holdRatio, float rSense, bool byPot = false) override;
    void setStealthChop(bool state) override { (void)state; } // SpreadCycle only
    void setEnabled(bool state) override;
    bool readStatus(Status &status) override;
  private:
    void writeChop();
    uint32_t control = 0, chop = 0x10155, smart = 0, current = 0, configuration = 0;
    bool enabled = false;
    float runCurrent = 1;
};
} }
