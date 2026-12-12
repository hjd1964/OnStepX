# Gregorian and Julian calendars

[Calendars.h](Calendars.h) defines `GregorianDate`, `JulianDate`, and the global
`calendars` converter. It depends only on Arduino types and performs no device
initialization, allocation, scheduling, or clock acquisition.

Gregorian dates carry year/month/day and decimal hours. Julian dates store
the day and decimal hours separately. Use `gregorianToJulian()` and
`julianToGregorian()` for date/time conversion; the `Day` variants do not
handle hours. The implementation is in [Calendars.cpp](Calendars.cpp).

Gregorian rules apply before as well as after the 1582 reform. Astronomical
year zero means 1 BCE; negative years continue that numbering. These are calendar
conversions, not timezone, UTC/UT1, leap-second, or clock-validity conversions.
Validate external strings through [Convert](../convert/README.md) and retain
the time-source's validity checks before using converted values.

Calendar boundary coverage is also exercised through the native
[GPS](../../../tests/check_gps_native.py) and
[DS3231](../../../tests/check_ds3231_native.py) checks for those consumers.
