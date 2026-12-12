// Weather calculations using the shared environment measurements.
#pragma once
#include "../../Common.h"
#include "../../lib/environment/Environment.h"

class Weather {
  public:
    bool init();
    void poll();
    float getTemperature();
    bool setTemperature(float value);
    float getPressure();
    bool setPressure(float value);
    float getHumidity();
    bool setHumidity(float value);
    float getDewPoint();
  private:
    bool active = false;
    bool sampled = false;
    uint32_t lastSampleAt = 0;
    float averageTemperature = NAN;
};
extern Weather weather;
