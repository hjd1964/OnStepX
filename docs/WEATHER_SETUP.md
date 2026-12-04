# Weather and Temperature Setup

Use an ambient sensor for temperature, pressure, and humidity, and a separate
probe where you need focuser or optical-surface temperature. Check readings
before relying on refraction compensation, focus compensation, or dew heating.

## Select an ambient sensor

Set `WEATHER` in [Config.h](../Config.h) to the actual sensor and interface:

| Sensor | I2C address 0x77 | I2C address 0x76 | SPI |
| --- | --- | --- | --- |
| Temperature, pressure, humidity | `BME280` | `BME280_0x76` | `BME280_SPI` |
| Temperature and pressure | `BMP280` | `BMP280_0x76` | `BMP280_SPI` |

For example, a BME280 at address 0x76 uses:

```cpp
#define WEATHER BME280_0x76
```

Install the corresponding Adafruit BME280 or BMP280 library and its required
dependencies. For I2C, connect the selected `HAL_WIRE` bus using the controller
pinmap, with a common ground and compatible supply/logic levels. Check the
module's address and avoid a conflict with another device on that bus.
For SPI, check `BMx280_CS_PIN` and the pinmap's SPI wiring.

A BMP280 does not measure humidity. Dew-point-based operation also needs a
valid humidity source. With `WEATHER OFF`, a supporting client can supply
ambient values; verify that they are actually being updated.

## Check ambient readings

1. Upload and check sensor initialization before motion.
2. Allow several samples while stopped, then compare temperature and humidity
   with known measurements. Keep the sensor away from controller/driver heat.
3. Check pressure against a local absolute-pressure measurement. A weather
   service's sea-level pressure is not the same quantity.
4. Check readings again with normal motors and communications active.

| Query | Reading |
| --- | --- |
| `:GX9A#` | Ambient temperature, degrees C. |
| `:GX9B#` | Pressure, hPa/mbar. |
| `:GX9C#` | Relative humidity, percent. |
| `:GX9E#` | Calculated dew point, degrees C. |

Unavailable/NaN values are missing measurements. Ambient temperature is
smoothed, and sensor polling can pause during busy motion, so a displayed
value need not reflect an immediate change. Resolve missing or implausible
readings before adjusting a controller that depends on them.

## Add a focuser or dew-heater probe

Use `FOCUSER_TEMPERATURE` for the focuser probe and `FEATUREn_TEMP` for a
dew-heater probe. Configure the fitted sensor rather than copying another
installation's identifier.

- For DS18B20 probes, check `ONE_WIRE_PIN`, bus wiring, and the required
  DallasTemperature library listed in
  [Ds1820.cpp](../src/libApp/temperature/Ds1820.cpp). Temporarily use
  `DEBUG VERBOSE` with an auto-assigned `DS1820` selection to list detected
  serial numbers. Assign explicit identifiers when probes must retain their
  physical roles, then restore normal debug settings.
- For thermistors, check the probe's assigned analog pin and the selected
  `THERMISTOR1_*` or `THERMISTOR2_*` resistance/temperature parameters.
  Inspect their [defaults](../src/Config.defaults.h) and add any required
  overrides to [Extended.config.h](../Extended.config.h). Check at more than
  one temperature.

Choose one probe family per build: DS18B20 and thermistor temperature backends
cannot be enabled together.

Continue with [Focuser setup](ROTATOR_FOCUSER_SETUP.md) or
[Dew-heater setup](AUXILIARY_SETUP.md). Start compensation or heater control
only after the correct physical probe is giving a usable reading.

[All setup guides](README.md)
