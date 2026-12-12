// A physical sensor claims only the metrics not supplied by another sensor.
#pragma once
#include "Environment.h"

namespace onstep { namespace environment {
class Source {
  public:
    Source(Slot slot, Capabilities supported, const char *name) : slot(slot), supported(supported), name(name) {}
    bool available() const {
      for (uint8_t i = 0; i < METRIC_COUNT; i++)
        if ((supported & capability((Metric)i)) && !readings.has(slot, (Metric)i)) return true;
      return false;
    }
    bool attach() { assigned = readings.attach(slot, this, supported, name); return assigned != 0; }
    bool owns(Metric metric) const { return (assigned & capability(metric)) != 0; }
    void publish(Metric metric, float value, uint32_t capturedAt = millis()) {
      Sample sample(capability(metric), capturedAt);
      sample.set(metric, value);
      readings.publish(slot, this, sample);
    }
    void publish(const Sample &sample) { readings.publish(slot, this, sample); }
  private:
    Slot slot;
    Capabilities supported, assigned = 0;
    const char *name;
};
} }
