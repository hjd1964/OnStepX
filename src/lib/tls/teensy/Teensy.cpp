// -----------------------------------------------------------------------------------
// Time/Location source Teensy internal RTC support

#include "Teensy.h"

#if defined(TIME_LOCATION_SOURCE) && TIME_LOCATION_SOURCE == TEENSY || \
    (defined(TIME_LOCATION_SOURCE_FALLBACK) && TIME_LOCATION_SOURCE_FALLBACK == TEENSY)

#include <TimeLib.h> // https://github.com/PaulStoffregen/Time/archive/master.zip

static constexpr time_t earliestTime = 1640995200UL; // January 1, 2022 UTC

bool TlsTeensy::init() {
  ready = false;
  time_t rtcTime = Teensy3Clock.get();
  if (rtcTime < earliestTime) {
    DLF("WRN: tls.init(), Teensy RTC date/time invalid; set UTC time");
    return false;
  }
  setTime(rtcTime);
  ready = true;
  return ready;
}

void TlsTeensy::set(JulianDate ut1) {
  ut1.hour += TLS_CLOCK_SKEW;
  GregorianDate greg = calendars.julianToGregorian(ut1);

  int h = floor(greg.hour);
  double m = (greg.hour - h)*60.0;
  double s = (m - floor(m))*60.0;

  set(greg.year, greg.month, greg.day, h, floor(m), floor(s));
}

void TlsTeensy::set(int year, int month, int day, int hour, int minute, int second) {
  setTime(hour, minute, second, day, month, year);
  unsigned long TeensyTime = now();              // get time in epoch
  Teensy3Clock.set(TeensyTime);                  // set Teensy time
  ready = true;
}

bool TlsTeensy::get(JulianDate &ut1) {
  if (!ready) return false;
  
  const time_t TeensyTime = Teensy3Clock.get(); // get one timestamp from Teensy RTC
  if (TeensyTime < earliestTime) return false;
  setTime(TeensyTime);                           // set system time

  if (year(TeensyTime) >= 2022 && year(TeensyTime) <= 3000 && month(TeensyTime) >= 1 && month(TeensyTime) <= 12 && day(TeensyTime) >= 1 && day(TeensyTime) <= 31 &&
      hour(TeensyTime) <= 23 && minute(TeensyTime) <= 59 && second(TeensyTime) <= 59) {
    GregorianDate greg; greg.year = year(TeensyTime); greg.month = month(TeensyTime); greg.day = day(TeensyTime);
    ut1 = calendars.gregorianToJulianDay(greg);
    ut1.hour = hour(TeensyTime) + minute(TeensyTime)/60.0 + second(TeensyTime)/3600.0;
  } else return false;

  return true;
}

#endif
