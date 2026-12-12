# MLX90614 sky temperature

Native, read-only SMBus driver shared by OCS and OnStepX. Enable it with
`WEATHER_SENSOR_CLOUD_MLX90614 0x5A`. A sensor already programmed with another
7-bit address can use that address instead; address zero (general call) is
rejected. The setting does not reprogram the device.

The default bus is `HAL_WIRE`. Define `WEATHER_SENSOR_CLOUD_MLX90614_WIRE` to
select another `TwoWire` object. The adapter retains the configured
`WEATHER_SENSOR_SAMPLE_PERIOD` (5 seconds by default) and priority 7.

Each read uses the SMBus read-word sequence: address/write, command, repeated
START, address/read, low byte, high byte and PEC, ending with STOP. The driver
checks CRC-8 polynomial 0x107, initial value zero, over both address bytes, the
command and both data bytes. Incomplete reads, I2C errors, incorrect PEC, zero
temperature words and the device's temperature-error flag yield an unavailable
sample. A failed command phase attempts a STOP before returning.

The MLX90614 supports 10..100 kHz SMBus. When `HAL_WIRE_CLOCK` is defined outside
that range, the transport temporarily selects the nearest supported clock for
its transaction and restores the configured clock afterward, including on
failure. Other configured sensors can continue using a faster bus. With no
configured clock, timing is left to the platform; callers must provide a
compatible bus. Individual Wire transfers remain synchronous and rely on the
platform's bus timeouts.

Initialization retains the existing 10 ms pause as a cooperative wait and probes
a read-only ID word with PEC checking. This does not require a valid temperature
while the device is starting. Each later poll reads completed object-temperature
channel 1 (RAM 0x07), converting with `raw * 0.02 - 273.15` Celsius. There are no
conversion waits or retry loops inside the poll callback. The environment layer
retains the previous -100..+100 C sky-temperature limits, per-metric timestamps
and configurable expiry. A failure invalidates sky temperature immediately
without refreshing its last-valid timestamp; valid later reads restore it.

The sensor stays in continuous conversion mode so its internal filtering keeps
running. The driver does not write EEPROM, change emissivity or filter settings,
or enter sleep/PWM modes. It supplies sky temperature only; package temperature
is not used as the outside-air temperature for cloud estimation.

The core (`Mlx90614.h`) is transport independent, with `begin()` and
`readSample()`. The Wire transport handles the repeated START and bus clock.
This is an original implementation from the
[Melexis MLX90614 datasheet](https://www.melexis.com/-/media/files/documents/datasheets/mlx90614-datasheet-melexis.pdf).

## Verification

The [shared regression suite](../README.md#verification) is maintained in OCS;
its harnesses are not bundled in this checkout.

Host checks include Melexis's published PEC example (address 0x5A, command 0x07,
word 0x3AD2, PEC 0x30), custom addressing, repeated START, STOP on command failure,
clock bounds/restoration, transfer faults, device error flags, validation and
cache expiry. Configured startup checks include other environment sensors.
Teensy 3.5/4.1 core checks cover both projects. Actual sensor and bus behavior
still need hardware verification.
