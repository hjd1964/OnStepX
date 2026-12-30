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

#include "NmeaParser.h"
static onstep::gps::NmeaParser gps;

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
  tlsGps->poll();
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
  waitStarted = false;
  #if defined(TIME_LOCATION_PPS_SENSE) && TIME_LOCATION_PPS_SENSE != OFF
    ppsSampleValid = false;
    sentencePulseValid = false;
  #endif
  gps.reset();

  #if (defined(ARDUINO_ARCH_RP2040) || defined(ARDUINO_ARCH_RP2350)) && !defined(__MBED__)
    #ifndef SERIAL_GPS_RXTX_SET
      #ifdef SERIAL_GPS_RX
        if (!SERIAL_GPS.setRX(SERIAL_GPS_RX == OFF ? UART_PIN_NOT_DEFINED : SERIAL_GPS_RX)) return false;
      #endif
      #ifdef SERIAL_GPS_TX
        if (!SERIAL_GPS.setTX(SERIAL_GPS_TX == OFF ? UART_PIN_NOT_DEFINED : SERIAL_GPS_TX)) return false;
      #endif
    #endif
    SERIAL_GPS.begin(SERIAL_GPS_BAUD);
  #elif defined(ESP32) && defined(SERIAL_GPS_RX) && defined(SERIAL_GPS_TX) && !defined(SERIAL_GPS_RXTX_SET)
    SERIAL_GPS.begin(SERIAL_GPS_BAUD, SERIAL_8N1, SERIAL_GPS_RX, SERIAL_GPS_TX);
  #else
    SERIAL_GPS.begin(SERIAL_GPS_BAUD);
  #endif
  activeLink = true;

  // Drain from the start: a one-second pause can overflow a small UART FIFO.
  // Keep the previous two-second maximum probe time, yielding when RX is idle.
  const uint32_t probeStart = (uint32_t)millis();
  bool received = false, detected = false;
  while ((uint32_t)((uint32_t)millis() - probeStart) < 2000U) {
    if (SERIAL_GPS.available() > 0) {
      received = true;
      if (encode(SERIAL_GPS.read())) { detected = true; break; }
    } else { Y; }
  }
  if (!detected) {
    if (!received) { DLF("WRN: TLS, GPS serial RX interface is quiet!"); }
    else { DLF("WRN: TLS, no valid NMEA sentences on GPS serial RX"); }
    stopLink();
    return false;
  }

  VF("MSG: TLS, GPS start monitor task (rate 10ms priority 7)... ");
  if (tasks.add(10, 0, true, 7, gpsPoll, "gpsPoll")) { VLF("success"); active = true; } else { VLF("FAILED!"); DLF("ERR: GPS, monitor task failed"); }
  if (!active) stopLink();

  return active;
}

void TlsGPS::stop() {
  stopLink();
  active = false;
  ready = false;
  waitStarted = false;
  #if defined(TIME_LOCATION_PPS_SENSE) && TIME_LOCATION_PPS_SENSE != OFF
    ppsSampleValid = false;
    sentencePulseValid = false;
  #endif
  gps.reset();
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
  // Apply freshness and settling checks to any input received since the last poll.
  if (activeLink) poll();
  if (!ready || !timeIsValid()) return false;
  // Freeze this complete sample before waiting for a PPS edge.
  const uint8_t handle = tasks.getHandleByName("gpsPoll");
  if (handle) tasks.setDurationComplete(handle);

  GregorianDate greg;
  greg.year = gps.fix().utc.year;
  greg.month = gps.fix().utc.month;
  greg.day = gps.fix().utc.day;
  // DUT1 = UT1 − UTC
  // UT1 = DUT1 + UTC

  #if defined(TIME_LOCATION_PPS_SENSE) && (TIME_LOCATION_PPS_SENSE) != OFF
    uint32_t sequence, generation;
    unsigned long elapsed;
    bool ppsReady = ppsSampleValid && pps.waitForNextPulse(sequence, generation, elapsed) && generation == ppsGeneration;
    if (!ready) return false; // Acquisition may have been cancelled by a yielded task.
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
  double second = gps.fix().utc.second + gps.fix().utc.centisecond/100.0 + ((uint32_t)(millis() - gps.fix().utcMillis))/1000.0;
  greg.hour = gps.fix().utc.hour + gps.fix().utc.minute/60.0 + (second + DUT1)/3600.0;
  #if defined(TIME_LOCATION_PPS_SENSE) && (TIME_LOCATION_PPS_SENSE) != OFF
    }
  #endif
  ut1 = calendars.gregorianToJulian(greg);

  // shutdown the link if the date/time is current
  if (activeLink) {
    VLF("MSG: TLS, closing GPS serial port");
    stopLink();
  }

  return true;
}

