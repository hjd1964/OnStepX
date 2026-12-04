// -----------------------------------------------------------------------------------
// Time/Location source SD3031 RTC support
// uses the default I2C port in most cases; though HAL_WIRE can redirect to another port (as is done for the Teensy3.5/3.6)

#include "SD3031.h"

#if defined(TIME_LOCATION_SOURCE) && TIME_LOCATION_SOURCE == SD3031 || \
    (defined(TIME_LOCATION_SOURCE_FALLBACK) && TIME_LOCATION_SOURCE_FALLBACK == SD3031)

#ifdef TLS_TIMELIB
  #include <TimeLib.h> // https://github.com/PaulStoffregen/Time/archive/master.zip
#endif

#include <DFRobot_SD3031.h> // https://github.com/cdjq/DFRobot_SD3031
DFRobot_SD3031 rtcSD3031(&HAL_WIRE);

static bool validDateTime(int year, int month, int day, int hour, int minute, int second) {
  if (year < 2018 || year > 2099 || month < 1 || month > 12 || day < 1 ||
      hour < 0 || hour > 23 || minute < 0 || minute > 59 || second < 0 || second > 59) return false;

  const uint8_t daysInMonth[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  int maxDay = daysInMonth[month - 1];
  if (month == 2 && year % 4 == 0 && (year % 100 != 0 || year % 400 == 0)) maxDay++;
  return day <= maxDay;
}

bool TlsSd3031::init() {
  ready = false;
  HAL_WIRE.begin();
  HAL_WIRE_SET_CLOCK();

  bool error = rtcSD3031.begin();
  if (!error) {
    HAL_WIRE_SET_CLOCK();

    rtcSD3031.setHourSystem(rtcSD3031.e24hours);

    sTimeData_t dateTime = rtcSD3031.getRTCTime();
    if (validDateTime(dateTime.year, dateTime.month, dateTime.day, dateTime.hour, dateTime.minute, dateTime.second)) {
      #ifdef TLS_TIMELIB
        setTime(dateTime.hour, dateTime.minute, dateTime.second, dateTime.day, dateTime.month, dateTime.year);
      #endif
      ready = true;
    } else { DLF("WRN: tls.init(), SD3031 date/time invalid; set UTC time"); }
  } else { DLF("WRN: tls.init(), SD3031 (I2C 0x32) not found"); }
  #ifdef HAL_WIRE_RESET_AFTER_CONNECT
    HAL_WIRE.end();
    HAL_WIRE.begin();
    HAL_WIRE_SET_CLOCK();
  #endif
  return ready;
}

void TlsSd3031::set(JulianDate ut1) {
  ut1.hour += TLS_CLOCK_SKEW;
  GregorianDate greg = calendars.julianToGregorian(ut1);

  int h = floor(greg.hour);
  double m = (greg.hour - h)*60.0;
  double s = (m - floor(m))*60.0;

  set(greg.year, greg.month, greg.day, h, floor(m), floor(s));
}

void TlsSd3031::set(int year, int month, int day, int hour, int minute, int second) {
  if (!validDateTime(year, month, day, hour, minute, second)) return;

  rtcSD3031.setTime(year, month, day, hour, minute, second);
  sTimeData_t dateTime = rtcSD3031.getRTCTime();
  ready = validDateTime(dateTime.year, dateTime.month, dateTime.day, dateTime.hour, dateTime.minute, dateTime.second);
  #ifdef TLS_TIMELIB
    if (ready) setTime(dateTime.hour, dateTime.minute, dateTime.second, dateTime.day, dateTime.month, dateTime.year);
  #endif
}

bool TlsSd3031::get(JulianDate &ut1) {
  if (!ready) return false;

  sTimeData_t dateTime = rtcSD3031.getRTCTime();

  if (!validDateTime(dateTime.year, dateTime.month, dateTime.day, dateTime.hour, dateTime.minute, dateTime.second)) return false;

  GregorianDate greg;
  greg.year = dateTime.year; greg.month = dateTime.month; greg.day = dateTime.day;
  ut1 = calendars.gregorianToJulianDay(greg);
  ut1.hour = dateTime.hour + dateTime.minute/60.0 + dateTime.second/3600.0;

  return true;
}

void TlsSd3031::ppsEnable() {
  // frequency 0 (1Hz) on the SQW pin
  rtcSD3031.enableFrequency(rtcSD3031.eHz_1Second);
}

#endif
