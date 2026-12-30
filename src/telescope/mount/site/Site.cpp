//--------------------------------------------------------------------------------------------------
// telescope mount, time and location

#include "Site.h"

#ifdef MOUNT_PRESENT

#include "../../../lib/tasks/OnTask.h"
#include "../../../lib/nv/Nv.h"

#include "../../Telescope.h"
#include "../park/Park.h"
#include "../home/Home.h"
#include "../goto/Goto.h"
#include "../limits/Limits.h"
#include "../Mount.h"
#include "../startupAuthority/StartupAuthority.h"

// fractional second sidereal clock (fracsec or millisecond)
volatile unsigned long fracLAST;
IRAM_ATTR void clockTickWrapper() { fracLAST++; }

#if DEBUG_BUFFER == ON && (DEBUG == ON || DEBUG == VERBOSE)
  // Seconds since 1970-01-01 in UT1; zero means unavailable.
  static uint32_t debugTimestamp() {
    if (!site.isDateTimeReady()) return 0;
    JulianDate date = site.getDateTime();
    double seconds = (date.day - 2440587.5)*86400.0 + date.hour*3600.0;
    if (seconds < 1.0 || seconds >= 4294967296.0) return 0;
    return (uint32_t)seconds;
  }
#endif

#define fsToHours(x) ((x)/(3600.0*FRACTIONAL_SEC))
#define hoursToFs(x) ((x)*(3600.0*FRACTIONAL_SEC))
#define fsToDays(x)  ((x)/(86400.0*FRACTIONAL_SEC))
#define daysToFs(x)  ((x)*(86400.0*FRACTIONAL_SEC))

#if TIME_LOCATION_SOURCE == GPS
  void gpsCheck() {
    if (site.tls->isReady()) {
      JulianDate jd;
      VLF("MSG: Mount, getting date/time from GPS");
      // get() revalidates buffered fixes and may wait a full second for PPS.
      // Commit the location only after the complete time/location handoff succeeds.
      if (site.tls->get(jd)) {
        VLF("MSG: Mount, getting site from GPS");
        double latitude, longitude;
        float elevation;
        site.tls->getSite(latitude, longitude, elevation);
        site.location.latitude = degToRad(latitude);
        site.location.longitude = degToRad(longitude);
        site.location.elevation = elevation;
        strcpy(site.location.name, "GPS");

        site.dateIsReady = true;
        site.timeIsReady = true;
        // Apply the sampled time before location/home updates can consume time.
        site.setDateTime(jd);
        site.updateLocation();
        if (mount.isHome()) home.init();
        site.updateTLS();

        VLF("MSG: Mount, stopping GPS monitor task");
        tasks.setDurationComplete(tasks.getHandleByName("gpsChk"));
        return;
      }
      // A fix lost during handoff can recover on a later check.
    }

    #if GPS_TIMEOUT_MINUTES > 0
      if ((long)(millis() - site.updateTimeoutTime) > 0) {
        DLF("WRN: Mount, GPS timed out stopping monitor task");
        tasks.setDurationComplete(tasks.getHandleByName("gpsChk"));
        DLF("WRN: TLS, GPS timed out; receiver and polling stopped");
        site.tls->stop();
        initError.tls = true;
      }
    #endif
  }
#endif

#if TIME_LOCATION_SOURCE == NTP
  void ntpCheck() {
    if (site.tls->isReady()) {
      VLF("MSG: Mount, getting date/time from NTP");
      JulianDate jd;
      site.tls->get(jd);
      site.dateIsReady = true;
      site.timeIsReady = true;
      site.setDateTime(jd);
      site.updateTLS();

      VLF("MSG: Mount, stopping NTP monitor task");
      tasks.setDurationComplete(tasks.getHandleByName("ntpChk"));
    } else

    if ((long)(millis() - site.updateTimeoutTime) > 0) {
      DLF("MSG: Mount, NTP timed out stopping monitor task");
      tasks.setDurationComplete(tasks.getHandleByName("ntpChk"));
      DLF("WRN: TLS, NTP timed out stopping monitor task");
      tasks.setDurationComplete(tasks.getHandleByName("ntp"));
      initError.tls = true; 
    }
  }
#endif

