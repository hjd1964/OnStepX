#include "DhtGpio.h"
namespace onstep { namespace environment {
bool DhtGpio::begin(int selectedPin, uint8_t selectedModel) {
  if (capturing && interrupt != NOT_AN_INTERRUPT) detachInterrupt(interrupt);
  capturing = false;
  pin = -1;
  // Discard the previous frame even when the new pin or wait function is invalid.
  if (!decoder.begin(selectedModel) || selectedPin < 0 || !wait) return false;
  pin = selectedPin;
  model = selectedModel;
  interrupt = edgeCallback ? digitalPinToInterrupt(pin) : NOT_AN_INTERRUPT;
  pinMode(pin, INPUT_PULLUP);
  return true;
}
bool DhtGpio::start() {
  if (pin < 0 || capturing) return false;
  digitalWrite(pin, LOW);
  pinMode(pin, OUTPUT);
  const uint32_t heldAt = (uint32_t)micros();
  wait(model == DHT11 ? 20 : 2);
  const uint32_t heldFor = (uint32_t)micros() - heldAt;
  if (heldFor < (model == DHT11 ? 18000UL : 800UL) || heldFor > (model == DHT11 ? 30000UL : 20000UL)) {
    pinMode(pin, INPUT_PULLUP);
    return false;
  }
  releasedAt = (uint32_t)micros();
  if (!decoder.start(releasedAt)) { pinMode(pin, INPUT_PULLUP); return false; }
  capturing = true;
  if (interrupt != NOT_AN_INTERRUPT) attachInterrupt(interrupt, edgeCallback, CHANGE);
  pinMode(pin, INPUT_PULLUP); // release the bus; never drive it high against the sensor
  if (interrupt == NOT_AN_INTERRUPT) {
    // Some Sense pins have no edge interrupt. Keep interrupts enabled while
    // receiving their short frame; invalid or missed pulses fail the checksum.
    bool previous = digitalRead(pin) != LOW;
    uint32_t iterations = 0;
    while (decoder.pending() && (uint32_t)((uint32_t)micros() - releasedAt) < 10000UL && iterations++ < 100000UL) {
      const uint32_t at = (uint32_t)micros();
      const bool high = digitalRead(pin) != LOW;
      if (high != previous) { decoder.edge(high, at); previous = high; }
    }
  }
  return true;
}
void IRAM_ATTR DhtGpio::edge() {
  if (!capturing || !decoder.pending()) return;
  const uint32_t at = (uint32_t)micros();
  decoder.edge(digitalRead(pin) != LOW, at);
}
Dht::Result DhtGpio::poll(Sample &sample) {
  const uint32_t now = (uint32_t)micros();
  if (capturing && decoder.pending() && now - releasedAt < 10000UL) {
    sample = Sample(Dht::capabilities(), (uint32_t)millis());
    return Dht::Result::Pending;
  }
  if (capturing && interrupt != NOT_AN_INTERRUPT) detachInterrupt(interrupt);
  capturing = false;
  // The final edge may have arrived after the initial time check. Timestamp
  // after detaching so the completed frame cannot appear to be in the future.
  const uint32_t finishedAt = (uint32_t)micros();
  return decoder.finish(sample, finishedAt, (uint32_t)millis());
}
} }
