// -----------------------------------------------------------------------------------------------------------------
// gets rain sensor info. 1 is Rain, 2 is Warn, and 3 is Dry
// this is for the typical eBay rain sensor like this one:
// http://www.ebay.com/itm/Raindrops-Detection-sensor-modue-rain-module-weather-module-Humidity-For-Arduino-/400439668701

#include "RainGeneric.h"
#include "../../Source.h"

#if defined(WEATHER_SENSOR_RAIN_GENERIC) && WEATHER_SENSOR_RAIN_GENERIC != OFF

using onstep::environment::Metric;
static onstep::environment::Source sourceRainGenericOutdoor(onstep::environment::Slot::Outdoor, (onstep::environment::Capabilities)(onstep::environment::capability(Metric::Rain)), "Analog Rain Sensor");

#include "../../../tasks/OnTask.h"
#include "../../Inputs.h"

void rainGenericWrapper() { rainGeneric.poll(); }

// setup analog rain sensor
bool RainGeneric::init() {
  if (active) return true;
  if (!sourceRainGenericOutdoor.available()) return false;
  if (onstep::environment::analogInputPin(WEATHER_SENSOR_RAIN_GENERIC) < 0) {
    DLF("WRN: RainGeneric, configured analog input is unavailable");
    return false;
  }
  const float low = (float)WEATHER_SENSOR_RAIN_LOW;
  const float high = (float)WEATHER_SENSOR_RAIN_HIGH;
  if (!isfinite(low) || !isfinite(high) || low < 0.0F || high > 1.0F || low > high) {
    DLF("WRN: RainGeneric, thresholds must satisfy 0 <= LOW <= HIGH <= 1");
    return false;
  }

  VF("MSG: RainGeneric, start monitor task (default rate priority 7)... ");
  if (tasks.add(WEATHER_SENSOR_SAMPLE_PERIOD, 0, true, 7, rainGenericWrapper,"weaRain")) {
    VLF("success");
    sourceRainGenericOutdoor.attach();
    active = true;
  } else { VLF("FAILED!"); DLF("ERR: RainGeneric, monitor task failed"); }

  return active;
}

// update
void RainGeneric::poll() {
  float sampleRain = NAN;
  if (!active) return;

  const float rain = onstep::environment::readAnalogInput(WEATHER_SENSOR_RAIN_GENERIC);
  const uint32_t capturedAt = (uint32_t)millis();
  // Both ADC rails are meaningful for rain modules and follow the thresholds.
  if (isfinite(rain) && rain >= 0.0F && rain <= 1.0F) {
    if (rain <= (float)WEATHER_SENSOR_RAIN_LOW) sampleRain = 1.0F;
    else if (rain > (float)WEATHER_SENSOR_RAIN_HIGH) sampleRain = 3.0F;
    else sampleRain = 2.0F;
  }
  sourceRainGenericOutdoor.publish(Metric::Rain, sampleRain, capturedAt);
}

RainGeneric rainGeneric;

#endif
