// Shared indoor/outdoor sensor readings. Values use the units listed below.
#pragma once
#include <Arduino.h>
#include <math.h>

// Older ESP8266 cores expose this C math predicate only in std.
#if defined(ESP8266) && !defined(isfinite)
  #include <cmath>
  using std::isfinite;
#endif

namespace onstep { namespace environment {

enum class Slot : uint8_t { Outdoor, Indoor, Count };
enum class Metric : uint8_t {
  Temperature, Pressure, Humidity, SkyTemperature, WindSpeed, Rain, SkyQuality, Count
};
using Capabilities = uint16_t;
constexpr Capabilities capability(Metric metric) { return (Capabilities)(1U << (uint8_t)metric); }
constexpr uint8_t METRIC_COUNT = (uint8_t)Metric::Count;

// A driver's complete acquisition, including supported metrics that failed.
struct Sample {
  explicit Sample(Capabilities supported = 0, uint32_t capturedAt = 0);
  void set(Metric metric, float value);
  float get(Metric metric) const;
  Capabilities supported;
  uint32_t capturedAt; // Monotonic milliseconds, independent of GPS/NTP clock changes.
  private:
    float values[METRIC_COUNT];
};

struct Reading {
  float value = NAN;
  uint32_t lastValidAt = 0;
  bool received = false; // A valid sample at millis() == 0 is still a sample.
  const void *source = nullptr;
  const char *name = nullptr; // Static or caller-owned storage; never copied/allocated.
};

class Environment {
  public:
    void init();
    // Applies to every source in this slot, including setters. Zero disables expiry.
    void setMaxAge(Slot slot, uint32_t milliseconds) {
      if ((uint8_t)slot < (uint8_t)Slot::Count) {
        maxAgeMs[(uint8_t)slot] = milliseconds;
        externalMaxAgeMs[(uint8_t)slot] = milliseconds;
      }
    }
    // Override the lifetime of setter-supplied values after setMaxAge().
    void setExternalMaxAge(Slot slot, uint32_t milliseconds) {
      if ((uint8_t)slot < (uint8_t)Slot::Count) externalMaxAgeMs[(uint8_t)slot] = milliseconds;
    }
    float getValue(Metric metric, Slot slot = Slot::Outdoor) const;
    // Returns false if a physical source owns this metric, or the value is invalid.
    bool setValue(Metric metric, float value, Slot slot = Slot::Outdoor);
    float getTemperature() const { return getValue(Metric::Temperature); }
    float getPressure() const { return getValue(Metric::Pressure); }
    float getHumidity() const { return getValue(Metric::Humidity); }
    float getSkyTemperature() const { return getValue(Metric::SkyTemperature); }
    float getWindSpeed() const { return getValue(Metric::WindSpeed); }
    float getRain() const { return getValue(Metric::Rain); }
    float getSkyQuality() const { return getValue(Metric::SkyQuality); }
    float getThermostatTemperature() const { return getValue(Metric::Temperature, Slot::Indoor); }
    float getThermostatPressure() const { return getValue(Metric::Pressure, Slot::Indoor); }
    float getThermostatHumidity() const { return getValue(Metric::Humidity, Slot::Indoor); }
    bool setTemperature(float value) { return setValue(Metric::Temperature, value); }
    bool setPressure(float value) { return setValue(Metric::Pressure, value); }
    bool setHumidity(float value) { return setValue(Metric::Humidity, value); }
    bool setThermostatTemperature(float value) { return setValue(Metric::Temperature, value, Slot::Indoor); }
    bool setThermostatPressure(float value) { return setValue(Metric::Pressure, value, Slot::Indoor); }
    bool setThermostatHumidity(float value) { return setValue(Metric::Humidity, value, Slot::Indoor); }
    float getPressureSeaLevel(float altitude, Slot slot = Slot::Outdoor) const;
    // First registered source owns a metric. Re-registering that source is safe.
    // Returns the subset assigned, so complementary drivers can fill empty metrics.
    Capabilities attach(Slot slot, const void *source, Capabilities supported, const char *name);
    Capabilities publish(Slot slot, const void *source, const Sample &sample);
    bool has(Slot slot, Metric metric) const;
    const char *sourceName(Slot slot, Metric metric) const;
    const Reading *reading(Slot slot, Metric metric) const;
    // maxAge == 0 disables expiry; failed samples invalidate values immediately.
    float value(Slot slot, Metric metric, uint32_t now, uint32_t maxAge) const;
    float age(Slot slot, Metric metric, uint32_t now) const; // seconds, -1 if never valid
    float age(Slot slot, uint32_t now) const; // newest valid sample timestamp in this slot
    static const char *unit(Metric metric);
    static float validate(Metric metric, float value);

  private:
    Reading channels[(uint8_t)Slot::Count][METRIC_COUNT];
    uint32_t maxAgeMs[(uint8_t)Slot::Count] = {120000UL, 120000UL};
    uint32_t externalMaxAgeMs[(uint8_t)Slot::Count] = {120000UL, 120000UL};
    bool initialized = false;
};

extern Environment environment;
// Internal source/driver access shares the same object, without another cache.
extern Environment &readings;

} }
