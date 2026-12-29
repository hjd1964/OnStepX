//--------------------------------------------------------------------------------------------------
// convert to/from C strings

#include "../../Common.h"
#include "Convert.h"
#include <float.h>
#include <limits.h>

#if defined(ARDUINO_ARDUINO_NANO33BLE) || \
    defined(__TEENSYDUINO__) || \
    defined(ARDUINO_ARCH_SAMD) || \
    defined(ARDUINO_ARCH_MBED_RP2040) || \
    defined(ARDUINO_ARCH_RP2040)
  void sprintF(char *result, const char *source, double f) {
    sprintf(result, source, f);
  }
#else
  void sprintF(char *result, const char *source, double f) {
    char *out = result;
    bool converted = false;
    while (*source) {
      if (*source != '%') { *out++ = *source++; continue; }
      source++;
      if (*source == '%') { *out++ = *source++; continue; }
      if (converted) { result[0] = 0; return; }

      unsigned int width = 0, frac = 6;
      while (*source >= '0' && *source <= '9') {
        width = width*10 + (*source++ - '0');
        if (width > 99) { result[0] = 0; return; }
      }
      if (*source == '.') {
        source++;
        if (*source < '0' || *source > '9') { result[0] = 0; return; }
        frac = 0;
        while (*source >= '0' && *source <= '9') {
          frac = frac*10 + (*source++ - '0');
          if (frac > 9) { result[0] = 0; return; }
        }
      }
      if (*source != 'f') { result[0] = 0; return; }
      source++;

      // Enough for the largest double, sign, decimal point, and nine decimals,
      // or a field padded to the maximum supported width of 99.
      char s[(DBL_MAX_10_EXP + 14 > 100) ? DBL_MAX_10_EXP + 14 : 100];
      dtostrf(f, width, frac, s);
      for (const char *p = s; *p; p++) *out++ = *p;
      converted = true;
    }
    *out = 0;
  }
#endif

