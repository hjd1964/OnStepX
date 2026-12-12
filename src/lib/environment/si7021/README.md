# Si7021 and HTU21D

Native I2C driver for the compatible Si7021 and HTU21D command sets, shared by
OCS and OnStepX. It replaces both Adafruit humidity sensor dependencies used by
the previous adapters. `USE_SI7021_LIBRARY` is no longer needed; either sensor
uses the same driver.

Enable an outdoor source with `WEATHER_SENSOR_TH_SI7021 0x40` or an indoor source
with `THERMOSTAT_SENSOR_TH_SI7021 0x40`. Each metric is claimed independently:
the driver can supply just humidity alongside a temperature/pressure sensor,
or just temperature alongside another humidity source.

Both sensors have fixed address 0x40. Two physical devices require separate
I2C buses or an external multiplexer. The default bus for both slots is
`HAL_WIRE`. Override `WEATHER_SENSOR_TH_SI7021_WIRE` or
`THERMOSTAT_SENSOR_TH_SI7021_WIRE` to select another `TwoWire` object, for example:

```cpp
#define WEATHER_SENSOR_TH_SI7021 0x40
#define WEATHER_SENSOR_TH_SI7021_WIRE Wire
#define THERMOSTAT_SENSOR_TH_SI7021 0x40
#define THERMOSTAT_SENSOR_TH_SI7021_WIRE Wire1
```

Initialization issues a soft reset, cooperatively waits 20 ms, preserves reserved
user-register bits, explicitly disables the heater and verifies configuration.
HTU21D soft reset can retain heater state, so resetting alone is insufficient.
Resolution is 14 bits for temperature and 12 bits for humidity.

Each acquisition uses no-hold commands (0xF3/0xF5) so the device releases the bus
during conversion. Short priority-7 OnTask callbacks run every 25 ms and return
between checks. Temperature is read after at least 55 ms and humidity after at
least 30 ms, covering the slower HTU21D temperature conversion and Si7021's
automatic temperature conversion following humidity. No runtime conversion wait
or 500 ms delay occurs inside a callback. Individual Wire transfers remain
synchronous and use the platform's bus timeouts.

The adapter starts a cycle every 30 seconds and acquires only the metrics it
owns. Each metric publishes with its own conversion-start timestamp, so delayed
polls cannot extend its maximum age. A failed temperature
command or frame does not suppress an independent humidity measurement. Both
sensors return to standby automatically between measurements, with the heater off.

Every measurement includes its CRC-8 checksum (polynomial 0x131, initial value 0).
The driver checks CRC before masking status bits, verifies measurement type and
checks that the heater and resolution settings remain correct. It uses the
reset-default bit 1 to reject all-zero configuration replies even when a zero
data frame has a matching zero CRC. Other reserved bits are preserved unchanged.
Temperature results outside the sensors' -40..125 C operating range are invalid.
It uses the datasheet conversion equations and clamps relative humidity to
0..100 percent.
Failed commands, incomplete frames, CRC/type errors and changed configuration
invalidate only the affected metric without refreshing its last-valid timestamp.
Late callbacks can read completed measurements; a 20-second per-conversion limit
rejects acquisitions delayed beyond that bound. Environment maximum-age rules
also apply.

The transport-independent core exposes `begin()`, `start(Metric)` and `poll()`
with `Pending`, `Ready` and `Failed` results. The bus transport and common
indoor/outdoor source adapter are separate from the core. This is an original
implementation from the manufacturers' protocols and conversion equations:

- [Silicon Labs Si7021-A20 datasheet](https://www.mouser.com/datasheet/2/368/Si7021-A20-519770.pdf)
- [MEAS HTU21D(F) datasheet](https://www.mouser.com/catalog/specsheets/HTU21D-7546367.pdf)

## Verification

The [shared regression suite](../README.md#verification) is maintained in OCS;
its harnesses are not bundled in this checkout.

Host checks cover command selection, CRC, type bits, heater state, conversion
timing, rollover, I2C faults, partial failures, complementary sources, recovery
and cache expiry. Teensy 3.5/4.1 core checks cover both projects and separate
indoor/outdoor buses. Actual sensors and wiring still need hardware verification.
