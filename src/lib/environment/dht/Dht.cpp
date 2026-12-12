#include "Dht.h"
namespace onstep { namespace environment {
bool Dht::begin(uint8_t selectedModel) {
  phase = Idle;
  model = selectedModel == DHT11 || selectedModel == DHT21 || selectedModel == DHT22 ? selectedModel : 0;
  return model != 0;
}
bool Dht::start(uint32_t nowMicros) {
  if (!model || pending() || phase == Complete) return false;
  bits = 0;
  for (uint8_t i = 0; i < 5; i++) frame[i] = 0;
  startedAt = edgeAt = nowMicros;
  phase = AwaitResponse;
  return true;
}
void IRAM_ATTR Dht::edge(bool high, uint32_t atMicros) {
  if (!pending()) return;
  const uint32_t width = atMicros - edgeAt;
  if (atMicros - startedAt >= 10000UL) { phase = Failed; return; }
  if (phase == AwaitResponse) {
    if (high) return; // host releasing the low start pulse
    if (atMicros - startedAt > 250UL) { phase = Failed; return; }
    phase = ResponseLow;
  } else if (phase == ResponseLow) {
    if (!high || width < 50 || width > 120) { phase = Failed; return; }
    phase = ResponseHigh;
  } else if (phase == ResponseHigh) {
    if (high || width < 50 || width > 120) { phase = Failed; return; }
    phase = DataLow;
  } else if (phase == DataLow) {
    if (!high || width < 25 || width > 90) { phase = Failed; return; }
    phase = DataHigh;
  } else if (phase == DataHigh) {
    if (high || !((width >= 15 && width <= 40) || (width >= 55 && width <= 100))) { phase = Failed; return; }
    const uint8_t byte = bits >> 3;
    frame[byte] = (uint8_t)((frame[byte] << 1) | (width >= 55));
    bits++;
    if (bits == 40) { completedAt = atMicros; phase = Complete; }
    else phase = DataLow;
  }
  edgeAt = atMicros;
}
Dht::Result Dht::finish(Sample &sample, uint32_t nowMicros, uint32_t nowMillis) {
  sample = Sample(capabilities(), nowMillis);
  if (pending() && nowMicros - startedAt < 10000UL) return Result::Pending;
  if (phase != Complete || nowMicros - startedAt >= 20000000UL) { phase = Idle; return Result::Failed; }
  const uint8_t a = frame[0], b = frame[1], c = frame[2], d = frame[3], sum = frame[4];
  const uint32_t capturedMicros = completedAt;
  phase = Idle;
  if ((uint8_t)(a + b + c + d) != sum) return Result::Failed;
  float temperature, humidity;
  if (model == DHT11) {
    humidity = a + b*0.1F;
    temperature = c + (d & 0x7F)*0.1F;
    if (d & 0x80) temperature = -temperature;
  } else {
    humidity = (((uint16_t)a << 8) | b)*0.1F;
    temperature = (((uint16_t)(c & 0x7F) << 8) | d)*0.1F;
    if (c & 0x80) temperature = -temperature;
  }
  // A plausible independent metric remains usable if its companion is invalid.
  if (humidity >= 0 && humidity <= 100) sample.set(Metric::Humidity, humidity);
  if (temperature >= (model == DHT11 ? -20 : -40) && temperature <= (model == DHT11 ? 60 : 80)) sample.set(Metric::Temperature, temperature);
  sample.capturedAt = nowMillis - (uint32_t)(nowMicros - capturedMicros)/1000UL;
  return isfinite(sample.get(Metric::Temperature)) || isfinite(sample.get(Metric::Humidity)) ? Result::Ready : Result::Failed;
}
} }
