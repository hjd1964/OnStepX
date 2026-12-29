//--------------------------------------------------------------------------------------------------
// convert to/from C strings
#pragma once

#include <Arduino.h>
#include "../calendars/Calendars.h"

enum PrecisionMode {PM_LOWEST, PM_LOW, PM_HIGH, PM_HIGHEST, PM_UNKNOWN};

// Format one float; the caller must provide enough space for the full result.
// Fallback supports %f, width 0..99, precision 0..9, and %%; invalid formats return an empty string.
extern void sprintF(char *result, const char *source, double f);

class Convert {
  public:
    // MM/DD/YYYY to a Gregorian date (years 1..9999, hour set to zero).
    // Validates month lengths and leap years; leaves the result unchanged on failure.
    bool dateToGregorian(GregorianDate *value, const char *date);

    // convert timezone string  sHH:MM to double (in hours):
    // (also handles)           sHH
    // Leaves the input unchanged, and leaves the result unchanged on failure.
    bool tzToDouble(double *value, char *hm);

    // convert string in format as follows to double (in hours):
    // HH:MM           PM_LOWEST
    // HH:MM.M         PM_LOW
    // HH:MM:SS        PM_HIGH (DEFAULT) 
    // HH:MM:SS.SSSS   PM_HIGHEST
    // Rejects unsupported modes; leaves the input and result unchanged on failure.
    bool hmsToDouble(double *value, char *hms, PrecisionMode p);

    // convert string in format as follows to double (in hours):
    // HH:MM           PM_LOWEST
    // HH:MM.M         PM_LOW
    // HH:MM:SS        PM_HIGH (DEFAULT) 
    // HH:MM:SS.SSSS   PM_HIGHEST
    // automatically detects PrecisionMode
    bool hmsToDouble(double *value, char *hms);

    // convert string in format as follows to double (in degrees):
    // sDD:MM          PM_LOW
    // DDD:MM          PM_LOW
    // sDD*MM          PM_LOW
    // DDD*MM          PM_LOW
    // sDD:MM:SS       PM_HIGH
    // DDD:MM:SS       PM_HIGH
    // sDD:MM:SS.S to sDD:MM:SS.SSSS  PM_HIGHEST
    // Rejects unsupported modes; leaves the input and result unchanged on failure.
    bool dmsToDouble(double *value, char *dms, bool signPresent, PrecisionMode p);

    // convert string in format as follows to double (in degrees):
    // sDD:MM          PM_LOW
    // DDD:MM          PM_LOW
    // sDD*MM          PM_LOW
    // DDD*MM          PM_LOW
    // sDD:MM:SS       PM_HIGH
    // DDD:MM:SS       PM_HIGH
    // sDD:MM:SS.S to sDD:MM:SS.SSSS  PM_HIGHEST
    // automatically detects PrecisionMode
    bool dmsToDouble(double *value, char *dms, bool signPresent);
    
    // convert double (in hours) to string in format as follows:
    // HH:MM           PM_LOWEST
    // HH:MM.M         PM_LOW
    // HH:MM:SS        PM_HIGH, 
    // HH:MM:SS.SSSS   PM_HIGHEST
    // Rounds to the requested precision. Negative values require signPresent.
    // Unsupported modes, non-finite values, and integer field overflow return an empty string.
    // wrap24 wraps the rounded hour field for unsigned cyclic 24-hour values.
    void doubleToHms(char *reply, double value, bool signPresent, PrecisionMode p, bool wrap24 = false);
    
    // convert double (in degrees) to string in format as follows:
    // sDD:MM          PM_LOW
    // DDD:MM          PM_LOW
    // sDD*MM          PM_LOW
    // DDD*MM          PM_LOW
    // DDD:MM:SS       PM_HIGH
    // sDD:MM:SS.SSS   PM_HIGHEST
    // Rounds to the requested precision. Negative values require signPresent.
    // Unsupported modes, non-finite values, and integer field overflow return an empty string.
    void doubleToDms(char *reply, double value, bool fullRange, bool signPresent, PrecisionMode p);

    // Convert seconds from 1/64s to an hour into a packed byte, clamping to endpoints.
    // NaN uses the default of one second.
    uint8_t packSeconds(float t);

    // convert a packed byte into seconds with range from 1/64s to an hour
    float unpackSeconds(uint8_t b);

    // string to int with error checking
    bool atoi2(char *a, int16_t *i, bool sign = true);

    // string to byte with error checking
    bool atoi2(char *a, uint8_t *u, bool sign = true);

    // Decimal string to signed 32-bit integer; leaves the result unchanged on failure.
    bool atol2(const char *a, int32_t *i, bool sign = true);

    // decimal string to finite double; leaves the result unchanged on failure
    bool atof2(const char *a, double *d, bool sign = true);

    // Remove redundant zeros from fixed decimal strings; leave other formats unchanged.
    // trailingDecimal retains one fractional digit if the input has one.
    void stripNumericStr(char* s, bool trailingDecimal = false);

    PrecisionMode precision = PM_HIGH;

  private:

};

extern Convert convert;
