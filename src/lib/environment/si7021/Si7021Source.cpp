#include "Si7021Source.h"
#include "../../tasks/OnTask.h"
namespace onstep { namespace environment {
static void si7021InitializationWait(unsigned long ms) { tasks.yield(ms); }
Si7021Source::Si7021Source(Slot slot, TwoWire &wire) :
  source(slot, Si7021::capabilities(), "Si7021/HTU21D"), wire(wire), sensor(wire, si7021InitializationWait) {}
bool Si7021Source::begin(uint8_t address, void (*callback)(), const char *taskName) {
  if (active) return true;
  if (!source.available()) return false;
  wire.begin();
  #ifdef HAL_WIRE_CLOCK
    wire.setClock(HAL_WIRE_CLOCK);
  #endif
  const bool found = sensor.begin(address);
  #ifdef HAL_WIRE_RESET_AFTER_CONNECT
    wire.end(); wire.begin();
  #endif
  #ifdef HAL_WIRE_CLOCK
    wire.setClock(HAL_WIRE_CLOCK);
  #endif
  if (!found) { DLF("WRN: Si7021Source.begin(), Si7021/HTU21D not found or configuration failed"); return false; }
  if (!tasks.add(25, 0, true, 7, callback, taskName)) {
    DLF("WRN: Si7021Source.begin(), monitor task failed"); return false;
  }
  source.attach();
  nextStartAt = (uint32_t)millis();
  active = true;
  return true;
}
void Si7021Source::start(Metric metric) {
  current = metric;
  acquiring = sensor.start(metric);
  if (!acquiring) source.publish(metric, NAN);
}
void Si7021Source::poll() {
  if (!active) return;
  const uint32_t now = (uint32_t)millis();
  if (!acquiring) {
    if ((int32_t)(now - nextStartAt) < 0) return;
    nextStartAt = now + 30000UL;
    start(source.owns(Metric::Temperature) ? Metric::Temperature : Metric::Humidity);
    // A failed temperature command must not suppress the independent RH metric.
    if (!acquiring && current == Metric::Temperature && source.owns(Metric::Humidity)) start(Metric::Humidity);
    return;
  }
  Sample sample;
  const auto result = sensor.poll(sample);
  if (result == Si7021::Result::Pending) return;
  source.publish(sample);
  acquiring = false;
  if (current == Metric::Temperature && source.owns(Metric::Humidity)) start(Metric::Humidity);
}
} }
