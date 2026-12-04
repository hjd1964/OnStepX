// -----------------------------------------------------------------------------------
// Time/Location source Teensy internal RTC support
#pragma once

#include "../TlsBase.h"

#if defined(TIME_LOCATION_SOURCE) && TIME_LOCATION_SOURCE == TEENSY || \
    (defined(TIME_LOCATION_SOURCE_FALLBACK) && TIME_LOCATION_SOURCE_FALLBACK == TEENSY)

#ifndef TLS_CLOCK_SKEW
  #define TLS_CLOCK_SKEW 0.000139 // in hours, about 0.5 seconds ahead when setting time
#endif

class TlsTeensy : public TimeLocationSource {
  public:
    // initialize from the internal RTC's saved time
    bool init();

    // set the RTC's time
    void set(JulianDate ut1);
    void set(int year, int month, int day, int hour, int minute, int second);
    
    // get the RTC's time
    bool get(JulianDate &ut1);

    // not used, date/time is stored as UT1
    double DUT1 = 0.0L;

  private:
};

#endif
