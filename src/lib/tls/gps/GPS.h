// -----------------------------------------------------------------------------------
// Time/Location source GPS support
// uses the specified serial port
#pragma once

#include "../TlsBase.h"

#if defined(TIME_LOCATION_SOURCE) && TIME_LOCATION_SOURCE == GPS

#ifndef GPS_TIMEOUT_MINUTES
  #define GPS_TIMEOUT_MINUTES 10 // wait up to 10 minutes to get lock, use 0 to disable timeout
#endif
#ifndef GPS_MIN_WAIT_MINUTES
  #define GPS_MIN_WAIT_MINUTES 2 // minimum wait for stabilization in minutes, use 0 to disable
#endif

class TlsGPS : public TimeLocationSource {
  public:
    // initialize the serial receiver and GPS acquisition task
    bool init();

    // cancel acquisition, close the serial receiver, and discard readiness
    void stop() override;

    // set the RTC's time
    void set(JulianDate ut1);
    void set(int year, int month, int day, int hour, int minute, int second);

    // get the RTC's time
    bool get(JulianDate &ut1);

    // get the location
    void getSite(double &latitude, double &longitude, float &elevation);

    // update from GPS
    void poll();

  private:
    bool encode(char c);
    void stopLink();

    #if defined(TIME_LOCATION_PPS_SENSE) && TIME_LOCATION_PPS_SENSE != OFF
      // NMEA UTC labels the current pulse; the following pulse advances it by one second.
      JulianDate ppsUtc;
      uint32_t ppsSecondsOfDay = 0;
      uint32_t ppsSequence = 0, ppsGeneration = 0;
      uint32_t settlingGeneration = 0;
      uint32_t sentenceSequence = 0, sentenceGeneration = 0;
      bool ppsSampleValid = false, sentencePulseValid = false;
    #endif

    // validate wait time
    bool waitIsValid();

    // validate time
    bool timeIsValid();

    // validate site
    bool siteIsValid();

    unsigned long startTime = 0;
    bool waitStarted = false;

    bool active = false;
    bool activeLink = false;
};

#endif
