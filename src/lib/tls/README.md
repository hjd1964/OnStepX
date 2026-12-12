# Time and location sources

[Tls.h](Tls.h) selects configured RTC, GPS, NTP, and Teensy sources plus PPS
support. [TimeLocationSource](TlsBase.h) defines initialization, readiness,
date/time get/set, optional site, restart/stop, polling, and PPS hooks.
It is enabled when `TIME_LOCATION_SOURCE` is not OFF. Individual implementations
own their bus/port dependencies and acquisition state.

Initialize the selected source and check both the result and `isReady()`.
`get(JulianDate&)` returns whether current time was obtained. A source existing
or its oscillator running does not establish valid saved time. Source adapters
convert hardware formats through [Calendars](../calendars/README.md). The
interface labels stored application time UT1. GPS and NTP apply `DUT1` when
converting UTC; RTC adapters use their stored time. The base interface does
not perform that conversion itself. The source does not own timezone
interpretation or mount trust.

| Source | Implementation / reference |
| --- | --- |
| DS3231 | [Native register driver, validity, PPS](ds3231/README.md) |
| GPS | [Native NMEA parser, acquisition, and port lifecycle](gps/README.md) |
| DS3234 | [SPI RTC adapter](ds3234/DS3234.cpp) |
| SD3031 | [I2C RTC adapter](sd3031/SD3031.cpp) |
| NTP | [Network acquisition](ntp/NTP.cpp) |
| Teensy | [Built-in clock adapter](teensy/Teensy.cpp) |

[PPS.h](PPS.h) and [PPS.cpp](PPS.cpp) handle pulse timing and rate correction.
PPS provides timing, not a calendar or geographic fix. Native input capture,
interrupt latency, selected edge, and alignment with the source's second all
matter. Shared buses and timer resources must be coordinated with other users.

The native DS3231 and GPS READMEs link their available host and syntax checks;
actual oscillator accuracy, PPS alignment, and acquisition need hardware checks.
OnStepX source selection, fallback, startup readiness, and site/position behavior
belong in [Controller setup](../../../docs/setup/controller.md) and
[Startup authority](../../../docs/operate/startup.md).
