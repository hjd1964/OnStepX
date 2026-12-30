// -----------------------------------------------------------------------------------------------------------------------------
// Analog for Temperature (TMP36, LM35, etc.)
#include "TAnalog.h"
#include "../../Source.h"

#if defined(WEATHER_SENSOR_T_ANALOG) && WEATHER_SENSOR_T_ANALOG != OFF

using onstep::environment::Metric;
static onstep::environment::Source sourceTAnalogOutdoor(onstep::environment::Slot::Outdoor, (onstep::environment::Capabilities)(onstep::environment::capability(Metric::Temperature)), "Analog Temperature Sensor");

#include "../../../tasks/OnTask.h"

#include "../../Inputs.h"

void AnalogwWrapper() { analogTemperaturew.poll(); }

bool AnalogTemperaturew::init() {
  if (active) return true;
  if (!sourceTAnalogOutdoor.available()) return false;
  if (onstep::environment::analogInputPin(WEATHER_SENSOR_T_ANALOG) < 0) {
    DLF("WRN: TAnalogw, configured analog input is unavailable");
    return false;
  }

  VF("MSG: TAnalogw, start monitor task (default rate priority 7)... ");
  if (tasks.add(WEATHER_SENSOR_SAMPLE_PERIOD, 0, true, 7, AnalogwWrapper, "weaAnlg")) {
    VLF("success");
    sourceTAnalogOutdoor.attach();
    active = true;
  } else { VLF("FAILED!"); DLF("ERR: TAnalogw, monitor task failed"); }

  return active;
}

// update
void AnalogTemperaturew::poll() {
  float sampleTemperature = NAN;
  if (!active) return;

  const float input = onstep::environment::readAnalogInput(WEATHER_SENSOR_T_ANALOG);
  const uint32_t capturedAt = (uint32_t)millis();
  // Read once even when a custom conversion evaluates its argument repeatedly.
  if (isfinite(input) && input >= 0.0F && input <= 1.0F)
    sampleTemperature = (float)WEATHER_SENSOR_T_ANALOG2DEGC(input);
  sourceTAnalogOutdoor.publish(Metric::Temperature, sampleTemperature, capturedAt);
}

AnalogTemperaturew analogTemperaturew;

#endif
