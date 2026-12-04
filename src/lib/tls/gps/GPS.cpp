// -----------------------------------------------------------------------------------
// Time/Location source GPS support
// uses the specified serial port

#include "GPS.h"

#if defined(TIME_LOCATION_SOURCE) && TIME_LOCATION_SOURCE == GPS

#ifdef TLS_TIMELIB
  #include <TimeLib.h> // https://github.com/PaulStoffregen/Time/archive/master.zip
#endif

#ifndef SERIAL_GPS
  #error "SERIAL_GPS must be set to the serial port object if TIME_LOCATION_SOURCE GPS is used"
#endif

#ifndef SERIAL_GPS_BAUD
  #error "SERIAL_GPS_BAUD must be set to the baud rate if TIME_LOCATION_SOURCE GPS is used"
#endif

#if SERIAL_GPS == SoftSerial || SERIAL_GPS == HardSerial
  #ifndef SERIAL_GPS_RX
    #error "SERIAL_GPS_RX must be set to the serial port RX pin if SoftSerial or HardSerial is used"
  #endif
  #ifndef SERIAL_GPS_TX
    #error "SERIAL_GPS_TX must be set to the serial port TX pin if SoftSerial or HardSerial is used"
  #endif
#endif

#include "../PPS.h"
#include "../../tasks/OnTask.h"

#include <TinyGPSPlus.h> // https://github.com/mikalhart/TinyGPSPlus/releases
TinyGPSPlus gps;

// provide for using software serial
#if SERIAL_GPS == SoftSerial
  #include <SoftwareSerial.h>
  #undef SERIAL_GPS
  SoftwareSerial SWSerialGPS(SERIAL_GPS_RX, SERIAL_GPS_TX);
  #define SERIAL_GPS SWSerialGPS
  #define SERIAL_GPS_RXTX_SET
#endif

// provide for using hardware serial
#if SERIAL_GPS == HardSerial
  #include <HardwareSerial.h>
  #undef SERIAL_GPS
  HardwareSerial HWSerialGPS(SERIAL_GPS_RX, SERIAL_GPS_TX);
  #define SERIAL_GPS HWSerialGPS
  #define SERIAL_GPS_RXTX_SET
#endif

TlsGPS *tlsGps;

void gpsPoll() {
  #if (TIME_LOCATION_PPS_SENSE) != OFF
    if (pps.synced) {
  #endif

  if (!tlsGps->isReady()) tlsGps->poll();

  #if (TIME_LOCATION_PPS_SENSE) != OFF
    }
  #endif
}

// initialize
bool TlsGPS::init() {
  // The parser and serial receiver are shared; replace any previous acquisition monitor.
  uint8_t oldHandle;
  while ((oldHandle = tasks.getHandleByName("gpsPoll"))) tasks.remove(oldHandle);
  tlsGps = this;
  stopLink();
  active = false;
  ready = false;
  startTime = 0;
  #if defined(TIME_LOCATION_PPS_SENSE) && TIME_LOCATION_PPS_SENSE != OFF
    ppsSampleValid = false;
    sentencePulseValid = false;
  #endif
  gps = TinyGPSPlus();

  #if defined(SERIAL_GPS_RX) && defined(SERIAL_GPS_TX) && !defined(SERIAL_GPS_RXTX_SET)
    SERIAL_GPS.begin(SERIAL_GPS_BAUD, SERIAL_8N1, SERIAL_GPS_RX, SERIAL_GPS_TX);
  #else
    SERIAL_GPS.begin(SERIAL_GPS_BAUD);
  #endif
  activeLink = true;

  // check to see if the GPS is present
  tasks.yield(1000);
  if (!SERIAL_GPS.available()) {
    DLF("WRN: TLS, GPS serial RX interface is quiet!");
    stopLink();
    return false;
  } else {
    unsigned long timeout = millis() + 1000U;
    while (SERIAL_GPS.available() > 0) {
      if (encode(SERIAL_GPS.read())) break;
      if ((long)(millis() - timeout) > 0) {
        DLF("WRN: TLS, GPS serial RX interface no NMEA sentences detected!");
        stopLink();
        return false;
      }
      Y;
    }
  }

  VF("MSG: TLS, GPS start monitor task (rate 10ms priority 7)... ");
  if (tasks.add(10, 0, true, 7, gpsPoll, "gpsPoll")) { VLF("success"); active = true; } else { VLF("FAILED!"); }
  if (!active) stopLink();

  return active;
}

void TlsGPS::set(JulianDate ut1) {
  ut1 = ut1;
}

void TlsGPS::set(int year, int month, int day, int hour, int minute, int second) {
  #ifdef TLS_TIMELIB
    setTime(hour, minute, second, day, month, year);
  #else
    (void)year; (void)month; (void)day; (void)hour; (void)minute; (void)second;
  #endif
}

