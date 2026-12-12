# Add weather and temperature sensing

Use an ambient sensor for air temperature, pressure, or humidity. Use a separate
probe for a focuser or optical surface. Check readings before enabling automatic
focus compensation or dew heating.

## Choose the measurements you need

| Sensor | Measurements |
| --- | --- |
| BME280 | Temperature, pressure, and humidity |
| BMP280 or BMP085/BMP180 | Temperature and pressure |
| Si7021/HTU21D or DHT11/DHT21/DHT22 | Temperature and humidity |
| DS18B20 probe or supported thermistor | Local probe temperature |

A BMP280 cannot measure humidity. Dew-point-based operation needs a valid
humidity source as well as temperature.

## Connect and configure an ambient sensor

Use the designated sensor connection and supply specified in the
[board guide](../hardware/README.md). Sensor modules can have different wiring
and voltage requirements even when they contain the same chip.

For a current configuration, select the fitted sensor in [Config.h](../../Config.h):

| Installed sensor | Setting |
| --- | --- |
| BME280 | `WEATHER_SENSOR_TPH_BME280`: `0x76` or `0x77`, matching its address |
| BMP280 | `WEATHER_SENSOR_TP_BMP280`: `0x76` or `0x77` |
| BMP085/BMP180 | `WEATHER_SENSOR_TP_BMP085 0x77` |
| Si7021/HTU21D | `WEATHER_SENSOR_TH_SI7021 0x40` |
| DHT family | Builder selects the connected input with `WEATHER_SENSOR_TH_DHT` and the model with `WEATHER_SENSOR_TH_DHT_TYPE` |

For example, a BME280 module set to address 0x76 uses:

```cpp
#define WEATHER_SENSOR_TPH_BME280 0x76
```

Leave unused sensor selections `OFF`. These drivers are built in; separate
Adafruit sensor libraries are unnecessary. For an SPI-connected module or a
custom combination, follow the [environment configuration reference](../../src/lib/environment/README.md).

Older examples use `WEATHER BME280_0x76`. That compatibility setting applies
only when the corresponding newer sensor setting is absent. An explicit newer
setting, including `OFF`, takes precedence. Update the newer setting in a
current configuration rather than adding the old example.

A supporting client can supply measurements that are not assigned to a hardware
sensor. Keep updates running: readings expire after 120 seconds by default,
controlled by `WEATHER_SENSOR_TIMEOUT`.

## Check ambient readings

1. Upload the configuration and check readings with the mount stopped.
2. Allow several samples; BME280/BMP280 normally sample every 30 seconds.
3. Compare temperature and humidity with a known measurement. Keep the sensor
   away from motor-driver and enclosure heat.
4. Compare pressure with local absolute pressure. A weather service's sea-level
   pressure is a different quantity.
5. Repeat with the equipment running normally.

Use the supporting website or client weather display. Missing or unavailable
readings are not zero measurements. Resolve implausible or missing values before
relying on compensation or heater control.

For optional terminal checks, `:GX9A#` reads ambient temperature,
`:GX9B#` pressure, `:GX9C#` humidity, and `:GX9E#` dew point.

## Add a focuser or dew-heater probe

Use the probe connection specified for the controller. A builder selects
`FOCUSER_TEMPERATURE` for a focuser probe and `FEATUREn_TEMP` for a dew-heater
probe. Confirm the physical probe being warmed is the one whose reading changes.

DS18B20 probes need Howard's DallasTemperature and its specified OneWire library;
see [firmware prerequisites](controller.md#install-the-needed-software).
Give probes explicit identifiers when they must keep their roles after restart.
Thermistors need parameters matching the fitted probe and resistor circuit;
check at more than one temperature. DS18B20 and thermistor backends cannot be
enabled together in one build.

Continue with [focuser setup](rotator-focuser.md) or
[dew-heater setup](accessories.md#dew-heaters-and-remote-boards).

[Documentation home](../README.md)
