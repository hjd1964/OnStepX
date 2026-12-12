// -----------------------------------------------------------------------------------
// Pulse Per Second precision timer skew

#include "PPS.h"

#if defined(TIME_LOCATION_PPS_SENSE) && (TIME_LOCATION_PPS_SENSE) != OFF

#include "../tasks/OnTask.h"

void IRAM_ATTR ppsIsr() {
  unsigned long t = micros();
  unsigned long oneSecond = t - pps.lastMicros;
  if (oneSecond > 1000000UL - PPS_WINDOW_MICROS && oneSecond < 1000000UL + PPS_WINDOW_MICROS) {
    pps.averageSubMicros = (pps.averageSubMicros*(PPS_SECS_TO_AVERAGE - 1) + (oneSecond*16))/PPS_SECS_TO_AVERAGE;
    pps.synced = true;
    tasks.setPeriodRatioSubMicros((long)pps.averageSubMicros + pps.averageSubMicrosSkew);
  } else {
    pps.synced = false;
    pps.syncGeneration++;
    tasks.setPeriodRatioSubMicros(16000000UL);
  }
  pps.lastMicros = t;
  pps.pulseSequence++;
}

void Pps::init() {
  VLF("MSG: PPS, attaching ISR to sense input");
  pinMode(PPS_SENSE_PIN, INPUT_PULLUP);
  #if (TIME_LOCATION_PPS_SENSE) == HIGH
    attachInterrupt(digitalPinToInterrupt(PPS_SENSE_PIN), ppsIsr, RISING);
  #elif (TIME_LOCATION_PPS_SENSE) == LOW
    attachInterrupt(digitalPinToInterrupt(PPS_SENSE_PIN), ppsIsr, FALLING);
  #elif (TIME_LOCATION_PPS_SENSE) == BOTH
    attachInterrupt(digitalPinToInterrupt(PPS_SENSE_PIN), ppsIsr, CHANGE);
  #endif
}

bool Pps::waitForWindow(unsigned long &elapsedMicros) {
  elapsedMicros = 0;
  if (!synced) return false;

  const unsigned long start = micros();
  while (synced && (unsigned long)(micros() - start) < 1000000UL) {
    unsigned long elapsed = micros() - lastMicros;
    if (elapsed >= 400000UL && elapsed <= 600000UL) {
      elapsedMicros = elapsed;
      return true;
    }
    Y;
  }
  return false;
}

bool Pps::getPulse(uint32_t &sequence, uint32_t &generation, unsigned long &edgeMicros) {
  noInterrupts();
  sequence = pulseSequence;
  generation = syncGeneration;
  edgeMicros = lastMicros;
  bool locked = synced;
  unsigned long now = micros();
  interrupts();
  return locked && (unsigned long)(now - edgeMicros) < 1000000UL + PPS_WINDOW_MICROS;
}

bool Pps::waitForNextPulse(uint32_t &sequence, uint32_t &generation, unsigned long &elapsedMicros) {
  elapsedMicros = 0;
  uint32_t firstSequence, firstGeneration;
  unsigned long edge;
  if (!getPulse(firstSequence, firstGeneration, edge)) return false;

  const unsigned long start = micros();
  while ((unsigned long)(micros() - start) < 1000000UL + PPS_WINDOW_MICROS) {
    if (!getPulse(sequence, generation, edge) || generation != firstGeneration) return false;
    if (sequence != firstSequence) {
      elapsedMicros = micros() - edge;
      return true;
    }
    // Allow higher-priority motion/control tasks to run while awaiting the edge.
    Y;
  }
  return false;
}

Pps pps;

#endif
