# Environment measurements

`Environment.h` is the shared measurement API for OCS and OnStepX. It replaces
OCS WeatherSensor and ThermostatSensor. Configure `WEATHER_SENSOR_...` sources
for outside measurements and `THERMOSTAT_SENSOR_...` sources for inside
measurements. Call `environment.init()` once after the application's input and
task setup; the library selects, initializes and schedules the configured sources.
The supported sensors use built-in drivers and require no external sensor libraries.

```cpp
#define WEATHER_SENSOR_TPH_BME280 0x76
#define THERMOSTAT_SENSOR_TPH_BME280 0x77
```

```cpp
#include "Environment.h"
using onstep::environment::environment;

environment.init();
float outside = environment.getTemperature();
float inside = environment.getThermostatTemperature();
float pressure = environment.getPressure();
float humidity = environment.getHumidity();
```

Each metric has its own source, value and last-valid timestamp. A temperature-only
sensor, humidity-only sensor and pressure-only sensor can supply one slot
together. A combined sensor fills only the metrics still unassigned. The first
successfully initialized source retains each metric; sources are not averaged
or used as automatic failover. Startup order is BME280, BMP280, BMP085, Si7021,
analog temperature, then DHT outdoors; indoors DHT precedes analog temperature.
Wind, rain, sky temperature and sky quality are independent outdoor metrics.

When no sensor owns a metric, supply it using `setTemperature()`, `setPressure()`,
`setHumidity()` or the explicit `setThermostatTemperature()`,
`setThermostatPressure()` and `setThermostatHumidity()` methods. Setters return
false for invalid values or metrics owned by a hardware source. Call `init()`
before setting external values. `getValue()` and `setValue()` also cover the
other metrics, with an optional `Slot::Indoor` argument.

All getters return `NAN` when there is no valid reading or its maximum age has
elapsed. `WEATHER_SENSOR_TIMEOUT` and `THERMOSTAT_SENSOR_TIMEOUT` configure
maximum ages in seconds (120 by default in the shared library), including
externally supplied values.
A value of zero disables expiry. Runtime code can also call
`environment.setMaxAge(Slot::Outdoor, 120000UL)` (milliseconds). After that call,
`environment.setExternalMaxAge(Slot::Outdoor, 86400000UL)` can give setter-supplied
values a separate lifetime; zero disables their expiry. OnStepX defaults outdoor
sensor readings to 1800 seconds (30 minutes) and client weather commands
`:SX9A/9B/9C` to 24 hours, timed separately from each metric's last update.
These OnStepX policies do not change other projects' defaults. Invalid hardware
samples invalidate their metrics immediately without refreshing the last-valid
timestamp. A valid sample automatically restores availability. `has()` reports
source capability even during a failure; `age()` reports seconds since the last
valid sample, or -1 if none has arrived.

Timestamps use monotonic milliseconds, so GPS/NTP clock changes have no effect.
Timestamp zero and counter rollover are supported. Intervals spanning a complete
32-bit millisecond counter period cannot be distinguished.

| Metric | Stored unit |
| --- | --- |
| Temperature, sky temperature | Celsius |
| Pressure | hPa / millibar, absolute |
| Humidity | Relative humidity percent |
| Wind speed | km/h |
| Rain | 1 wet, 2 warning, 3 dry |
| Sky quality | mag/arcsec^2 |

Physical adapters publish through `Source.h`, which claims complementary
capabilities and publishes timestamped `Sample` objects. Storage is fixed size
and does not allocate. Analog sources use the shared analog library with the
configured `ASENSEn_PIN` mapping; digital sources use `SENSEn_PIN`.

