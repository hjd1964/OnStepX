#include "DhtSource.h"
#include "../../tasks/OnTask.h"
namespace onstep { namespace environment {
static void dhtStartWait(unsigned long ms) { tasks.yield(ms); }
DhtSource::DhtSource(Slot slot, void (*edgeCallback)()) :
  source(slot, Dht::capabilities(), "Aosong DHT"), sensor(edgeCallback, dhtStartWait) {}
bool DhtSource::begin(int pin, uint8_t model, uint32_t samplePeriod, void (*callback)(), const char *taskName) {
  if (active) return true;
  if (!source.available() || !sensor.begin(pin, model)) return false;
  if (!tasks.add(samplePeriod ? 5 : 0, 0, true, 7, callback, taskName)) {
    DLF("WRN: DhtSource.begin(), monitor task failed"); return false;
  }
  source.attach();
  period = samplePeriod && samplePeriod < 2000UL ? 2000UL : samplePeriod;
  nextStartAt = (uint32_t)millis() + 2000UL;
  active = true;
  return true;
}
void DhtSource::poll() {
  if (!active || !period) return;
  const uint32_t now = (uint32_t)millis();
  if (!acquiring) {
    if ((int32_t)(now - nextStartAt) < 0) return;
    nextStartAt = now + period;
    acquiring = sensor.start();
    if (!acquiring) source.publish(Sample(Dht::capabilities(), (uint32_t)millis()));
    return;
  }
  Sample sample;
  if (sensor.poll(sample) == Dht::Result::Pending) return;
  acquiring = false;
  source.publish(sample);
}
} }
