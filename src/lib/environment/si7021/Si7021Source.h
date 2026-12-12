// Common indoor/outdoor adapter, publishing each metric at its own capture time.
#pragma once
#include "../Source.h"
#include "Si7021Wire.h"
namespace onstep { namespace environment {
class Si7021Source {
  public:
    Si7021Source(Slot slot, TwoWire &wire);
    bool begin(uint8_t address, void (*callback)(), const char *taskName);
    void poll();
  private:
    void start(Metric metric);
    Source source;
    TwoWire &wire;
    Si7021Wire sensor;
    bool active = false, acquiring = false;
    Metric current = Metric::Temperature;
    uint32_t nextStartAt = 0;
};
} }