Native drivers are available for [BME280](bme280/README.md),
[BMP280](bmp280/README.md) (I2C or SPI),
[BMP085/BMP180](bmp085/README.md) (I2C at fixed address 0x77),
[Si7021/HTU21D](si7021/README.md) (I2C at fixed address 0x40),
[TSL2591](tsl2591/README.md) (I2C at fixed address 0x29),
[MLX90614](mlx90614/README.md) (SMBus, normally address 0x5A), and
[DHT11/DHT21/DHT22](dht/README.md) (GPIO on configured Sense inputs).
The barometer, humidity and TSL2591 drivers sleep or remain in standby between
acquisitions. The MLX90614 retains continuous conversion and internal filtering;
each poll reads completed object-temperature data with PEC checking.
The TSL2591 uses short priority-7 OnTask callbacks and returns between integration
checks. The TSL2591 uses `HAL_WIRE`, the common environment I2C bus.
Its hardware driver is implemented from the manufacturer's datasheet and returns
raw ADC counts with exposure metadata. The environment adapter uses our own
two-channel brightness estimate, with a measured optical zero point needed to
calibrate sky quality; see the TSL2591 documentation. The adapter supports
covered dark capture and an entered sky reference, with application-owned
persistence callbacks. It applies separate temperature response factors when
a valid nearby outdoor temperature is available. The correction uses an
estimated -10 C point below the plotted data and clamps temperatures to -10..50 C.
Si7021/HTU21D also returns between conversion checks and timestamps temperature
and humidity separately. Its indoor and outdoor bus overrides allow two fixed
address 0x40 devices on separate buses.
DHT uses one checked frame for both measurements, with a two-second startup
wait and minimum interval. Reception uses edge interrupts where available;
other pins use a bounded polling fallback with interrupts enabled.
The cup anemometer counts edges in an ESP IRAM-compatible interrupt handler and
configures its `SENSEn_PIN` with `SENSEn_INIT` (default `INPUT_PULLUP`) before
attaching the interrupt. Invalid input modes prevent startup. It
calculates wind speed in a short priority-7 callback. Each sample uses the actual
interval since initialization or the previous sample. The pulse counter is
snapshotted without clearing it; unsigned differences handle pulse and timer
rollover. Optional debounce accepts the first pulse and handles long idle gaps.
The Rev P wind source uses the shared analog library in a short priority-7
callback. It retains the existing calibration curve with consistent voltage
scaling across controllers. Valid values below the zero-wind baseline report
zero; nonfinite, out-of-range and ADC rail readings publish `NAN` without
refreshing the last-valid timestamp. Missing analog channels prevent startup.
The separate TMP output and software temperature correction are not used.
The analog rain source checks that its input exists and its thresholds satisfy
`0 <= LOW <= HIGH <= 1`. Its priority-7 callback accepts the complete normalized
0..1 range, including both ADC rails, and timestamps the completed analog read.
Nonfinite or out-of-range input invalidates rain without refreshing its
last-valid timestamp. Equal thresholds give wet/dry operation without a warning
band; otherwise readings at LOW are wet and readings at HIGH are warning.
Digital rain uses a private, fixed-storage `SenseInput` for its configured
`SENSEn_PIN`, with `SENSEn_INIT` and `SENSEn_ON_STATE` settings when provided
(otherwise `INPUT_PULLUP` and `LOW`). Invalid or disabled inputs prevent startup.
It consumes no global Sense handle and cannot accidentally read an axis input
in OnStepX. A short priority-7 callback checks the filter every 5 ms and publishes
timestamped wet/dry readings at `WEATHER_SENSOR_SAMPLE_PERIOD`; zero disables
sampling. Published samples obey normal environment expiry.
Outdoor and indoor analog temperature sources validate their `ASENSEn_PIN`
before claiming temperature. Each priority-7 callback reads once, timestamps the
acquisition, and passes the normalized 0..1 sample to its required
`WEATHER_SENSOR_T_ANALOG2DEGC(x)` or `THERMOSTAT_SENSOR_T_ANALOG2DEGC(x)` macro.
Nonfinite or out-of-range ADC data skips conversion and publishes `NAN`.
Converted values use the environment's -60..60 C range and per-slot expiry;
failures never refresh the last-valid timestamp. Valid rail readings are allowed.
Set `WEATHER_SENSOR_TPH_BME280_SPI` (or the thermostat equivalent) to a chip-select
pin for hardware SPI; `SSPI_SHARED` uses the configured software SPI pins instead.
Do not select both I2C and SPI for the same sensor and slot. BMP280 has equivalent
`WEATHER_SENSOR_TP_BMP280_SPI` and thermostat settings. Existing OnStepX `WEATHER`
enum configurations are accepted when the corresponding new setting is absent.
OnStepX keeps ambient temperature averaging in its application weather class;
expired or failed readings remain unavailable there too.

## Verification

The shared sensor regression suite is maintained in the OCS repository under
`tests/sensors`; those harnesses are not bundled in this OnStepX checkout.
Run them from the OCS root with its documented host/compiler prerequisites.
`check_readings.ps1`, `check_configured.ps1`, and `check_onstepx.ps1` cover the
measurement store, configured startup, and the OnStepX Weather consumer.
Driver READMEs describe the sensor-specific checks in that suite. Coverage
includes compensation, transports, complementary sources, setters, expiry,
and recovery. Actual sensors and bus timing still need hardware checks.

[OnStepX weather setup](../../../docs/setup/weather.md) owns mount configuration,
client updates, and serial queries. Other applications can consume additional
metrics and indoor sources through this same API.
