// -----------------------------------------------------------------------------------------------------------------
// gets windspeed in kph
// Modern Device Wind Sensor Rev. P, using the existing OCS calibration curve.

#include "WindModernRevP.h"
#include "../../Source.h"

#if defined(WEATHER_SENSOR_WIND_REV_P) && WEATHER_SENSOR_WIND_REV_P != OFF

using onstep::environment::Metric;
static onstep::environment::Source sourceWindModernRevPOutdoor(onstep::environment::Slot::Outdoor, (onstep::environment::Capabilities)(onstep::environment::capability(Metric::WindSpeed)), "Modern Devices Rev.P Anemometer on AIN");

#include "../../../tasks/OnTask.h"
#include "../../Inputs.h"

void windRevPWrapper() { windRevP.poll(); }

// setup anemometer
bool WindRevP::init() {
  if (active) return true;
  if (!sourceWindModernRevPOutdoor.available()) return false;
  if (onstep::environment::analogInputPin(WEATHER_SENSOR_WIND_REV_P) < 0) {
    DLF("WRN: WindRevP, configured analog input is unavailable");
    return false;
  }

  VF("MSG: WindRevP, start monitor task (default rate priority 7)... ");
  if (tasks.add(WEATHER_SENSOR_SAMPLE_PERIOD, 0, true, 7, windRevPWrapper, "weaRevP")) {
    VLF("success");
    sourceWindModernRevPOutdoor.attach();
    active = true;
  } else { VLF("FAILED!"); DLF("ERR: WindRevP, monitor task failed"); }

  return active;
}

// update
void WindRevP::poll() {
  float sampleWindSpeed = NAN;
  if (!active) return;

  const float input = onstep::environment::readAnalogInput(WEATHER_SENSOR_WIND_REV_P);
  const uint32_t capturedAt = (uint32_t)millis();
  // Keep nonfinite, out-of-range and rail readings unavailable. A single analog
  // channel cannot otherwise establish whether the sensor is connected.
  if (isfinite(input) && input > 0.0F && input < 1.0F) {
    // Normalize to the original 10-bit, 5 V calibration independently of the
    // controller's ADC resolution and supply voltage.
    const float adu = (float)round(input*1023.0F*(HAL_VCC/5.0F));
    sampleWindSpeed = adu <= 264.0F ? 0.0F : powf((adu - 264.0F)/85.6814F, 3.36814F)*1.60934F;
  }
  sourceWindModernRevPOutdoor.publish(Metric::WindSpeed, sampleWindSpeed, capturedAt);
  // The separate TMP output is not sampled; no software temperature correction.
}

WindRevP windRevP;

#endif
