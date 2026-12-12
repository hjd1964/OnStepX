// Native DHT outdoor source, with one checked frame for both metrics.
#include "ThDht.h"
#if WEATHER_SENSOR_TH_DHT != OFF
#include "../../Inputs.h"
#include "../../dht/DhtSource.h"
void IRAM_ATTR dhtOutdoorEdge();
static onstep::environment::DhtSource dhtOutdoor(onstep::environment::Slot::Outdoor, dhtOutdoorEdge);
void IRAM_ATTR dhtOutdoorEdge() { dhtOutdoor.edge(); }
void dhtWrapper() { dhtw.poll(); }
bool Dhtw::init() {
  return dhtOutdoor.begin(onstep::environment::senseInputPin(WEATHER_SENSOR_TH_DHT), WEATHER_SENSOR_TH_DHT_TYPE,
    WEATHER_SENSOR_SAMPLE_PERIOD, dhtWrapper, "weaDht");
}
void Dhtw::poll() { dhtOutdoor.poll(); }
Dhtw dhtw;
#endif
