#pragma once
#include "Dht.h"
namespace onstep { namespace environment {
class DhtGpio {
  public:
    using Wait = void (*)(unsigned long);
    DhtGpio(void (*edgeCallback)(), Wait wait) : edgeCallback(edgeCallback), wait(wait) {}
    bool begin(int pin, uint8_t model);
    bool start();
    Dht::Result poll(Sample &sample);
    void IRAM_ATTR edge();
  private:
    void (*edgeCallback)();
    Wait wait;
    Dht decoder;
    int pin = -1, interrupt = -1;
    uint8_t model = 0;
    volatile bool capturing = false;
    uint32_t releasedAt = 0;
};
} }
