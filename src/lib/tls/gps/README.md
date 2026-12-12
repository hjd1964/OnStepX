# Built-in GPS NMEA support

`TIME_LOCATION_SOURCE GPS` uses OnStepX's native streaming NMEA parser;
TinyGPSPlus is no longer required. The parser has no processor-specific code,
heap allocation, or external dependencies. Existing serial, timeout, settling,
PPS, DUT1, and optional TimeLib settings remain available.

[GPS.cpp](GPS.cpp) keeps the common time/location-source interface and
[NmeaParser.cpp](NmeaParser.cpp) decodes the receiver's standard NMEA stream:

- RMC supplies an atomic UTC date/time and position snapshot. Its two-digit
  year is interpreted as 2000-2099, matching the previous parser. OnStepX
  accepts acquisition dates from 2018 onward.
- GGA supplies position and altitude in meters. Its time-only field does not
  replace the complete UTC snapshot, avoiding an old date/new time pairing
  at midnight. Without a usable altitude, the site elevation defaults to zero.
- GP, GN, GL, GA, GB/BD, and other standard two-letter talkers are accepted.
  Other checksum-valid standard sentences establish receiver presence but do
  not refresh the time or position. Binary and proprietary receiver messages
  are not decoded, and the driver sends no receiver-configuration commands.

Each accepted sentence needs its complete `*HH` checksum and CR or LF
terminator. The 160-byte fixed buffer accepts normal and extended-precision
RMC/GGA sentences. Bad checksums, truncated/oversized frames, malformed numeric
fields, impossible dates/times, and out-of-range coordinates cannot overwrite
the last good sample. A new `$` recovers from noise or an interrupted frame.

An RMC invalid status/no-fix mode, GGA zero fix quality, or acquisition samples
older than five seconds prevent readiness. Explicit fix loss or stale reception
restarts the stabilization interval. Once ready, polling continues to keep the
UART drained until the final time handoff. The complete sample is frozen before
waiting for a PPS edge; that handoff then closes the serial link and monitor task.
Freshness is checked before buffered input is drained, and explicit fix loss
resets readiness even when a recovery sentence follows in the same buffer.
The final time read enforces those same settling checks.
Startup drains serial immediately within a bounded two-second presence probe,
avoiding the old one-second unread backlog on small UART buffers.

The site applies time and location only after a successful handoff, preserving
elevation in meters. A fix lost during handoff can recover on a later monitor
check. A successful PPS read is accepted even when waiting for its edge takes
a full second. `GPS_TIMEOUT_MINUTES 0` disables the acquisition timeout.
On timeout the site calls the time source's `stop()` method, which closes the
GPS UART, stops polling and clears acquisition readiness. Repeated stops are
safe, and `init()` can start acquisition again. Cancellation during a yielded
PPS wait prevents that pending time read from publishing a result.

PPS association belongs only to the RMC sentence's paired date/time. GGA and
unrelated messages cannot reuse stale date-update flags to replace it. When a
usable pulse association is unavailable, the existing fraction/sample-age
fallback applies. UART polling continues while PPS is unlocked; if PPS is
configured, acquisition still waits for pulse synchronization before starting
its stabilization interval. This requires a recent pulse, rather than only the
ISR's cached lock flag, and a loss/relock generation change restarts settling.
The wait also handles a start at millisecond zero and counter wraparound.
GPS uses the common time/location-source DUT1 value set by `:SU`, for both PPS
and NMEA fallback time. GPS longitude is converted to OnStepX's west-positive
convention at the adapter boundary.

PPS waits yield to higher-priority cooperative tasks so motion/control work can
continue while awaiting an edge. Pulse association assumes the receiver sends
RMC for the preceding PPS second before the next edge, and UART is serviced
promptly. An entire sentence buffered across an edge has no on-wire arrival
timestamp in the generic serial interface; sentence checksums alone cannot
establish its pulse phase. Verify the receiver's NMEA/PPS timing on hardware.

Named hardware UARTs, configured RX/TX pins, `SERIAL_GPS_RXTX_SET`, and the
existing `HardSerial`/`SoftSerial` choices remain supported. Software serial
uses the selected core's implementation; an optional software-serial library
may still be required on cores that do not provide one. The normal hardware
UART path needs no GPS library. GPS plus a DS3231 fallback also needs no Makuna
RTC library.

## Verification

`python tests/check_gps_native.py` runs parser regressions plus the actual GPS
adapter and calendar code with mock serial/tasks/PPS services. It checks
checksums, streaming recovery, talkers, numeric and calendar validity, fixes,
freshness and millisecond wraparound, hemisphere/altitude handling, serial
lifecycle, midnight rollover, PPS association, and pulse-loss fallback. The
actual site handoff is tested too, including failed handoffs, meter-valued
elevation, disabled timeout, and a full-second PPS wait. Nonzero settling tests
cover buffered loss/recovery, reception gaps, stale PPS lock and relock. Timed
serial tests use a 64-byte FIFO with early and delayed receiver startup; DUT1
tests set both signs of the offset through the common base interface.
Further checks cover RMC crossing a pulse edge, a changed lock generation,
and pulse-sequence wrap. The runner also compiles the actual PPS implementation
and tests cooperative scheduling, edge/window timing, timeout, lock loss, and
microsecond-counter wrap; these do not rely on the adapter's PPS mock.
Cleanup tests check UART closure on timeout or failed task registration, repeated
stop calls through the common interface, reinitialization and cancellation
during a PPS handoff. Disabled timeout leaves acquisition running.
Failure to create either `gpsPoll` or the site's `gpsChk` task closes the UART
and stops acquisition. Site task creation failure also sets the TLS error so
normal fallback initialization can handle it. Tests exercise both allocation
failure paths and successful restart.

`python tests/check_gps_syntax.py` checks the parser, GPS adapter, and site
integration with ESP32, RP2040, and RP2350 Arduino compilation databases.
It excludes TinyGPSPlus, Makuna RTC, and TMCStepper include paths. Hardware
UART, PPS, RTC fallback, preconfigured pins, receive-only, optional TimeLib,
and disabled builds are covered; software serial is also checked on RP cores.
Use `--compile-commands path/to/compile_commands.json` for another installed
core, and `--profile name` for a focused configuration check. No physical
receiver or PPS accuracy measurement is established by these software checks.

Field/protocol reference:
[u-blox standard NMEA RMC/GGA interface description](https://content.u-blox.com/sites/default/files/documents/u-blox-F9-HPG-1.13_InterfaceDescription_UBX-21023318.pdf).
