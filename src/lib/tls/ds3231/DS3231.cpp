// -----------------------------------------------------------------------------------
// Time/Location source DS3231 RTC support
// uses the default I2C port in most cases; though HAL_WIRE can redirect to another port (as is done for the Teensy3.5/3.6)

#include "DS3231.h"

#if (defined(TIME_LOCATION_SOURCE) && TIME_LOCATION_SOURCE == DS3231) || \
    (defined(TIME_LOCATION_SOURCE_FALLBACK) && TIME_LOCATION_SOURCE_FALLBACK == DS3231)

#ifdef TLS_TIMELIB
  #include <TimeLib.h> // https://github.com/PaulStoffregen/Time/archive/master.zip
#endif

#include "Ds3231Rtc.h"
static onstep::rtc::Ds3231Rtc rtcDS3231(HAL_WIRE);

#include "../PPS.h"

bool TlsDs3231::init() {
  ready = false;
  HAL_WIRE.begin();
  HAL_WIRE_SET_CLOCK();

  if (rtcDS3231.begin()) {
    #if TIME_LOCATION_SOURCE == DS3231
      ppsEnable();
    #endif
    onstep::rtc::DateTime now;
    if (rtcDS3231.readDateTime(now) && now.year >= 2018) {
      #ifdef TLS_TIMELIB
        setTime(now.hour, now.minute, now.second, now.day, now.month, now.year);
      #endif
      ready = true;
    } else { DLF("WRN: tls.init(), DS3231 date/time invalid; set UTC time"); }
  } else { DLF("WRN: tls.init(), DS3231 (I2C 0x68) not found or oscillator setup failed"); }
  #ifdef HAL_WIRE_RESET_AFTER_CONNECT
    HAL_WIRE.end();
    HAL_WIRE.begin();
    HAL_WIRE_SET_CLOCK();
  #endif
  return ready;
}

void TlsDs3231::set(JulianDate ut1) {
  ut1.hour += TLS_CLOCK_SKEW;
  GregorianDate greg = calendars.julianToGregorian(ut1);

  int h = floor(greg.hour);
  double m = (greg.hour - h)*60.0;
  double s = (m - floor(m))*60.0;

  set(greg.year, greg.month, greg.day, h, floor(m), floor(s));
}

void TlsDs3231::set(int year, int month, int day, int hour, int minute, int second) {
  const onstep::rtc::DateTime updateTime = {year, month, day, hour, minute, second};
  onstep::rtc::DateTime confirmed;
  ready = updateTime.year >= 2018 && rtcDS3231.writeDateTime(updateTime) &&
          rtcDS3231.readDateTime(confirmed);
  #ifdef TLS_TIMELIB
    if (ready) setTime(confirmed.hour, confirmed.minute, confirmed.second,
                       confirmed.day, confirmed.month, confirmed.year);
  #endif
}

bool TlsDs3231::get(JulianDate &ut1) {
  if (!ready) return false;

  unsigned long t = 0;
  #if defined(TIME_LOCATION_PPS_SENSE) && (TIME_LOCATION_PPS_SENSE) != OFF
    pps.waitForWindow(t);
    const uint8_t attempts = 2;
  #else
    const uint8_t attempts = 1;
  #endif

  onstep::rtc::DateTime now;
  for (uint8_t attempt = 0; attempt < attempts; attempt++) {
    #if defined(TIME_LOCATION_PPS_SENSE) && (TIME_LOCATION_PPS_SENSE) != OFF
      uint32_t sequence, generation;
      unsigned long edge;
      const bool havePulse = pps.getPulse(sequence, generation, edge);
    #endif
    // A later oscillator stop invalidates even a plausible saved date.
    if (!rtcDS3231.readDateTime(now) || now.year < 2018) return false;
    #if defined(TIME_LOCATION_PPS_SENSE) && (TIME_LOCATION_PPS_SENSE) != OFF
      uint32_t nextSequence, nextGeneration;
      unsigned long nextEdge;
      t = 0; // Use whole seconds if pulse association is unavailable.
      if (havePulse && pps.getPulse(nextSequence, nextGeneration, nextEdge) && generation == nextGeneration) {
        if (sequence == nextSequence) {
          // Include the I2C read time, using the pulse that brackets the snapshot.
          const unsigned long elapsed = micros() - nextEdge;
          if (elapsed < 1000000UL) { t = elapsed; break; }
        }
        // A pulse crossed the transfer. Read a fresh date/time rather than attach
        // a fraction to an ambiguous second; retry at most once.
        if (attempt + 1 < attempts) continue;
      }
    #endif
    break;
  }

  GregorianDate greg;
  greg.year = now.year;
  greg.month = now.month;
  greg.day = now.day;
  greg.hour = now.hour + now.minute/60.0 + (now.second + t/1000000.0)/3600.0;
  ut1 = calendars.gregorianToJulian(greg);
  return true;
}

void TlsDs3231::ppsEnable() {
  if (!rtcDS3231.enableOneHertz()) DLF("WRN: tls.ppsEnable(), DS3231 1Hz setup failed");
}

#endif