bool Convert::dateToGregorian(GregorianDate *value, const char *date) {
  if (strlen(date) != 10 || date[2] != '/' || date[5] != '/') return false;
  for (int i = 0; i < 10; i++) {
    if (i == 2 || i == 5) continue;
    if (date[i] < '0' || date[i] > '9') return false;
  }
  int month = (date[0] - '0')*10 + date[1] - '0';
  int day = (date[3] - '0')*10 + date[4] - '0';
  int year = 0;
  for (int i = 6; i < 10; i++) year = year*10 + date[i] - '0';
  if (year < 1 || month < 1 || month > 12 || day < 1) return false;

  const uint8_t daysInMonth[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  int maxDay = daysInMonth[month - 1];
  if (month == 2 && year % 4 == 0 && (year % 100 != 0 || year % 400 == 0)) maxDay++;
  if (day > maxDay) return false;

  value->year = year;
  value->month = month;
  value->day = day;
  value->hour = 0.0;
  return true;
}

bool Convert::tzToDouble(double *value, char *hm) {
  int16_t sign = 1;
  int16_t hour, minute = 0;

  if (strlen(hm) < 1 || strlen(hm) > 6) return false;

  // if there's a decimal part just convert it and return
  if (strchr(hm, '.') != NULL) { return atof2(hm, value); }

  // Split a local copy so both successful and failed parses preserve the input.
  char text[7];
  strcpy(text, hm);
  hm = text;

  // determine if the sign was used, skip any '+'
  if (hm[0] == '-') { sign = -1; hm++; } else if (hm[0] == '+') hm++;

  // if there's a minute part convert it and mark the end of the hours string
  char* m = strchr(hm, ':');
  if (m != NULL) {
    m[0] = 0;
    m++;
    if (strlen(m) != 1 && strlen(m) != 2) return false;
    if (!atoi2(m, &minute, false)) return false;
    // only these exact minutes are allowed for time zones
    if (minute != 45 && minute != 30 && minute != 0) return false;
  }

  if (!atoi2(hm, &hour, false)) return false;
  *value = sign*(hour + minute/60.0);

  return true;
}

bool Convert::hmsToDouble(double *value, char *hms, PrecisionMode p) {
  char h[3], m[5];
  int16_t hour, minute, decimal = 0;
  double second = 0;

  while (*hms == ' ') hms++;

  size_t length = strlen(hms);
  if (length > 13) return false;
  
  if (p == PM_HIGHEST || p == PM_HIGH) {
    if (length != 8 && length < 10) return false;
    if (hms[6] < '0' || hms[6] > '9' || hms[7] < '0' || hms[7] > '9') return false;
    if (length > 8 && hms[8] != '.') return false;
  } else
  if (p == PM_LOW) { if (length != 7) return false; } else
  if (p == PM_LOWEST) { if (length != 5) return false; } else return false;

  // convert the hours part
  h[0] = *hms++; h[1] = *hms++; h[2] = 0;
  if (!atoi2(h, &hour, false)) return false;

  // make sure the seperator is an allowed character, then convert the minutes part
  if (*hms++ != ':') return false;
  m[0] = *hms++; m[1] = *hms++; m[2] = 0;
  if (!atoi2(m, &minute, false)) return false;

  if (p == PM_HIGHEST || p == PM_HIGH) {
    // make sure the seperator is an allowed character, then convert the seconds part
    if (*hms++ != ':') return false;
    if (!atof2(hms, &second, false)) return false;
  } else
  if (p == PM_LOW) {
    // make sure the seperator is an allowed character, then convert the decimal minutes part
    if (*hms++ != '.') return false;
    decimal = (*hms++) - '0';
  }
  
  if (hour < 0 || hour > 23 || minute < 0 || minute > 59 || decimal < 0 || decimal > 9 || second < 0 || second > 59.9999) return false;

  *value = hour + minute/60.0 + (double)decimal/600.0 + second/3600.0;
  return true;
}

bool Convert::hmsToDouble(double *value, char *hms) {
  if (!hmsToDouble(value, hms, PM_HIGHEST))
    if (!hmsToDouble(value, hms, PM_HIGH))
      if (!hmsToDouble(value, hms, PM_LOW))
        if (!hmsToDouble(value, hms, PM_LOWEST)) return false;
  return true;
}

// convert string in format as follows to double (in degrees):
// sDD:MM          PM_LOW
// DDD:MM          PM_LOW
// sDD*MM          PM_LOW
// DDD*MM          PM_LOW
// sDD:MM:SS       PM_HIGH
// DDD:MM:SS       PM_HIGH
// sDD:MM:SS.S to sDD:MM:SS.SSSS  PM_HIGHEST
bool Convert::dmsToDouble(double *value, char *dms, bool signPresent, PrecisionMode p) {
  char d[4], m[5];
  int16_t length;
  int16_t sign = 1, deg, minute, lowLimit = 0, highLimit = 360;
  double second = 0;
  bool secondsOff = false;

  while (*dms == ' ') dms++;
  if (strlen(dms) > 14) return false;
  length = strlen(dms);

  if (p == PM_HIGHEST) {
    if (length < 11 || length > 14) return false;
  } else
  if (p == PM_HIGH) {
    if (length != 9) return false;
  } else
  if (p == PM_LOW) {
    if (length == 6) secondsOff = true; else
    if (length == (signPresent ? 10 : 9)) secondsOff = false; else return false;
  } else return false;

  // determine if the sign was used and accept it if so, then convert the degrees part
  if (signPresent) {
    if (*dms == '-') sign = -1; else if (*dms != '+') return false;
    dms++; d[0] = *dms++; d[1] = *dms++; d[2] = 0;
    if (!atoi2(d, &deg, false)) return false;
  } else {
    d[0] = *dms++; d[1] = *dms++; d[2] = *dms++; d[3] = 0;
    if (!atoi2(d, &deg, false)) return false;
  }

  // make sure the seperator is an allowed character, then convert the minutes part
  if (*dms != ':' && *dms != '*' && *dms != char(223)) return false; else dms++;
  m[0] = *dms++; m[1] = *dms++; m[2] = 0;
  if (!atoi2(m, &minute, false)) return false;

  if (!secondsOff) {
    // make sure the seperator is an allowed character, then convert the seconds part
    if (*dms != ':' && *dms != '\'') return false;
    dms++;
    if (!atof2(dms, &second, false)) return false;
    const char* dot = strchr(dms, '.');
    if (p == PM_HIGH && dot != NULL) return false;
    if (p == PM_HIGHEST) {
      if (dot != dms + 2) return false;
      size_t fractionalDigits = strlen(dot + 1);
      if (fractionalDigits < 1 || fractionalDigits > 4) return false;
    }
  }

  if (signPresent) { lowLimit = -90; highLimit = 90; }
  if (deg < lowLimit || deg > highLimit || minute < 0 || minute > 59 || second < 0 || second >= 60.0) return false;
  if (deg == highLimit && (minute != 0 || second != 0)) return false;

  *value = sign*(deg + minute/60.0 + second/3600.0);
  return true;
}

// convert string in format as follows to double (in degrees):
// sDD:MM          PM_LOW
// DDD:MM          PM_LOW
// sDD*MM          PM_LOW
// DDD*MM          PM_LOW
// sDD:MM:SS       PM_HIGH
// DDD:MM:SS       PM_HIGH
// sDD:MM:SS.S to sDD:MM:SS.SSSS  PM_HIGHEST
// automatically detects PrecisionMode
bool Convert::dmsToDouble(double *value, char *dms, bool signPresent) {
  if (!dmsToDouble(value, dms, signPresent, PM_HIGHEST))
    if (!dmsToDouble(value, dms, signPresent, PM_HIGH))
      if (!dmsToDouble(value, dms, signPresent, PM_LOW)) return false;
  return true;
}

static bool roundedSexagesimal(double value, long unitsPerMeasure, int &measure, int &minute, long &remaining) {
  if (isnan(value) || isinf(value) || value < 0.0) return false;

  double whole = floor(value);
  if (whole > INT_MAX) return false;
  double minutes = (value - whole)*60.0;
  minute = (int)floor(minutes);
  long unitsPerMinute = unitsPerMeasure/60;
  // Round only the final field, keeping intermediates small on 32-bit doubles.
  remaining = (long)floor((minutes - minute)*unitsPerMinute + 0.5);
  if (remaining >= unitsPerMinute) { remaining = 0; minute++; }
  if (minute >= 60) {
    if (whole >= INT_MAX) return false;
    whole++;
    minute = 0;
  }
  measure = (int)whole;
  return true;
}

void Convert::doubleToHms(char *reply, double value, bool signPresent, PrecisionMode p, bool wrap24) {
  reply[0] = 0;
  long unitsPerHour;
  switch (p) {
    case PM_LOWEST: unitsPerHour = 60L; break;
    case PM_LOW: unitsPerHour = 600L; break;
    case PM_HIGH: unitsPerHour = 3600L; break;
    case PM_HIGHEST: unitsPerHour = 36000000L; break;
    default: return;
  }

  const char *sign = "";
  if (signPresent) {
    if (value < 0) { value = -value; sign = "-"; } else sign = "+";
  }
  int hour, minute;
  long remaining;
  if (!roundedSexagesimal(value, unitsPerHour, hour, minute, remaining)) return;
  if (wrap24 && !signPresent) hour %= 24;

  if (p == PM_LOWEST) sprintf(reply, "%s%02d:%02d", sign, hour, minute); else
  if (p == PM_LOW) sprintf(reply, "%s%02d:%02d.%01d", sign, hour, minute, (int)remaining); else
  if (p == PM_HIGH) sprintf(reply, "%s%02d:%02d:%02d", sign, hour, minute, (int)remaining); else
    sprintf(reply, "%s%02d:%02d:%02d.%04d", sign, hour, minute, (int)(remaining/10000L), (int)(remaining%10000L));
}

// convert double (in degrees) to string in format as follows:
// sDD:MM          PM_LOW
// DDD:MM          PM_LOW
// sDD*MM          PM_LOW
// DDD*MM          PM_LOW
// DDD:MM:SS       PM_HIGH
// sDD:MM:SS.SSS   PM_HIGHEST
void Convert::doubleToDms(char *reply, double value, bool fullRange, bool signPresent, PrecisionMode p) {
  reply[0] = 0;
  long unitsPerDegree;
  switch (p) {
    case PM_LOW: unitsPerDegree = 60L; break;
    case PM_HIGH: unitsPerDegree = 3600L; break;
    case PM_HIGHEST: unitsPerDegree = 3600000L; break;
    default: return;
  }

  const char *sign = "";
  if (signPresent) {
    if (value < 0) { value = -value; sign = "-"; } else sign = "+";
  }
  int deg, minute;
  long remaining;
  if (!roundedSexagesimal(value, unitsPerDegree, deg, minute, remaining)) return;

  int width = fullRange ? 3 : 2;
  if (p == PM_LOW) sprintf(reply, "%s%0*d*%02d", sign, width, deg, minute); else
  if (p == PM_HIGH) sprintf(reply, "%s%0*d*%02d:%02d", sign, width, deg, minute, (int)remaining); else
    sprintf(reply, "%s%0*d*%02d:%02d.%03d", sign, width, deg, minute, (int)(remaining/1000L), (int)(remaining%1000L));
}

bool Convert::atoi2(char *a, int16_t *i, bool sign) {
  size_t len = strlen(a);
  if (len == 0 || len > 6) return false;
  if (len == 1 && (a[0] == '+' || a[0] == '-')) return false;
  for (size_t l = 0; l < len; l++) {
    if (l == 0 && (a[l] == '+' || a[l] == '-') && sign) continue;
    if (a[l] < '0' || a[l] > '9') return false; 
  }
  long l = atol(a);
  if (l < -32768L || l > 32767L) return false;
  *i = l;
  return true;
}

bool Convert::atoi2(char *a, uint8_t *u, bool sign) {
  int16_t i;
  if (!atoi2(a, &i, sign) || i < 0 || i > 255) return false;
  *u = i;
  return true;
}

bool Convert::atol2(const char *a, int32_t *i, bool sign) {
  bool negative = false;
  if (*a == '+' || *a == '-') {
    if (!sign) return false;
    negative = *a == '-';
    ++a;
  }
  if (*a == 0) return false;
  const uint32_t limit = negative ? 2147483648UL : 2147483647UL;
  uint32_t value = 0;
  while (*a) {
    if (*a < '0' || *a > '9') return false;
    const uint32_t digit = *a++ - '0';
    if (value > (limit - digit)/10U) return false;
    value = value*10U + digit;
  }
  if (negative) *i = value == 2147483648UL ? (-2147483647L - 1L) : -(int32_t)value;
  else *i = (int32_t)value;
  return true;
}
              
bool Convert::atof2(const char *a, double *d, bool sign) {
  int16_t dc = 0;
  bool hasDigit = false;
  size_t len = strlen(a);
  for (size_t l = 0; l < len; l++) {
    if (l == 0 && (a[l] == '+' || a[l] == '-') && sign) continue;
    if (a[l] == '.') { if (dc == 0) { dc++; continue; } else return false; }
    if (a[l] < '0' || a[l] > '9') return false;
    hasDigit = true;
  }
  if (!hasDigit) return false;
  double value = atof(a);
  if (isnan(value) || isinf(value)) return false;
  *d = value;
  return true;
}

void Convert::stripNumericStr(char* s, bool trailingDecimal) {
  char* start = s;
  if (*start == '-' || *start == '+') start++;
  char* decimal = NULL;
  bool hasDigit = false;
  // Only simplify fixed decimal strings; preserve exponents and other formats.
  for (char* p = start; *p; p++) {
    if (*p >= '0' && *p <= '9') { hasDigit = true; continue; }
    if (*p == '.' && decimal == NULL) { decimal = p; continue; }
    return;
  }
  if (!hasDigit) return;

  if (decimal != NULL) {
    char* end = s + strlen(s);
    while (end > decimal + 1 && end[-1] == '0') {
      if (trailingDecimal && end == decimal + 2) break;
      *--end = 0;
    }
    if (end == decimal + 1) *decimal = 0;
  }
  // A fractional zero such as .000 still needs one digit after removing the dot.
  if (*start == 0) {
    start[0] = '0';
    start[1] = 0;
  }
  char* digits = start;
  while (digits[0] == '0' && digits[1] >= '0' && digits[1] <= '9') digits++;
  if (digits != start) memmove(start, digits, strlen(digits) + 1);
}

uint8_t Convert::packSeconds(float t) {
  if (t > 3600.0F) return 255;
  float f = 10.0F;                             // NaN defaults to code 10 (1 second)
  if (t <= 0.0162F) f = 0.0F; else             // Input <= 0.0162 s: code 0 (1/64 s)
  if (t <= 0.0313F) f = 1.0F; else             // Input (0.0162, 0.0313] s: code 1 (1/32 s)
  if (t <= 0.0625F) f = 2.0F; else             // Input (0.0313, 0.0625] s: code 2 (1/16 s)
  if (t <= 1.0F) f = 2.0F + t*8.0F; else       // Input (0.0625, 1] s: 0.125 s per code 3 to 10
  if (t <= 10.0F) f = 6.0F + t*4.0F; else      // Input (1, 10] s: 0.25 s per code 11 to 46
  if (t <= 30.0F) f = 26.0F + t*2.0F; else     // Input (10, 30] s: 0.5 s per code 47 to 86
  if (t <= 120.0F) f = 56.0F + t; else         // Input (30, 120] s: 1 s per code 87 to 176
  if (t <= 600.0F) f = 168.0F + t/15.0F; else  // Input (120, 600] s: 15 s per code 177 to 208
  if (t <= 3360.0F) f = 198.0F + t/60.0F; else // Input (600, 3360] s: 60 s per code 209 to 254
  if (t <= 3600.0F) f = 255.0F;                // Input (3360, 3600] s: code 255 (1 hour)
  if (f < 0.0F) f = 0.0F;
  if (f > 255.0F) f = 255.0F;
  return lroundf(f); // Round on the selected scale; adjacent scales can share a boundary code.
}

float Convert::unpackSeconds(uint8_t b) {
  float f = 1.0;
  if (b == 0) f = 0.015625F; else             // 1/64 second                              (0)
  if (b == 1) f = 0.03125F; else              // 1/32 second                              (1)
  if (b == 2) f = 0.0625F; else               // 1/16 second                              (2)
  if (b <= 10) f = (b - 2.0F)/8.0F; else      // 0.125 to 1 s, in 0.125 s steps           (3 to 10)
  if (b <= 46) f = (b - 6.0F)/4.0F; else      // 1.25 to 10 s, in 0.25 s steps            (11 to 46)
  if (b <= 86) f = (b - 26.0F)/2.0F; else     // 10.5 to 30 s, in 0.5 s steps             (47 to 86)
  if (b <= 176) f = (b - 56.0F); else         // 31 to 120 s, in 1 s steps                (87 to 176)
  if (b <= 208) f = (b - 168.0F)*15.0F; else  // 135 to 600 s, in 15 s steps              (177 to 208)
  if (b <= 254) f = (b - 198.0F)*60.0F; else  // 660 to 3360 s (11 to 56 min), 60 s steps (209 to 254)
  if (b == 255) f = 3600.0F;                  // 1 hour                                   (255)
  return f;
}


Convert convert;
