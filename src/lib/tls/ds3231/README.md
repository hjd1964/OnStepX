# Built-in DS3231 RTC

Selecting `TIME_LOCATION_SOURCE DS3231` uses OnStepX's own DS3231 driver.
No Makuna RTC library is needed for this clock. The same driver supports
`TIME_LOCATION_SOURCE_FALLBACK DS3231` when another time source is primary.
The DS3234 and SD3031 selections retain their existing external libraries.

The driver uses the Arduino core's `Wire` implementation through `HAL_WIRE`;
it has no processor-specific code. Existing pin assignments, I2C clock setup,
`TLS_CLOCK_SKEW`, PPS interpolation, bus-reset handling, and optional
`TLS_TIMELIB` synchronization remain available. TimeLib is only required when
that optional integration is explicitly enabled.

The native register implementation is in [Ds3231Rtc.cpp](Ds3231Rtc.cpp).
[TlsDs3231](DS3231.cpp) retains the common time-source interface and Gregorian /
Julian conversions. The caller owns shared-bus initialization and clock speed.

The implemented operations are the ones used by OnStepX:

- Start the oscillator without clearing evidence of lost time.
- Read a coherent seven-register date/time snapshot, supporting existing
  12-hour or 24-hour clocks and the century bit.
- Reject malformed BCD, impossible Gregorian dates, stopped-oscillator status,
  short reads, and failed I2C transfers without overwriting the caller's result.
- Finish each Wire transmission even after a short buffer write, so a core's
  transaction lock is not left held. A failed/partial time transfer cannot clear
  the oscillator-stop flag.
- Write a validated date/time in 24-hour format, then clear the oscillator-stop
  flag only after the full write succeeds, preserving alarm flags and 32 kHz
  configuration. A successful readback is required before the time source is ready.
- Configure the INT/SQW output for 1 Hz, retaining battery-backed SQW behavior.

The register representation covers 2000-2199; OnStepX's time source accepts
2018 onward, consistent with its existing minimum year on clock reads.
A lost-time flag requires setting UTC time again; merely starting the
oscillator or configuring PPS does not make the saved clock trustworthy.

With PPS enabled, the adapter brackets the I2C read with pulse snapshots and
uses the fraction at completion of the read. A pulse crossing the transfer
causes one fresh read, including the date at midnight. Lost lock or another
ambiguous transfer falls back to whole RTC seconds. Interpolation assumes the
selected PPS edge is aligned with the RTC second; verify this on hardware.

## Verification

`python tests/check_ds3231_native.py` exercises the actual register driver
against a fake Wire device. It covers BCD/calendar validation, leap and century
cases, 12/24-hour decoding, midnight rollover, oscillator validity, full writes,
alarm preservation, 1 Hz configuration, and bus/buffer failures.
It also runs the actual time-source adapter and calendar code, covering init,
set/get, failed updates, the 2018 minimum year, clock-skew rollover, optional
TimeLib/bus reset, I2C read latency, PPS rollover/retry and loss of lock. The
minimal Windows runner initializes C++ globals before the tests and reports
test-process failures in the console without Windows crash dialogs.

`python tests/check_ds3231_syntax.py` checks the adapter, chip driver, and site
integration using the available ESP32, RP2040, and RP2350 Arduino compilation
databases. Supply one or more `--compile-commands path/to/compile_commands.json`
arguments to select other installed cores. Makuna/TMCStepper include paths are
removed from these checks. Hardware RTC/battery/PPS verification is still needed.

Register behavior follows the
[Analog Devices DS3231 datasheet](https://www.analog.com/media/en/technical-documentation/data-sheets/ds3231.pdf).
