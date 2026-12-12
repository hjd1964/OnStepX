// Native DHT indoor source, with one checked frame for both metrics.
#include "ThDht.h"
#if THERMOSTAT_SENSOR_TH_DHT != OFF
#include "../../Inputs.h"
#include "../../dht/DhtSource.h"
void IRAM_ATTR dhtIndoorEdge();
static onstep::environment::DhtSource dhtIndoor(onstep::environment::Slot::Indoor, dhtIndoorEdge);
void IRAM_ATTR dhtIndoorEdge() { dhtIndoor.edge(); }
void thermostatDhtWrapper() { dhtt.poll(); }
bool Dhtt::init() {
  return dhtIndoor.begin(onstep::environment::senseInputPin(THERMOSTAT_SENSOR_TH_DHT), THERMOSTAT_SENSOR_TH_DHT_TYPE,
    WEATHER_SENSOR_SAMPLE_PERIOD, thermostatDhtWrapper, "thsDht");
}
void Dhtt::poll() { dhtIndoor.poll(); }
Dhtt dhtt;
#endif
