# DHT11, DHT21 and DHT22

Native GPIO driver shared by OCS and OnStepX. No external DHT library is needed.
The same frame supplies temperature and relative humidity; each slot claims only
the metrics still available, so DHT humidity can complement a temperature-only
or temperature/pressure sensor.

```cpp
#define WEATHER_SENSOR_TH_DHT 1
#define WEATHER_SENSOR_TH_DHT_TYPE DHT22
#define THERMOSTAT_SENSOR_TH_DHT 2
#define THERMOSTAT_SENSOR_TH_DHT_TYPE DHT11
```

These are Sense channel numbers, mapped through `SENSEn_PIN`, rather than raw
GPIO numbers. Each physical DHT needs its own input. Unavailable inputs and
unsupported device types prevent startup. The default type for each slot is
`DHT11`. Use the pull-up resistor required by the sensor/module and supply its
data line at a voltage supported by the controller; the internal pull-up alone
may be insufficient for the wiring.

The source waits two seconds after initialization before its first request and
enforces at least two seconds between requests. The normal interval is
`WEATHER_SENSOR_SAMPLE_PERIOD` (5 seconds by default); zero disables sampling. A priority-7
OnTask callback checks acquisition every 5 ms. The low start pulse uses
`tasks.yield()` for 20 ms on DHT11 or 2 ms on DHT21/22. It checks the actual pulse
duration and rejects an overshoot instead of accepting an invalid transaction.

On interrupt-capable pins, a CHANGE interrupt records and decodes pulse edges;
the callback returns while the sensor sends its frame. The ISR performs integer
operations only and its call path is annotated for ESP IRAM. On other pins,
reception polls for at most 10 ms, with an additional iteration limit and
interrupts left enabled. This fallback occupies the current callback while
receiving; interrupt latency or missed pulses can cause a rejected frame.
No path disables global interrupts for the full transfer.

The decoder validates the response handshake, all 40 data bits and the additive
checksum (the low byte of the sum of the first four bytes). This checksum is
different from the MLX90614 SMBus PEC. DHT11 uses separate integer/fractional
bytes; DHT21/22 use 16-bit tenths. Both signed temperature formats are decoded
according to the manufacturer documentation. Temperature and humidity are
checked independently for plausible ranges. A valid companion reading remains
usable if the other metric is out of range.

Both measurements carry the frame completion timestamp, including when OnTask
consumes the frame later. Completed frames delayed more than 20 seconds are
rejected. Missing sensors, timing errors, truncated frames and bad checksums
invalidate the owned metrics without refreshing their last-valid timestamps.
Reinitializing the GPIO driver discards any previous frame, including when the
new pin or model is invalid; a failed reinitialization cannot publish old data.
The environment's normal maximum-age rules still apply.

The pulse decoder, GPIO transport and common indoor/outdoor source adapter are
separate. This is an original implementation from Aosong's protocols:

- [DHT11 detailed manual V1.3](https://www.aosong.com/userfiles/files/media/DHT11-V1_3%E8%AF%B4%E6%98%8E%E4%B9%A6%EF%BC%88%E8%AF%A6%E7%BB%86%E7%89%88%EF%BC%89.pdf)
- [AM2301 / DHT21 manual](https://www.aosong.com/userfiles/files/media/AM2301%E8%A7%84%E6%A0%BC%E4%B9%A6-%E8%8B%B1%E6%96%87%E7%89%88%EF%BC%8820210407%EF%BC%89.pdf)
- [AM2302 / DHT22 manual](https://www.aosong.com/uploadfiles/2025/04/20250417105409216.pdf)

## Verification

The [shared regression suite](../README.md#verification) is maintained in OCS;
its harnesses are not bundled in this checkout.

Host checks cover all three formats, negative values, counter rollover,
handshake/pulse/checksum faults, truncated frames, interrupt capture, polling
fallback, startup, minimum interval, complementary sources, recovery and expiry.
Teensy 3.5/4.1 syntax checks cover both projects; an ESP8266 object check verifies
the interrupt call path's IRAM placement. Actual sensors and wiring still need
hardware verification.
