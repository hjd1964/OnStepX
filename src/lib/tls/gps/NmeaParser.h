// Bounded streaming NMEA parser for the GPS data used by OnStepX.
#pragma once
#include <Arduino.h>

namespace onstep { namespace gps {

struct Utc {
  int year = 0;
  uint8_t month = 0, day = 0, hour = 0, minute = 0, second = 0, centisecond = 0;
};

struct Fix {
  Utc utc;
  double latitude = 0, longitude = 0;
  float altitude = 0;
  uint32_t utcMillis = 0, locationMillis = 0, altitudeMillis = 0;
  bool utcValid = false, locationValid = false, altitudeValid = false;
};

class NmeaParser {
  public:
    void reset();
    // True for a complete, checksum-valid standard sentence. Unknown message
    // types establish receiver presence but do not update the fix.
    bool encode(char value, uint32_t now);
    const Fix &fix() const { return current; }
    bool utcUpdated() const { return updatedUtc; }
    bool fixLost() const { return lostFix; }
    bool fresh(uint32_t now, uint32_t maxAge = 5000) const;
    static bool validUtc(const Utc &utc);

  private:
    void parse(uint32_t now);
    void parseRmc(char **field, uint8_t count, uint32_t now);
    void parseGga(char **field, uint8_t count, uint32_t now);
    void invalidateFix();
    Fix current;
    char sentence[160] = {};
    uint8_t length = 0, checksum = 0, receivedChecksum = 0, checksumDigits = 0;
    bool collecting = false, inChecksum = false;
    bool updatedUtc = false, lostFix = false;
};

} }
