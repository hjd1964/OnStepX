// -----------------------------------------------------------------------------------------------------------------------------
// Analog for inside Temperature (TMP36, LM35, etc.)
#include "TAnalog.h"
#include "../../Source.h"

#if defined(THERMOSTAT_SENSOR_T_ANALOG) && THERMOSTAT_SENSOR_T_ANALOG != OFF

using onstep::environment::Metric;
static onstep::environment::Source sourceTAnalogIndoor(onstep::environment::Slot::Indoor, (onstep::environment::Capabilities)(onstep::environment::capability(Metric::Temperature)), "Analog Temperature Sensor");

#include "../../../tasks/OnTask.h"

#include "../../Inputs.h"

void AnalogtWrapper() { analogTemperaturet.poll(); }

bool AnalogTemperaturet::init() {
  if (active) return true;
  if (!sourceTAnalogIndoor.available()) return false;
  if (onstep::environment::analogInputPin(THERMOSTAT_SENSOR_T_ANALOG) < 0) {
    DLF("WRN: Analogt, configured analog input is unavailable");
    return false;
  }

  VF("MSG: Analogt, start monitor task (default rate priority 7)... ");
  if (tasks.add(WEATHER_SENSOR_SAMPLE_PERIOD, 0, true, 7, AnalogtWrapper, "thsAnlg")) {
    VLF("success");
    sourceTAnalogIndoor.attach();
    active = true;
  } else { VLF("FAILED!"); DLF("ERR: Analogt, monitor task failed"); }

  return active;
}

// update
void AnalogTemperaturet::poll() {
  float sampleTemperature = NAN;
  if (!active) return;

  const float input = onstep::environment::readAnalogInput(THERMOSTAT_SENSOR_T_ANALOG);
  const uint32_t capturedAt = (uint32_t)millis();
  if (isfinite(input) && input >= 0.0F && input <= 1.0F)
    sampleTemperature = (float)THERMOSTAT_SENSOR_T_ANALOG2DEGC(input);
  sourceTAnalogIndoor.publish(Metric::Temperature, sampleTemperature, capturedAt);
}

AnalogTemperaturet analogTemperaturet;

#endif
