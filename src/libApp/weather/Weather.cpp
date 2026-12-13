// Weather calculations using the shared environment measurements.
#include "Weather.h"
#include "../../lib/tasks/OnTask.h"
using onstep::environment::Metric;
using onstep::environment::Slot;
using onstep::environment::environment;

void weatherPollWrapper() { weather.poll(); }
bool Weather::init() {
  environment.init();
  // Client weather commands refresh individual metrics; retain them for one day.
  environment.setExternalMaxAge(Slot::Outdoor, 24UL*60UL*60UL*1000UL);
  // Physical sources own acquisition and timestamps. Only averaging belongs here.
  const auto *channel = environment.reading(Slot::Outdoor, Metric::Temperature);
  if (!active && channel && channel->source && channel->source != &environment) {
    if (!tasks.add(1000, 0, true, 7, weatherPollWrapper, "WeaPoll")) return false;
    active = true;
  }
  return true;
}
void Weather::poll() {
  const auto *channel = environment.reading(Slot::Outdoor, Metric::Temperature);
  const float temperature = environment.getTemperature();
  if (!isfinite(temperature)) { averageTemperature = NAN; sampled = false; return; }
  if (sampled && channel->lastValidAt == lastSampleAt) return;
  averageTemperature = sampled ? (averageTemperature*9.0F + temperature)/10.0F : temperature;
  sampled = true;
  lastSampleAt = channel->lastValidAt;
}
float Weather::getTemperature() {
  const float temperature = environment.getTemperature();
  if (!isfinite(temperature)) return NAN;
  return active && sampled ? averageTemperature : temperature;
}
bool Weather::setTemperature(float value) { return environment.setTemperature(value); }
float Weather::getPressure() { return environment.getPressure(); }
bool Weather::setPressure(float value) { return environment.setPressure(value); }
float Weather::getHumidity() { return environment.getHumidity(); }
bool Weather::setHumidity(float value) { return environment.setHumidity(value); }
float Weather::getDewPoint() { return getTemperature() - (100.0F - getHumidity())/5.0F; }
Weather weather;
