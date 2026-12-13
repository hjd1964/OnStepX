#include "Environment.h"

namespace onstep { namespace environment {
namespace {
bool valid(Slot slot, Metric metric) {
  return (uint8_t)slot < (uint8_t)Slot::Count && (uint8_t)metric < METRIC_COUNT;
}
}

Sample::Sample(Capabilities supported, uint32_t capturedAt) : supported(supported), capturedAt(capturedAt) {
  for (uint8_t i = 0; i < METRIC_COUNT; i++) values[i] = NAN;
}
void Sample::set(Metric metric, float value) {
  if ((uint8_t)metric < METRIC_COUNT && (supported & capability(metric))) values[(uint8_t)metric] = value;
}
float Sample::get(Metric metric) const {
  if ((uint8_t)metric >= METRIC_COUNT || !(supported & capability(metric))) return NAN;
  return values[(uint8_t)metric];
}

Capabilities Environment::attach(Slot slot, const void *source, Capabilities supported, const char *name) {
  if (!source || (uint8_t)slot >= (uint8_t)Slot::Count) return 0;
  Capabilities assigned = 0;
  for (uint8_t i = 0; i < METRIC_COUNT; i++) {
    if (!(supported & capability((Metric)i))) continue;
    Reading &channel = channels[(uint8_t)slot][i];
    if (channel.source && channel.source != source) continue;
    channel.source = source;
    channel.name = name;
    assigned |= capability((Metric)i);
  }
  return assigned;
}

Capabilities Environment::publish(Slot slot, const void *source, const Sample &sample) {
  if (!source || (uint8_t)slot >= (uint8_t)Slot::Count) return 0;
  Capabilities accepted = 0;
  for (uint8_t i = 0; i < METRIC_COUNT; i++) {
    const Metric metric = (Metric)i;
    Reading &channel = channels[(uint8_t)slot][i];
    if (!(sample.supported & capability(metric)) || channel.source != source) continue;
    const float next = validate(metric, sample.get(metric));
    channel.value = next;
    if (isfinite(next)) {
      channel.lastValidAt = sample.capturedAt;
      channel.received = true;
    }
    accepted |= capability(metric);
  }
  return accepted;
}

const Reading *Environment::reading(Slot slot, Metric metric) const {
  return valid(slot, metric) ? &channels[(uint8_t)slot][(uint8_t)metric] : nullptr;
}
bool Environment::has(Slot slot, Metric metric) const {
  const Reading *channel = reading(slot, metric);
  return channel && channel->source;
}
const char *Environment::sourceName(Slot slot, Metric metric) const {
  const Reading *channel = reading(slot, metric);
  return channel && channel->name ? channel->name : "None";
}
float Environment::value(Slot slot, Metric metric, uint32_t now, uint32_t maxAge) const {
  const Reading *channel = reading(slot, metric);
  if (!channel || !channel->source || !channel->received ||
      (maxAge && (uint32_t)(now - channel->lastValidAt) >= maxAge)) return NAN;
  return channel->value;
}
float Environment::age(Slot slot, Metric metric, uint32_t now) const {
  const Reading *channel = reading(slot, metric);
  if (!channel || !channel->received) return -1.0F;
  return (uint32_t)(now - channel->lastValidAt) / 1000.0F;
}
float Environment::age(Slot slot, uint32_t now) const {
  float newest = -1.0F;
  for (uint8_t i = 0; i < METRIC_COUNT; i++) {
    float sampleAge = age(slot, (Metric)i, now);
    if (sampleAge >= 0 && (newest < 0 || sampleAge < newest)) newest = sampleAge;
  }
  return newest;
}
const char *Environment::unit(Metric metric) {
  switch (metric) {
    case Metric::Temperature: case Metric::SkyTemperature: return "deg C";
    case Metric::Pressure: return "hPa";
    case Metric::Humidity: return "%";
    case Metric::WindSpeed: return "km/h";
    case Metric::Rain: return "1=wet,2=warning,3=dry";
    case Metric::SkyQuality: return "mag/arcsec^2";
    default: return "";
  }
}

Environment environment;
Environment &readings = environment;

float Environment::getValue(Metric metric, Slot slot) const {
  const Reading *channel = reading(slot, metric);
  if (!channel) return NAN;
  const uint32_t maxAge = channel->source == this ? externalMaxAgeMs[(uint8_t)slot] : maxAgeMs[(uint8_t)slot];
  return value(slot, metric, millis(), maxAge);
}
bool Environment::setValue(Metric metric, float next, Slot slot) {
  const Reading *channel = reading(slot, metric);
  if (!channel || (channel->source && channel->source != this) || !isfinite(validate(metric, next))) return false;
  const Capabilities supported = capability(metric);
  attach(slot, this, supported, "External environment");
  Sample sample(supported, millis());
  sample.set(metric, next);
  return publish(slot, this, sample) == supported;
}
float Environment::getPressureSeaLevel(float altitude, Slot slot) const {
  return getValue(Metric::Pressure, slot) / powf(1.0F - altitude / 44330.0F, 5.255F);
}

float Environment::validate(Metric metric, float value) {
  if (!isfinite(value)) return NAN;
  switch (metric) {
    case Metric::Temperature: return value >= -60 && value <= 60 ? value : NAN;
    case Metric::SkyTemperature: return value >= -100 && value <= 100 ? value : NAN;
    case Metric::Pressure: return value >= 100 && value <= 1100 ? value : NAN;
    case Metric::Humidity: return value < 0 ? NAN : value > 100 ? 100.0F : value;
    case Metric::WindSpeed: return value >= 0 && value <= 250 ? value : NAN;
    case Metric::Rain: return value == 1 || value == 2 || value == 3 ? value : NAN;
    case Metric::SkyQuality: return value;
    default: return NAN;
  }
}
} }