#if (TIME_LOCATION_PPS_SENSE) != OFF && TIME_LOCATION_PPS_SYNC == ON
  void ppsMonitor() {
    static long deltaAvg = 0;

    // monitor and adapt to keep PPS in sync with our UT1
    static unsigned long lastMicros = 0;
    long p = micros() - pps.lastMicros;
    if (pps.lastMicros == lastMicros || p < 250000L) {
      // DF("MSG: Site,"); D(pps.synced ? ' ' : '!'); DF("sub-micro delta="); D((long)pps.averageSubMicros - 16000000L); DLF("us");
      return;
    }
    lastMicros = pps.lastMicros;

    double h = site.getDateTime().hour*3600.0;
    char syncc = ' ';
    long s = round((h - floor(h))*1000000.0);
    if (!pps.synced) { syncc = '!'; p = 1000000L; s = 1000000L; }

    long delta = p - s;
    deltaAvg = (delta + deltaAvg*19L)/20L;
    // DF("MSG: Site,"); D(syncc); DF("sub-micro delta="); D((long)pps.averageSubMicros - 16000000L); DF("us, pps="); D(p/1000L); DF("ms, time.sec="); D(s/1000L); DF("ms, delta="); D(delta/1000); DLF("ms");

    if (abs(deltaAvg) < 3000L) return;
    pps.averageSubMicrosSkew = (-deltaAvg*SITE_MIN_PPS_SUB_MICRO)/2000L;
    if (pps.averageSubMicrosSkew < -128) pps.averageSubMicrosSkew = -128; else
    if (pps.averageSubMicrosSkew > 128) pps.averageSubMicrosSkew = 128;
  }
#endif

void Site::init() {
  // get location
  VLF("MSG: Mount, site get Latitude/Longitude from NV");
  readLocation(locationNumber);
  updateLocation();

  // get date/time from a TLS or NV
  #if TIME_LOCATION_SOURCE != OFF

    #if TIME_LOCATION_SOURCE_FALLBACK == DS3231
      tlsFallback = new TlsDs3231;
    #elif TIME_LOCATION_SOURCE_FALLBACK == DS3234
      tlsFallback = new TlsDs3234;
    #elif TIME_LOCATION_SOURCE_FALLBACK == SD3031
      tlsFallback = new TlsSd3031;
    #elif TIME_LOCATION_SOURCE_FALLBACK == TEENSY
      tlsFallback = new TlsTeensy;
    #endif

    #if TIME_LOCATION_SOURCE == DS3231
      tls = new TlsDs3231;
    #elif TIME_LOCATION_SOURCE == DS3234
      tls = new TlsDs3234;
    #elif TIME_LOCATION_SOURCE == GPS
      tls = new TlsGPS;
    #elif TIME_LOCATION_SOURCE == NTP
      tls = new TlsNTP;
    #elif TIME_LOCATION_SOURCE == SD3031
      tls = new TlsSd3031;
    #elif TIME_LOCATION_SOURCE == TEENSY
      tls = new TlsTeensy;
    #endif

    initError.tls = !tls->init();
    if (!initError.tls) {
      if (tls->isReady()) {
        tls->get(ut1);
        dateIsReady = true;
        timeIsReady = true;
        VLF("MSG: Mount, site get Date/Time from TLS");
      } else {
        #if TIME_LOCATION_SOURCE == GPS
          updateTimeoutTime = millis() + GPS_TIMEOUT_MINUTES*60000U;
          VF("MSG: Site, start GPS check task (rate 5000ms priority 7)... ");
          if (tasks.add(5000, 0, true, 7, gpsCheck, "gpsChk")) { VLF("success"); } else {
            VLF("FAILED!");
            tls->stop();
            initError.tls = true;
          }
        #endif
        #if TIME_LOCATION_SOURCE == NTP
          updateTimeoutTime = millis() + NTP_TIMEOUT_SECONDS*1000U;
          VF("MSG: Site, start NTP check task (rate 5000ms priority 7)... ");
          if (tasks.add(5000, 0, true, 7, ntpCheck, "ntpChk")) { VLF("success"); } else { VLF("FAILED!"); }
        #endif
      }
    }

    #if TIME_LOCATION_SOURCE_FALLBACK != OFF
      if (tlsFallback->init() && tlsFallback->isReady()) {
        tlsFallback->get(ut1);
        dateIsReady = true;
        timeIsReady = true;
        #if TIME_LOCATION_SOURCE_FALLBACK == DS3231
          if (initError.tls) tlsFallback->ppsEnable();
        #endif
        initError.tls = false;
        VLF("MSG: Mount, site get Date/Time from fallback TLS");
      }
    #endif

    if (initError.tls) {
      DLF("WRN: Site::init(), Warning TLS initialization failed");
      DLF("WRN: Site::init(), fallback to last Date/Time from NV");
      readJD();
    }
  #else
    VLF("MSG: Mount, site get Date/Time from NV");
    readJD();
  #endif

  setSiderealTime(ut1);

  VF("MSG: Mount, site start sidereal timer task (rate 10ms priority 0)... ");
  delay(100);
  // period ms (0=idle), duration ms (0=forever), repeat, priority (highest 0..7 lowest), task_handle
  taskHandle = tasks.add(0, 0, true, 0, clockTickWrapper, "MtTick");
  if (taskHandle) {
    VLF("success"); 
    if (!tasks.requestHardwareTimer(taskHandle, 1)) { DLF("WRN: Site, clock hardware timer unavailable; using software"); }
  } else { VLF("FAILED!"); DLF("ERR: Site, sidereal clock task failed"); }

  setSiderealPeriod(SIDEREAL_PERIOD);

  #if DEBUG_BUFFER == ON && (DEBUG == ON || DEBUG == VERBOSE)
    debugBuffer().setClock(debugTimestamp);
  #endif

  #if (TIME_LOCATION_PPS_SENSE) != OFF
    pps.init();
    #if TIME_LOCATION_PPS_SYNC == ON
      VF("MSG: Mount, site start PPS monitor task (rate 333ms priority 6)... ");
      delay(100);
      // period ms (0=idle), duration ms (0=forever), repeat, priority (highest 0..7 lowest), task_handle
      if (tasks.add(333, 0, true, 6, ppsMonitor, "ppsMon")) { VLF("success"); } else { VLF("FAILED!"); }
    #endif
  #endif
}