bool TlsGPS::get(JulianDate &ut1) {
  if (!ready) return false;

  // get the date/time right now if the serial link is active
  bool sentence = true;
  if (activeLink) {
    sentence = SERIAL_GPS.available() == 0;
    while (SERIAL_GPS.available() > 0) {
      // Keep a complete sentence even if CR/LF or a partial sentence follows.
      if (encode(SERIAL_GPS.read())) sentence = true;
    }
  }

  // Validate the latest decoded values, including any sentences just received.
  if (!timeIsValid()) return false;

  GregorianDate greg;
  greg.year = gps.date.year();
  greg.month = gps.date.month();
  greg.day = gps.date.day();
  // DUT1 = UT1 − UTC
  // UT1 = DUT1 + UTC

  #if defined(TIME_LOCATION_PPS_SENSE) && (TIME_LOCATION_PPS_SENSE) != OFF
    uint32_t sequence, generation;
    unsigned long elapsed;
    bool ppsReady = ppsSampleValid && pps.waitForNextPulse(sequence, generation, elapsed) && generation == ppsGeneration;
    if (ppsReady) {
      JulianDate utc = ppsUtc;
      uint64_t wholeSeconds = (uint64_t)ppsSecondsOfDay + (uint32_t)(sequence - ppsSequence);
      utc.day += wholeSeconds/86400UL;
      uint32_t secondsOfDay = wholeSeconds%86400UL;
      utc.hour = (secondsOfDay + elapsed/1000000.0)/3600.0;
      greg = calendars.julianToGregorian(utc);
      #ifdef TLS_TIMELIB
        // This call is immediately after an edge, so the whole-second system clock is aligned too.
        setTime(secondsOfDay/3600, (secondsOfDay/60)%60, secondsOfDay%60, greg.day, greg.month, greg.year);
      #endif
      greg.hour += DUT1/3600.0;
    } else {
  #endif
  // Without a usable pulse association, retain the receiver's fraction and sample age.
  double second = gps.time.second() + gps.time.centisecond()/100.0 + gps.time.age()/1000.0;
  greg.hour = gps.time.hour() + gps.time.minute()/60.0 + (second + DUT1)/3600.0;
  #if defined(TIME_LOCATION_PPS_SENSE) && (TIME_LOCATION_PPS_SENSE) != OFF
    }
  #endif
  ut1 = calendars.gregorianToJulian(greg);

  // shutdown the link if the date/time is current
  if (sentence && activeLink) {
    VLF("MSG: TLS, closing GPS serial port");
    stopLink();
  }

  return sentence;
}

void TlsGPS::stopLink() {
  if (!activeLink) return;
  SERIAL_GPS.end();
  activeLink = false;
}

void TlsGPS::getSite(double &latitude, double &longitude, float &elevation) {
  if (!ready) return;
  if (!siteIsValid()) return;

  latitude = gps.location.lat();
  longitude = -gps.location.lng();
  elevation = gps.altitude.meters();
}

void TlsGPS::poll() {
  while (SERIAL_GPS.available() > 0) {
    encode(SERIAL_GPS.read());
  }

  // TinyGPSPlus keeps old fixes valid after reception stops or the fix is lost.
  if (gps.location.age() >= 5000UL || gps.date.age() >= 5000UL || gps.time.age() >= 5000UL) return;

  if (gps.location.isValid() && siteIsValid()) {
    if (gps.date.isValid() && gps.time.isValid() && timeIsValid()) {
      if (waitIsValid()) {
        VLF("MSG: TLS, GPS date/time/location is ready");

        VLF("MSG: TLS, stopping GPS monitor task");
        tasks.setDurationComplete(tasks.getHandleByName("gpsPoll"));

        #ifdef TLS_TIMELIB
          setTime(gps.time.hour(), gps.time.minute(), gps.time.second(), gps.date.day(), gps.date.month(), gps.date.year());
        #endif

        ready = true;
      }
    }
  }
}

bool TlsGPS::encode(char c) {
  #if defined(TIME_LOCATION_PPS_SENSE) && TIME_LOCATION_PPS_SENSE != OFF
    if (c == '$') {
      unsigned long edge;
      sentencePulseValid = pps.getPulse(sentenceSequence, sentenceGeneration, edge);
    }
  #endif
  bool complete = gps.encode(c);
  #if defined(TIME_LOCATION_PPS_SENSE) && TIME_LOCATION_PPS_SENSE != OFF
    if (complete && gps.time.isUpdated()) {
      // RMC supplies a matching date and time. GGA may update time alone, including at midnight.
      if (gps.date.isUpdated()) {
        uint32_t sequence, generation;
        unsigned long edge;
        ppsSampleValid = sentencePulseValid && pps.getPulse(sequence, generation, edge) &&
                         sequence == sentenceSequence && generation == sentenceGeneration && timeIsValid();
        if (ppsSampleValid) {
          GregorianDate date;
          date.year = gps.date.year(); date.month = gps.date.month(); date.day = gps.date.day();
          ppsUtc = calendars.gregorianToJulianDay(date);
          ppsSecondsOfDay = gps.time.hour()*3600UL + gps.time.minute()*60UL + gps.time.second();
          ppsSequence = sequence;
          ppsGeneration = generation;
        }
        gps.date.value();
      }
      gps.time.value();
    }
  #endif
  return complete;
}

// starts keeping track of the wait once (PPS is synced, if applicable) and GPS has a lock 
bool TlsGPS::waitIsValid() {
  if (startTime == 0) startTime = millis();
  unsigned long t = millis() - startTime;
  return (t/1000UL)/60UL >= GPS_MIN_WAIT_MINUTES;
}

bool TlsGPS::timeIsValid() {
  if (gps.date.year() <= 3000 && gps.date.month() >= 1 && gps.date.month() <= 12 && gps.date.day() >= 1 && gps.date.day() <= 31 &&
      gps.time.hour() <= 23 && gps.time.minute() <= 59 && gps.time.second() <= 59) return true; else return false;
}

bool TlsGPS::siteIsValid() {
  if (gps.location.lat() >= -90 && gps.location.lat() <= 90 && gps.location.lng() >= -360 && gps.location.lng() <= 360) return true; else return false;
}

#endif
