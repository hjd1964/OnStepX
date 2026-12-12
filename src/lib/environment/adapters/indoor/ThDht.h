// Native DHT11/DHT21/DHT22 indoor adapter.
#pragma once
#include "../../../../Common.h"
#include "../../Selection.h"
#if THERMOSTAT_SENSOR_TH_DHT != OFF
class Dhtt {
  public:
    bool init();
    void poll();
};
extern Dhtt dhtt;
#endif