// update/apply the site latitude and longitude, necessary for LAST calculations etc.
void Site::updateLocation() {
  locationEx.latitude.cosine = cos(location.latitude);
  locationEx.latitude.sine   = sin(location.latitude);
  locationEx.latitude.absval = fabs(location.latitude);
  if (location.latitude >= 0.0) locationEx.latitude.sign = 1.0; else locationEx.latitude.sign = -1.0;

  // same date and time, just calculates the sidereal time again
  ut1.hour = getTime();
  setSiderealTime(ut1);
}

// update the initError status and restore the park position if necessary
void Site::updateTLS() {
  #if TIME_LOCATION_SOURCE != OFF
    tls->set(ut1);
  #endif
  #if TIME_LOCATION_SOURCE_FALLBACK != OFF
    tlsFallback->set(ut1);
  #endif

  if (isDateTimeReady()) {
    if (initError.tls) initError.tls = false;
    #if GOTO_FEATURE == ON
      if (park.state == PS_PARKED) park.restore(false);
    #endif
  }
}

// gets the UT1 Julian date/time
JulianDate Site::getDateTime() {
  JulianDate now = ut1;

  now.hour = getTime();
  while (now.hour >= 24.0) { now.hour -= 24.0; now.day += 1.0; }
  while (now.hour <  0.0)  { now.hour += 24.0; now.day -= 1.0; }

  return now;
}

// sets the UT1 Julian date/time and updates sidereal time
void Site::setDateTime(JulianDate julianDate) {
  setSiderealTime(julianDate);
  ut1 = julianDate;
  // A large correction may have waited for a goto to stop; retain that elapsed time.
  ut1.hour = fracHOUR;

  if (writeTime) nv().kv().put("DATE_TIME", ut1);
  
  if (nv().device().endurance() < NvDevice::Endurance::Mid) writeTime = false;

  limits.enabled(isDateTimeReady() && startupAuthority.trusted());
}

// gets the time in sidereal hours
double Site::getSiderealTime() {
  long fs;
  noInterrupts();
  fs = fracLAST;
  interrupts();
  return rangeHours(fsToHours(fs));
}

// sets the UT time (in hours) that have passed in this Julian Day
void Site::setSiderealTime(JulianDate julianDate) {
  setLAST(julianDate, julianDateToLAST(julianDate));
}

// checks if the date and time were set
bool Site::isDateTimeReady() {
  return dateIsReady && timeIsReady;
}

