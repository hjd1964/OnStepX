# Built-in BMP280 support

The native BMP280 driver supplies temperature and absolute pressure through
`environment`, independently for outdoor weather and the indoor thermostat.
It requires the Arduino core, Wire or SPI, and the shared task scheduler;
Adafruit BMP280, BusIO and Unified Sensor are not required for this sensor.
Other selected sensors can still require external libraries.

Existing sensor settings select I2C addresses 0x76 or 0x77:

```cpp
#define WEATHER_SENSOR_TP_BMP280 0x76
#define THERMOSTAT_SENSOR_TP_BMP280 0x77
```

For SPI, leave the corresponding I2C choice OFF and set
`WEATHER_SENSOR_TP_BMP280_SPI` or `THERMOSTAT_SENSOR_TP_BMP280_SPI` to the
chip-select pin. `SSPI_SHARED` selects software SPI using the shared SPI pins;
otherwise the driver uses hardware SPI transactions at 1 MHz in mode 3.

Each instance verifies the production chip ID (0x58), resets the sensor, reads
its own factory trimming and configures x1 temperature and pressure oversampling
with the IIR filter disabled. Initialization reads back the settings before
reporting success and leaves it asleep. Every 30-second
poll triggers one forced measurement, waits cooperatively for conversion, then
reads both channels in one six-byte burst. The sensor returns to low-power
sleep after each conversion, limiting self-heating between readings. Temperature
and pressure share the conversion's trigger timestamp; a delayed cooperative
wait cannot make old data appear fresh or extend its configured maximum age.
No conversion is left running for the next poll.

Reset and conversion status waits are bounded. Invalid calibration, failed or
incomplete I2C transfers, timed-out conversions, changed measurement settings
(including the filter and four-wire SPI setting),
skipped data and out-of-range results produce an invalid sample. SPI has no
acknowledgement, so identity, settings and sample checks detect available errors.
The environment layer invalidates those readings without refreshing their
last-valid timestamps and applies its configured maximum ages.

BMP280 advertises only temperature and pressure. Humidity can come from another
source or `setHumidity()` / `setThermostatHumidity()` when unassigned. If an
existing source already owns temperature, BMP280 can supply pressure alone.

Compensation follows section 8.1 of the
[Bosch BMP280 datasheet](https://www.bosch-sensortec.com/media/boschsensortec/downloads/datasheets/bst-bmp280-ds001.pdf).
`Bmp280` is bus independent. `Bmp280Wire` and `Bmp280Spi` reuse the checked
Bosch 280 transports also used by BME280, whose acquisition settings are unchanged.

## Verification

The [shared regression suite](../README.md#verification) is maintained in OCS;
its harnesses are not bundled in this checkout.

`check_bmp280.ps1` covers the datasheet reference values, distinct
calibrations, both I2C addresses, checked transfers, bounded waits, sleep mode,
hardware/software SPI and real outdoor/indoor adapters. The BME280 regression
and configured-source checks cover the shared transports and OnStepX consumer.
Hardware testing remains necessary for actual modules and bus timing.
