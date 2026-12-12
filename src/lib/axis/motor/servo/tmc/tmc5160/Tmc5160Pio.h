#pragma once
#include "../../../../../../Common.h"
#if defined(SERVO_TMC5160_PIO_PRESENT) && !defined(__MBED__) && (defined(ARDUINO_ARCH_RP2040) || defined(ARDUINO_ARCH_RP2350))
#include "../pio/TmcPio.h"
#include "../../../../../tmc/drivers/tmc5160/Tmc5160.h"

class ServoTmc5160Pio : public ServoTmcPio {
  public:
    using ServoTmcPio::ServoTmcPio;
    const char *name() override { return "TMC5160 (PIO/SPI)"; }
  protected:
    onstep::tmc::Driver &chip() override { return driver; }
    bool checkInterface(onstep::tmc::Transport &bus) override {
      // SD_MODE is a hardware strap: it must select external STEP/DIR.
      if (!bus.canRead()) return true;
      uint32_t ioin;
      return bus.read(0x04, ioin) && (ioin >> 24) == 0x30 && (ioin & (1UL << 6));
    }
  private:
    onstep::tmc::Tmc5160 driver;
};
#endif
