#pragma once
#include "../Source.h"
#include "DhtGpio.h"
namespace onstep { namespace environment {
class DhtSource {
  public:
    DhtSource(Slot slot, void (*edgeCallback)());
    bool begin(int pin, uint8_t model, uint32_t samplePeriod, void (*callback)(), const char *taskName);
    void poll();
    void IRAM_ATTR edge() { sensor.edge(); }
  private:
    Source source;
    DhtGpio sensor;
    bool active = false, acquiring = false;
    uint32_t period = 5000, nextStartAt = 0;
};
} }
