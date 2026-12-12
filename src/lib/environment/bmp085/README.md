# Built-in BMP085 / BMP180 support

The native driver supplies temperature and absolute pressure through
`environment`. BMP180 is the function-compatible successor of BMP085; both use
the same register interface and fixed I2C address 0x77. The driver requires the
Arduino core and Wire, with cooperative waits supplied by the task scheduler.
Adafruit BMP085 and its dependencies are not required for these sensors.

The existing settings select the driver:

```cpp
#define WEATHER_SENSOR_TP_BMP085 0x77
// or, for the indoor thermostat:
#define THERMOSTAT_SENSOR_TP_BMP085 0x77
```

Configured sources use `HAL_WIRE`. Two separate modules at the fixed address
cannot share the same I2C bus without additional bus selection. The core and
`Bmp085Wire` support separate instances with their own calibration and Wire bus.

Initialization checks chip identity, resets the device and reads all eleven
big-endian factory calibration words. Zero/all-ones calibration words are rejected
as recommended by Bosch. The MB word is checked but not used by compensation.
The configured sources preserve ultra-high-resolution pressure sampling (OSS 3)
and their 30-second polling period. The standalone driver also accepts OSS 0-2.

Each acquisition starts a fresh temperature conversion, then a pressure
conversion using that temperature's compensation data. Maximum conversion waits
are rounded up to 5 ms for temperature and 5/8/14/26 ms for pressure according
to resolution, followed by bounded completion checks. Waits cooperate with the
task scheduler. The device returns to standby after its single-shot conversions;
no background measurements run between polls.

The driver publishes both channels together with the acquisition start
timestamp. A delayed cooperative wait cannot give old data a fresh timestamp
or extend its maximum age. A failed transfer, short read, conversion timeout, changed command,
invalid calibration or invalid compensated result leaves both outputs NaN.
The environment layer preserves last-valid timestamps during failure and applies
the configured maximum reading age. Humidity remains available to another source
or the corresponding setter; BMP085 can also supply pressure when another source
already owns temperature.

Compensation follows the fixed-point algorithm in section 3.5 of the
[Bosch BMP180 datasheet, hosted by SparkFun](https://cdn.sparkfun.com/datasheets/Sensors/Pressure/BMP180.pdf).
Wide intermediates, explicit signed rounding and divisor/range checks protect
against malformed input without signed overflow or shifts of negative operands.
Pressure is exposed in hPa and temperature in Celsius.

## Verification

The [shared regression suite](../README.md#verification) is maintained in OCS;
its harnesses are not bundled in this checkout.

`check_bmp085.ps1` checks the Bosch 15.0 C / 699.64 hPa reference,
all resolution modes, signed coefficients, separate calibration instances,
transfer errors, bounded waits, standby, failure recovery and both application
adapters. Configuration checks cover complementary humidity sensors, manual
humidity and expiry through the OnStepX consumer. Actual modules and bus timing
still require hardware testing.