// gets sidereal period, in sub-micro counts per second
unsigned long Site::getSiderealPeriod() {
  return siderealPeriod;
}

// sets sidereal period, in sub-micro counts per second
void Site::setSiderealPeriod(unsigned long period) {
  siderealPeriod = period;
  tasks.setPeriodSubMicros(taskHandle, lround(siderealPeriod/FRACTIONAL_SEC));
}

// gets the time in hours that have passed since Julian Day was set (UT1)
double Site::getTime() {
  unsigned long cs;
  noInterrupts();
  cs = fracLAST;
  interrupts();
  return fracHOUR + fsToHours((cs - fracSTART)/SIDEREAL_RATIO);
}

// sets the time in sidereal hours
void Site::setLAST(JulianDate julianDate, double time) {
  long fs = lround(hoursToFs(time));

  #if GOTO_FEATURE == ON
    if (goTo.state == GS_GOTO) {
      noInterrupts();
      unsigned long previousFs = fracLAST;
      interrupts();

      const double previousHour = fracHOUR + fsToHours((previousFs - fracSTART)/SIDEREAL_RATIO);
      const double utcCorrection = (julianDate.day - ut1.day)*86400.0 + (julianDate.hour - previousHour)*3600.0;
      const double clockShift = fsToHours((double)fs - (double)previousFs);
      double siderealCorrection = clockShift;
      while (siderealCorrection >= 12.0) siderealCorrection -= 24.0;
      while (siderealCorrection < -12.0) siderealCorrection += 24.0;

      // Allow half a clock tick for rounding at the inclusive limit.
      const double limit = GOTO_TIME_CORRECTION_LIMIT + 0.5/FRACTIONAL_SEC;
      if (fabs(utcCorrection) > limit || fabs(siderealCorrection)*3600.0/SIDEREAL_RATIO > limit) {
        DLF("WRN: Site, clock correction too large; aborting goto");
        // abort() freezes target updates immediately. The normal goto monitor stops both
        // axes and completes park/home abort handling before the new clock is installed.
        goTo.abort();
        mount.tracking(false);
        while (goTo.state != GS_NONE) tasks.yield();

        noInterrupts();
        unsigned long elapsedFs = fracLAST - previousFs;
        interrupts();
        julianDate.hour += fsToHours(elapsedFs/SIDEREAL_RATIO);
        time += fsToHours(elapsedFs);
        fs = lround(hoursToFs(rangeHours(time)));
      } else {
        // LAST is stored in 0..24 hours on reset, but a live goto uses an unwrapped
        // RA reference. Remove only whole turns, leaving the permitted correction.
        goTo.rebaseSiderealTime(hrsToRad(clockShift - siderealCorrection));
      }
    }
  #endif

  fracHOUR = julianDate.hour;
  fracSTART = fs;
  noInterrupts();
  fracLAST = fs;
  interrupts();
}

// convert julian date/time to local apparent sidereal time
double Site::julianDateToLAST(JulianDate julianDate) {
  // DL("ST 1"); delay(100);
  double gast = julianDateToGAST(julianDate);
  // DL("ST 2"); delay(100);
  return rangeHours(gast - radToHrs(location.longitude));
}

// convert julian date/time to greenwich apparent sidereal time
double Site::julianDateToGAST(JulianDate julianDate) {
  GregorianDate date;

  date = calendars.julianDayToGregorian(julianDate);
  JulianDate julianDay0 = calendars.gregorianToJulianDay(date);
  double D= (julianDate.day - 2451545.0) + julianDate.hour/24.0;
  double D0=(julianDay0.day - 2451545.0);
  double H = julianDate.hour;
  double T = D/36525.0;
  double gmst = 6.697374558 + 0.06570982441908*D0;
  gmst = gmst + SIDEREAL_RATIO*H + 0.000026*T*T;

  // equation of the equinoxes
  double O = 125.04  - 0.052954 *D;
  double L = 280.47  + 0.98565  *D;
  double E = 23.4393 - 0.0000004*D;
  double W = -0.000319*sin(degToRad(O)) - 0.000024*sin(degToRad(2*L));
  double eqeq = W*cos(degToRad(E));
  double gast = gmst + eqeq;

  return rangeHours(gast);
}

