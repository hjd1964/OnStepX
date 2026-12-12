// Native DHT11/DHT21/DHT22 outdoor adapter.
#pragma once
#include "../../../../Common.h"
#include "../../Selection.h"
#if WEATHER_SENSOR_TH_DHT != OFF
class Dhtw {
  public:
    bool init();
    void poll();
};
extern Dhtw dhtw;
#endif