void TlsGPS::stopLink() {
  if (!activeLink) return;
  SERIAL_GPS.end();
  activeLink = false;
  const uint8_t handle = tasks.getHandleByName("gpsPoll");
  if (handle) tasks.setDurationComplete(handle);
}

void TlsGPS::getSite(double &latitude, double &longitude, float &elevation) {
  if (!ready) return;
  if (!siteIsValid()) return;

  latitude = gps.fix().latitude;
  longitude = -gps.fix().longitude;
  elevation = gps.fix().altitudeValid ? gps.fix().altitude : 0.0F;
}

void TlsGPS::poll() {
  if (!activeLink) return;
  // Check before draining too: a newly buffered fix must not conceal a gap.
  if (!gps.fresh((uint32_t)millis())) { ready = false; waitStarted = false; }
  while (SERIAL_GPS.available() > 0) {
    encode(SERIAL_GPS.read());
  }

  // Restart the settling interval after an explicit fix loss or stale reception.
  if (!gps.fresh((uint32_t)millis())) { ready = false; waitStarted = false; return; }
  if (ready) return; // Continue receiving until get() consumes the time snapshot.
  #if defined(TIME_LOCATION_PPS_SENSE) && TIME_LOCATION_PPS_SENSE != OFF
    // Drain UART even without PPS lock, but retain the existing acquisition
    // requirement for a synchronized pulse before starting the settling wait.
    uint32_t sequence, generation;
    unsigned long edge;
    if (!pps.getPulse(sequence, generation, edge)) { waitStarted = false; return; }
    if (generation != settlingGeneration) waitStarted = false;
    settlingGeneration = generation;
  #endif

  if (gps.fix().locationValid && siteIsValid()) {
    if (timeIsValid()) {
      if (waitIsValid()) {
        VLF("MSG: TLS, GPS date/time/location is ready");

        #ifdef TLS_TIMELIB
          setTime(gps.fix().utc.hour, gps.fix().utc.minute, gps.fix().utc.second, gps.fix().utc.day, gps.fix().utc.month, gps.fix().utc.year);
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
  bool complete = gps.encode(c, (uint32_t)millis());
  if (complete && gps.fixLost()) {
    ready = false;
    waitStarted = false;
    #if defined(TIME_LOCATION_PPS_SENSE) && TIME_LOCATION_PPS_SENSE != OFF
      ppsSampleValid = false;
    #endif
  }
  #if defined(TIME_LOCATION_PPS_SENSE) && TIME_LOCATION_PPS_SENSE != OFF
    if (complete && gps.utcUpdated()) {
      // Only a complete RMC publishes a paired UTC date/time snapshot.
      uint32_t sequence, generation;
      unsigned long edge;
      ppsSampleValid = sentencePulseValid && pps.getPulse(sequence, generation, edge) &&
                       sequence == sentenceSequence && generation == sentenceGeneration && timeIsValid();
      if (ppsSampleValid) {
        GregorianDate date;
        date.year = gps.fix().utc.year; date.month = gps.fix().utc.month; date.day = gps.fix().utc.day;
        ppsUtc = calendars.gregorianToJulianDay(date);
        ppsSecondsOfDay = gps.fix().utc.hour*3600UL + gps.fix().utc.minute*60UL + gps.fix().utc.second;
        ppsSequence = sequence;
        ppsGeneration = generation;
      }
    }
  #endif
  return complete;
}

// starts keeping track of the wait once (PPS is synced, if applicable) and GPS has a lock 
bool TlsGPS::waitIsValid() {
  if (!waitStarted) { startTime = millis(); waitStarted = true; }
  unsigned long t = millis() - startTime;
  return (t/1000UL)/60UL >= GPS_MIN_WAIT_MINUTES;
}

bool TlsGPS::timeIsValid() {
  return gps.fix().utcValid && gps.fix().locationValid && gps.fix().utc.year >= 2018 &&
         onstep::gps::NmeaParser::validUtc(gps.fix().utc);
}

bool TlsGPS::siteIsValid() {
  return gps.fix().locationValid && gps.fix().latitude >= -90 && gps.fix().latitude <= 90 &&
         gps.fix().longitude >= -180 && gps.fix().longitude <= 180;
}

#endif
