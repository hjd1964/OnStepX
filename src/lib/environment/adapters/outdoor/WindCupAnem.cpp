// -----------------------------------------------------------------------------------------------------------------
// gets windspeed in kph
// this is for a cup anemometer where each rotation causes switch (or hall effect) open/close event(s)
// counts the configured rising or falling edges to calculate wind speed

#include "WindCupAnem.h"
#include "../../Source.h"

#if defined(WEATHER_SENSOR_WIND_CUP) && WEATHER_SENSOR_WIND_CUP != OFF

#include "../../Inputs.h"
using onstep::environment::Metric;
static onstep::environment::Source sourceWindCupAnemOutdoor(onstep::environment::Slot::Outdoor, (onstep::environment::Capabilities)(onstep::environment::capability(Metric::WindSpeed)), "Generic Cup Anemometer on Digital Input");

#include "../../../tasks/OnTask.h"

static volatile uint32_t cupPulseCount = 0;
#if defined(WEATHER_SENSOR_WIND_CUP_DB) && WEATHER_SENSOR_WIND_CUP_DB != OFF
  static uint32_t cupLastPulseAt = 0;
  static bool cupSeenPulse = false;
#endif

void IRAM_ATTR cupAnemISR() {
  #if defined(WEATHER_SENSOR_WIND_CUP_DB) && WEATHER_SENSOR_WIND_CUP_DB != OFF
    const uint32_t now = (uint32_t)millis();
    if (cupSeenPulse && (uint32_t)(now - cupLastPulseAt) <= WEATHER_SENSOR_WIND_CUP_DB) return;
    cupLastPulseAt = now;
    cupSeenPulse = true;
  #endif
  cupPulseCount++;
}

void cupAnemWrapper() { cupAnem.poll(); }

// setup anemometer
bool CupAnem::init() {
  if (active) return true;
  if (!sourceWindCupAnemOutdoor.available()) return false;
  if (WEATHER_SENSOR_WIND_EDGE != FALLING && WEATHER_SENSOR_WIND_EDGE != RISING) return false;

  int pin = onstep::environment::senseInputPin(WEATHER_SENSOR_WIND_CUP);
  if (pin < 0) {
    DLF("WRN: CupAnem, configured Sense pin is unavailable");
    return false;
  }
  const int interrupt = digitalPinToInterrupt(pin);
  if (interrupt == NOT_AN_INTERRUPT) {
    DLF("WRN: CupAnem, configured Sense pin does not support interrupts");
    return false;
  }
  const int initState = onstep::environment::senseInputInit(WEATHER_SENSOR_WIND_CUP);
  if (initState != INPUT && initState != INPUT_PULLUP
      #ifdef INPUT_PULLDOWN
        && initState != INPUT_PULLDOWN
      #endif
      ) {
    DLF("WRN: CupAnem, configured Sense input mode is invalid");
    return false;
  }

  VF("MSG: CupAnem, start monitor task (default rate priority 7)... ");
  if (tasks.add(WEATHER_SENSOR_SAMPLE_PERIOD, 0, true, 7, cupAnemWrapper, "weaCup")) {
    VLF("success");
    cupPulseCount = 0;
    previousPulseCount = 0;
    checkTime = (uint32_t)millis();
    #if defined(WEATHER_SENSOR_WIND_CUP_DB) && WEATHER_SENSOR_WIND_CUP_DB != OFF
      cupSeenPulse = false;
    #endif
    // The shared driver cannot assume the application has prepared this pin.
    pinMode(pin, initState);
    if (WEATHER_SENSOR_WIND_EDGE == FALLING) {
      attachInterrupt(interrupt, cupAnemISR, FALLING);
    } else if (WEATHER_SENSOR_WIND_EDGE == RISING) {
      attachInterrupt(interrupt, cupAnemISR, RISING);
    }
    sourceWindCupAnemOutdoor.attach();
    active = true;
  } else { VLF("FAILED!"); DLF("ERR: CupAnem, monitor task failed"); }

  return active;
}

// update
void CupAnem::poll() {
  if (!active) return;
  // Only snapshot the ISR counter. Never clear it while pulses are arriving.
  cli();
  const uint32_t pulseCount = cupPulseCount;
  const uint32_t now = (uint32_t)millis();
  sei();
  const uint32_t timeElapsed = now - checkTime;
  if (!timeElapsed) return; // retain these pulses for a nonzero measurement window
  const uint32_t pulseCountThisElapsed = pulseCount - previousPulseCount;
  previousPulseCount = pulseCount;
  checkTime = now;
  // convert pulses per sample period to PPM
  const float PPM = pulseCountThisElapsed*(60000.0F/(float)timeElapsed);
  const float sampleWindSpeed = WEATHER_SENSOR_WIND_CUP2KPH(PPM);
  sourceWindCupAnemOutdoor.publish(Metric::WindSpeed, sampleWindSpeed, now);
}

CupAnem cupAnem;

#endif
