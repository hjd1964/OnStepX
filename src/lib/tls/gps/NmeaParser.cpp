#include "NmeaParser.h"

namespace onstep { namespace gps {
namespace {
bool digit(char value) { return value >= '0' && value <= '9'; }

int hexDigit(char value) {
  if (digit(value)) return value - '0';
  if (value >= 'A' && value <= 'F') return value - 'A' + 10;
  if (value >= 'a' && value <= 'f') return value - 'a' + 10;
  return -1;
}

bool single(const char *text, char value) { return text[0] == value && text[1] == 0; }

// Bounded decimal conversion, with no exponent, locale, NaN, or heap use.
bool decimal(const char *text, double &value, uint8_t wholeLimit, bool signedValue = false) {
  bool negative = false;
  if (signedValue && (*text == '-' || *text == '+')) negative = *text++ == '-';
  if (!digit(*text)) return false;
  double next = 0;
  uint8_t digits = 0;
  while (digit(*text)) {
    if (++digits > wholeLimit) return false;
    next = next * 10 + (*text++ - '0');
  }
  if (*text == '.') {
    text++;
    if (!digit(*text)) return false;
    double scale = 0.1;
    digits = 0;
    while (digit(*text)) {
      if (++digits > 9) return false;
      next += (*text++ - '0') * scale;
      scale *= 0.1;
    }
  }
  if (*text) return false;
  value = negative ? -next : next;
  return true;
}

bool timeOfDay(const char *text, Utc &utc) {
  for (uint8_t i = 0; i < 6; i++) if (!digit(text[i])) return false;
  utc.hour = (text[0] - '0') * 10 + text[1] - '0';
  utc.minute = (text[2] - '0') * 10 + text[3] - '0';
  utc.second = (text[4] - '0') * 10 + text[5] - '0';
  utc.centisecond = 0;
  text += 6;
  if (*text == '.') {
    text++;
    uint8_t count = 0;
    if (!digit(*text)) return false;
    while (digit(*text)) {
      if (++count > 9) return false;
      if (count == 1) utc.centisecond = (*text - '0') * 10;
      if (count == 2) utc.centisecond += *text - '0';
      text++;
    }
  }
  return !*text && utc.hour < 24 && utc.minute < 60 && utc.second < 60;
}

bool calendarDate(const char *text, Utc &utc) {
  for (uint8_t i = 0; i < 6; i++) if (!digit(text[i])) return false;
  if (text[6]) return false;
  utc.day = (text[0] - '0') * 10 + text[1] - '0';
  utc.month = (text[2] - '0') * 10 + text[3] - '0';
  // Preserve the previous parser's 2000-based interpretation of RMC's YY.
  utc.year = 2000 + (text[4] - '0') * 10 + text[5] - '0';
  return NmeaParser::validUtc(utc);
}

bool coordinate(const char *text, const char *hemisphere, bool latitude, double &value) {
  const uint8_t degreeDigits = latitude ? 2 : 3;
  for (uint8_t i = 0; i < degreeDigits + 2; i++) if (!digit(text[i])) return false;
  // NMEA uses ddmm.mmmm for latitude, dddmm.mmmm for longitude.
  if (text[degreeDigits + 2] && text[degreeDigits + 2] != '.') return false;
  int degrees = 0;
  for (uint8_t i = 0; i < degreeDigits; i++) degrees = degrees * 10 + text[i] - '0';
  double minutes;
  if (!decimal(text + degreeDigits, minutes, 2) || minutes >= 60) return false;
  const int limit = latitude ? 90 : 180;
  if (degrees > limit || (degrees == limit && minutes != 0)) return false;
  const char positive = latitude ? 'N' : 'E', negative = latitude ? 'S' : 'W';
  if (!single(hemisphere, positive) && !single(hemisphere, negative)) return false;
  value = degrees + minutes / 60;
  if (hemisphere[0] == negative) value = -value;
  return true;
}
}

void NmeaParser::reset() {
  current = Fix();
  length = checksum = receivedChecksum = checksumDigits = 0;
  collecting = inChecksum = updatedUtc = lostFix = false;
}

bool NmeaParser::validUtc(const Utc &utc) {
  if (utc.year < 2000 || utc.year > 2099 || utc.month < 1 || utc.month > 12 || utc.day < 1 ||
      utc.hour > 23 || utc.minute > 59 || utc.second > 59 || utc.centisecond > 99) return false;
  static const uint8_t monthDays[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  const bool leap = utc.year % 4 == 0 && (utc.year % 100 != 0 || utc.year % 400 == 0);
  return utc.day <= monthDays[utc.month - 1] + (utc.month == 2 && leap ? 1 : 0);
}

bool NmeaParser::fresh(uint32_t now, uint32_t maxAge) const {
  return current.utcValid && current.locationValid &&
         (uint32_t)(now - current.utcMillis) < maxAge &&
         (uint32_t)(now - current.locationMillis) < maxAge;
}

bool NmeaParser::encode(char value, uint32_t now) {
  if (value == '$') {
    collecting = true;
    inChecksum = false;
    length = checksum = receivedChecksum = checksumDigits = 0;
    return false;
  }
  if (!collecting) return false;
  if (value == '\r' || value == '\n') {
    collecting = false;
    if (!inChecksum || checksumDigits != 2 || checksum != receivedChecksum || length < 6) return false;
    sentence[length] = 0;
    for (uint8_t i = 0; i < 5; i++) if (sentence[i] < 'A' || sentence[i] > 'Z') return false;
    if (sentence[5] != ',' || sentence[0] == 'P') return false;
    updatedUtc = lostFix = false;
    parse(now);
    return true;
  }
  if (inChecksum) {
    const int digit = hexDigit(value);
    if (digit < 0 || checksumDigits == 2) { collecting = false; return false; }
    receivedChecksum = (receivedChecksum << 4) | (uint8_t)digit;
    checksumDigits++;
  } else if (value == '*') {
    inChecksum = true;
  } else {
    if (value < 32 || value > 126 || length == sizeof(sentence) - 1) {
      collecting = false;
      return false;
    }
    sentence[length++] = value;
    checksum ^= (uint8_t)value;
  }
  return false;
}

void NmeaParser::parse(uint32_t now) {
  const bool rmc = sentence[2] == 'R' && sentence[3] == 'M' && sentence[4] == 'C';
  const bool gga = sentence[2] == 'G' && sentence[3] == 'G' && sentence[4] == 'A';
  if (!rmc && !gga) return;
  char *field[20] = {sentence};
  uint8_t count = 1;
  for (uint8_t i = 0; i < length; i++) {
    if (sentence[i] != ',') continue;
    if (count == 20) return;
    sentence[i] = 0;
    field[count++] = sentence + i + 1;
  }
  if (rmc) parseRmc(field, count, now);
  else parseGga(field, count, now);
}

void NmeaParser::invalidateFix() {
  current.locationValid = current.altitudeValid = false;
  lostFix = true;
}

void NmeaParser::parseRmc(char **field, uint8_t count, uint32_t now) {
  if (count < 3) return;
  if (single(field[2], 'V') || (count > 12 && single(field[12], 'N'))) {
    invalidateFix();
    return;
  }
  if (count < 10 || !single(field[2], 'A')) return;
  Utc utc;
  double latitude, longitude;
  if (!timeOfDay(field[1], utc) || !calendarDate(field[9], utc) ||
      !coordinate(field[3], field[4], true, latitude) ||
      !coordinate(field[5], field[6], false, longitude)) return;
  current.utc = utc;
  current.latitude = latitude;
  current.longitude = longitude;
  current.utcMillis = current.locationMillis = now;
  current.utcValid = current.locationValid = true;
  updatedUtc = true;
}

void NmeaParser::parseGga(char **field, uint8_t count, uint32_t now) {
  if (count < 7) return;
  if (single(field[6], '0')) { invalidateFix(); return; }
  if (count < 11 || field[6][0] < '1' || field[6][0] > '8' || field[6][1]) return;
  Utc time;
  double latitude, longitude, altitude = 0;
  const bool hasAltitude = field[9][0] != 0;
  if (!timeOfDay(field[1], time) ||
      !coordinate(field[2], field[3], true, latitude) ||
      !coordinate(field[4], field[5], false, longitude)) return;
  if (hasAltitude && (!single(field[10], 'M') || !decimal(field[9], altitude, 6, true) ||
                      altitude < -100000 || altitude > 100000)) return;
  current.latitude = latitude;
  current.longitude = longitude;
  current.locationMillis = now;
  current.locationValid = true;
  current.altitudeValid = hasAltitude;
  if (hasAltitude) {
    current.altitude = (float)altitude;
    current.altitudeMillis = now;
  }
  // GGA has no date: only RMC updates the complete UTC snapshot. This avoids
  // combining a new midnight time with the previous day's RMC date.
}

} }
