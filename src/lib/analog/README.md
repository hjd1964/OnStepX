# ADC and PWM services

[Analog.h](Analog.h) exposes the global `analog` service. Call `begin()` to
prepare global ADC resolution and PWM range/frequency. `adcInit()` and
`pwmInit()` request pin-specific settings where the HAL supports them;
their handle variants cache the pin configuration for repeated operations.
Check initialization results and handle `idx` against `ANALOG_INVALID_IDX`.
Each configuration cache tracks up to 32 pins.

## ADC units

| API | Result |
| --- | --- |
| `read()` | Native configured ADC range. |
| `readf()` | Normalized fraction, 0-1. |
| `readV()` | Best-effort input voltage conversion. |
| `read10()` | Voltage-normalized 0-1023 scale used by Sense. |
| `readQ16()` | Normalized 0-65535 scale. |

Pin and handle overloads are declared in the header. A normalized fraction is
not a calibrated engineering measurement. Reference voltage, offset, scale,
and the external measurement circuit still matter. Reads execute in the caller;
this library does not schedule sampling or maintain measurement freshness.

## PWM units and resource sharing

`write(pin, uint32_t)` uses the configured native range; the float overload
uses 0-1, and `writeQ16()` uses 0-65535. Select the overload deliberately.
`pwmRange()` and `adcRange()` expose the configured scale.

`ANALOG_READ_RANGE` and `ANALOG_WRITE_RANGE` use `2^bits - 1` and must fit
[HAL capabilities](../../HAL/HAL_ANALOG.h). Frequency/resolution can be global
or per pin; servo and general outputs cannot request incompatible values on
shared hardware. ESP32 3.x PWM configuration is established before attachment
rather than changed dynamically during operation. Cache handles do not give
independent ownership of a shared peripheral.

OnStepX auxiliary ANALOG_OUT values use 0-255 before conversion. Servo output
has its own duty/velocity mapping; see
[servo timing and PWM](../axis/motor/servo/README.md#encoder-throughput-and-pwm-resolution).
For wiring and configuration use [Analog/PWM setup](../sense/CONFIGURATION.md#analog-thresholds).

Implementation: [Analog.cpp](Analog.cpp). Validate actual ADC voltage scaling
and PWM frequency/duty on the selected board when changing HAL settings.
