#pragma once
#include "../../../../../../Common.h"
#if defined(SERVO_TMC2240_PIO_PRESENT) && !defined(__MBED__) && (defined(ARDUINO_ARCH_RP2040) || defined(ARDUINO_ARCH_RP2350))
#include "../pio/TmcPio.h"
#include "../../../../../tmc/drivers/tmc2240/Tmc2240.h"

class ServoTmc2240Pio : public ServoTmcPio {
  public:
    using ServoTmcPio::ServoTmcPio;
    const char *name() override { return "TMC2240 (PIO/SPI)"; }
  protected:
    onstep::tmc::Driver &chip() override { return driver; }
    void configureChip() override { driver.setReferenceResistance(TMC2240_RREF); }
  private:
    onstep::tmc::Tmc2240 driver;
};
#endif