// reads the julian date information from NV
void Site::readJD() {
  ut1.day = 2451544.5;
  ut1.hour = 0.0;

  if (!nv().kv().getOrInit("DATE_TIME", ut1)) { DLF("WRN: Nv, init failed for DATE_TIME"); }
  ut1.day = constrain(ut1.day, 2451544.5, 2816787.5);
  ut1.hour = constrain(ut1.hour, 0, 24);
}

// reads the location information from NV
// locationNumber can be 0..3
void Site::readLocation(uint8_t n) {
  if (n > 3) return;

  locationNumber = n;
  location.latitude = 0.0;
  location.longitude = 0.0;
  location.timezone = 0.0;
  location.elevation = 100.0;
  strcpy(location.name, "");

  char keyStr[26];
  snprintf(keyStr, sizeof(keyStr), "LOCATION%u_SETTINGS", locationNumber);
  nvKey[locationNumber] = nv().kv().computeKey(keyStr);
  if (!nv().kv().getOrInit(nvKey[locationNumber], location)) { DF("WRN: Nv, init failed for "); VL(keyStr); }

  location.latitude = constrain(location.latitude, -Deg90, Deg90);
  location.longitude = constrain(location.longitude, -Deg360, Deg360);
  location.elevation = constrain(location.elevation, -418, 8848); // in meters
  location.timezone = constrain(location.timezone, -14, 12);
}

// sets the site altitude in meters
bool Site::setElevation(float e) {
 if (e >= -100.0 && e < 20000.0) location.elevation = e; else return false;
 return true;
}

// convert UT1 to local standard date/time
JulianDate Site::UT1ToLocal(JulianDate ut1) {
  ut1.hour -= location.timezone;
  while (ut1.hour >= 24.0) { ut1.hour -= 24.0; ut1.day += 1.0; }
  while (ut1.hour < 0.0) { ut1.hour += 24.0; ut1.day -= 1.0; }
  return ut1;
}

// convert local standard to UT1 date/time
JulianDate Site::localToUT1(JulianDate local) {
  local.hour += location.timezone;
  while (local.hour >= 24.0) { local.hour -= 24.0; local.day += 1.0; }
  while (local.hour < 0.0) { local.hour += 24.0; local.day -= 1.0; }
  return local;
}

// adjust into the 0 to 24 range
double Site::rangeHours(double time) {
  while (time >= 24.0) time -= 24.0;
  while (time < 0.0)   time += 24.0;
  return time;
}

// adjust into the 0 to 12 range
double Site::rangeAmPm(double time) {
  while (time >= 12.0) time -= 12.0;
  while (time < 0.0) time += 12.0;
  return time;
}

// convert string in format MM/DD/YY or MM/DD/YYYY to Date (changes only date)
bool Site::strToDate(char *ymd, GregorianDate *date) {
  GregorianDate temp;
  char m[3], d[3], y[5];

  size_t length = strlen(ymd);
  if (length != 8 && length != 10) return false;

  m[0] = *ymd++; m[1] = *ymd++; m[2] = 0;
  if (!convert.atoi2(m, &temp.month, false)) return false;
  if (*ymd++ != '/') return false;

  d[0] = *ymd++; d[1] = *ymd++; d[2] = 0;
  if (!convert.atoi2(d, &temp.day, false)) return false;
  if (*ymd++ != '/') return false;

  y[0] = *ymd++; y[1] = *ymd++; y[2] = 0;
  if (length == 10) { y[2] = *ymd++; y[3] = *ymd++; y[4] = 0; }
  if (!convert.atoi2(y, &temp.year, false)) return false;
  if (temp.year < 100) { if (temp.year > 20) temp.year += 2000; else temp.year += 2100; }

  if (temp.month < 1 || temp.month > 12 || temp.day < 1 || temp.day > 31 || temp.year < 2000 || temp.year > 2300) return false;

  // Validate the resolved year and month together, including leap years.
  char fullDate[11] = {m[0], m[1], '/', d[0], d[1], '/',
    (char)('0' + temp.year/1000), (char)('0' + (temp.year/100)%10),
    (char)('0' + (temp.year/10)%10), (char)('0' + temp.year%10), 0};
  GregorianDate checked;
  if (!convert.dateToGregorian(&checked, fullDate)) return false;

  date->year = temp.year;
  date->month = temp.month;
  date->day = temp.day;
  return true;
}

Site site;

#endif
