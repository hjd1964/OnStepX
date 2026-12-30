// -----------------------------------------------------------------------------------------------------------------
// Gets rain sensor info. 1 is Rain and 3 is Dry
// For rain sensors that switch a relay. The digital input is switched against ground.
// Tested rain sensors:
// Kemo M152K:
// https://www.kemo-electronic.de/en/House/M152K-Rain-Sensor-Capacitive.php
// Hydreon RG-9:
// https://rainsensors.com/products/rg-9/

#include "RainDigital.h"
#include "../../Source.h"
#include "../../../sense/Sense.h"

#if defined(WEATHER_SENSOR_RAIN_DIGITAL) && WEATHER_SENSOR_RAIN_DIGITAL != OFF

using onstep::environment::Metric;
static onstep::environment::Source sourceRainDigitalOutdoor(onstep::environment::Slot::Outdoor, (onstep::environment::Capabilities)(onstep::environment::capability(Metric::Rain)), "Digital Rain Sensor on Digital Input");

#include "../../../tasks/OnTask.h"
#include "../../Inputs.h"

void rainDigitalWrapper() { rainDigital.poll(); }

// setup rain sensor digital
bool RainDigital::init() {
  if (active) return true;
  if (!sourceRainDigitalOutdoor.available()) return false;

  const int channel = WEATHER_SENSOR_RAIN_DIGITAL;
  const int pin = onstep::environment::senseInputPin(channel);
  const int initState = onstep::environment::senseInputInit(channel);
  const int32_t trigger = onstep::environment::senseInputTrigger(channel);
  if (pin < 0 || trigger < 0 || trigger >= SENSE_MAX_TRIGGER ||
      (initState != INPUT && initState != INPUT_PULLUP && initState != INPUT_PULLDOWN)) {
    DLF("WRN: RainDigital, configured Sense input is unavailable");
    return false;
  }

  VF("MSG: RainDigital, start monitor task (default rate priority 7)... ");
  if (tasks.add(WEATHER_SENSOR_SAMPLE_PERIOD ? 5 : 0, 0, true, 7, rainDigitalWrapper,"weaRain")) {
    VLF("success");
    // Own the configured physical input; global Sense handles may belong to
    // axes or other devices in applications such as OnStepX. No heap allocation.
    static SenseInput rainInput(pin, initState, trigger);
    input = &rainInput;
    nextSampleAt = (uint32_t)millis();
    sourceRainDigitalOutdoor.attach();
    active = true;
  } else { VLF("FAILED!"); DLF("ERR: RainDigital, monitor task failed"); }

  return active;
}

// update
void RainDigital::poll() {
  if (!active || !(WEATHER_SENSOR_SAMPLE_PERIOD)) return;
  // Keep the private input's filter current between published samples.
  const bool wet = input->isOn();
  const uint32_t now = (uint32_t)millis();
  if ((int32_t)(now - nextSampleAt) < 0) return;
  nextSampleAt = now + (WEATHER_SENSOR_SAMPLE_PERIOD);
  sourceRainDigitalOutdoor.publish(Metric::Rain, wet ? 1.0F : 3.0F, now);
}

RainDigital rainDigital;

#endif
