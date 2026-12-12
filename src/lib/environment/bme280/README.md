# Built-in BME280 support

This driver implements Bosch BME280 initialization, factory calibration, and a
fresh forced-mode measurement with x1 oversampling on all three channels and
the IIR filter disabled. It needs only the Arduino core. Adafruit BME280,
Adafruit BusIO, and Adafruit Unified Sensor are not required for this sensor.
Other configured sensors can still need their own external libraries.

`Bme280` owns compensation and acquisition. `Bme280Wire` handles I2C at `0x76`
or `0x77`; `Bme280Spi` handles hardware SPI or software SPI in mode 3, including
the configurations used by OnStepX. Each instance owns its calibration data.
The driver is independent of either project's configuration and task manager.

The caller starts the I2C bus and sets its clock, then passes a cooperative
wait function, such as one that calls `tasks.yield(ms)`. No bus transaction is
held open while waiting. Reset and measurement status waits have a fixed retry
limit. The x1 conversion wait is 10 ms, followed by checked status and
configuration reads. Initialization verifies the settings by reading them back;
each sample also checks oversampling, sleep mode, the disabled filter and
four-wire SPI setting. Compensation preserves Bosch's integer `t_fine` for
pressure and humidity, including truncation toward zero below freezing.
Compensation follows sections 4.2 and 8.1 of the
[Bosch BME280 datasheet](https://www.bosch-sensortec.com/media/boschsensortec/downloads/datasheets/bst-bme280-ds002.pdf).

`capabilities()` advertises temperature, pressure, and humidity. `readSample()`
fills the common `Sample` type with Celsius, hPa/millibar, and relative humidity
percent from one eight-byte register burst. All channels share the conversion's
trigger timestamp, so a delayed cooperative wait cannot make old data appear
fresh or extend its configured maximum age. It
returns false and three NaNs for failed I2C
transactions, incomplete reads, timed-out conversions, reset/skipped data,
invalid calibration, or out-of-range temperature/pressure. Humidity is clamped
to 0–100 percent. SPI has no acknowledgement; identity, configuration, and
sample validation provide the available device checks.

The environment library uses separate outdoor and indoor instances, selected
by the WEATHER_SENSOR_ and THERMOSTAT_SENSOR_ settings, with a 30-second monitor period.
They acquire a fresh sample before publishing it, rather than publishing the
previous conversion and starting another one afterwards.

## Verification

The [shared regression suite](../README.md#verification) is maintained in OCS;
its harnesses are not bundled in this checkout.

`check_bme280.ps1` covers
compensation, both I2C addresses, signed humidity trimming, communication
failures, finite waits, hardware/software SPI, and the actual OCS adapters.
Software tests do not establish physical sensor or SPI timing performance.
