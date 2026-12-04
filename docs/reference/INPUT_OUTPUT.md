# Sense State, ADC Units, and PWM Resources

For wiring and checks, use [Sense setup](../SENSING_NOTES.md) and
[Analog/PWM setup](../ANALOG_NOTES.md). This page covers the shared API and
state transitions behind those settings.

## Sense handles and trigger encoding

`sense.add(pin, initState, trigger)` registers an input and returns a 1-based
handle; zero indicates no usable registration. Capacity, allocation, input
mode, and packed-trigger validation can reject it. Forced entries retain
their channel position even when disabled/invalid, so use `isValid(handle)`
rather than assuming a nonzero handle contains an input.

The packed trigger contains an active-state bit, threshold, and hysteresis.
A nonzero threshold selects analog mode; zero selects digital mode. Input
initialization accepts INPUT, INPUT_PULLUP, or INPUT_PULLDOWN.

| Operation | Behavior |
| --- | --- |
| `isOn(handle)` | Polls and compares the filtered value, after runtime reversal, to the configured active level. |
| `changed(handle)` | Polls and consumes a change relative to its last observed interpreted value. |
| `stableMillis(handle)` | Time since the digital sample changed; zero for analog inputs. |
| `reverse(handle, state)` | Reverses interpretation without changing electrical configuration. |
| `poll()` | Services registered inputs and yields between them. |

### Digital filtering and startup

A changed raw digital sample restarts the stable-time clock. Only after the
sample remains stable for the configured hysteresis time does the filtered
state change. This requires continuing polling; it is not a hardware debounce
timer. Reset samples the pin immediately and seeds the filtered state and
stable clock, so startup does not wait a full debounce interval.

### Analog transitions and startup

Sense reads `analog.read10(pin)`. Poll sets HIGH at or above threshold plus
hysteresis, and LOW at or below threshold minus hysteresis. Inside the band
it retains the previous value. With zero hysteresis and an exact threshold
sample, both tests match and the later LOW assignment wins. Reset instead
initializes HIGH only when the first sample is strictly above threshold.
Threshold/hysteresis are bounded to the common 0-1023 range.

### Higher-level interpretation

`Axis::setHomeReverse()` layers home interpretation above Sense filtering.
Home search uses that result to choose its initial direction. Min/max inputs
sharing a pin are marked `commonMinMaxSense`; the limit layer relaxes their
interpretation unless `LIMIT_SENSE_STRICT ON` is selected. Check that option
against the mechanism's retreat behavior; see
[home motion](MOUNT_CONTROL.md#sensed-homing-and-coordinate-resets).

Park signals and worm indexes share filtering, but their consumers decide
what an accepted transition means. PEC adds minimum worm-travel spacing
before accepting another index. The separate Button helper also supports
range comparisons and button events; it is not the Sense state machine.

## ADC units

| Shared API | Result |
| --- | --- |
| `analog.read(pin)` | Native configured ADC range. |
| `analog.readf(pin)` | Normalized fraction, 0-1. |
| `analog.readV(pin)` | Best-effort input voltage conversion. |
| `analog.read10(pin)` | Voltage-normalized 0-1023 scale. |

The common threshold scale is independent of native ADC resolution.
An application's conversion must match its API units; a normalized fraction
is not a raw count or a calibrated engineering measurement. Reference voltage,
offset, scale, and the external measurement circuit still matter.

## PWM units and resource sharing

The shared layer supports native-range, normalized 0-1, and Q16 output APIs.
Auxiliary ANALOG_OUT controls use 0-255 before conversion to the configured
range. Servo output has a separate duty/velocity mapping.

`ANALOG_READ_RANGE` and `ANALOG_WRITE_RANGE` use `2^bits - 1` and must fit
platform limits. Frequency/resolution can be global or per pin; servo and
general outputs cannot request incompatible values on shared hardware.
ESP32 3.x PWM configuration is established before attachment rather than
changed dynamically during operation. See
[servo PWM budgeting](SERVO_CONTROL.md#encoder-throughput-and-pwm-resolution).

Sources: [Sense.cpp](../../src/lib/sense/Sense.cpp),
[Sense.h](../../src/lib/sense/Sense.h),
[Analog.h](../../src/lib/analog/Analog.h),
[Analog.cpp](../../src/lib/analog/Analog.cpp), and
[HAL analog capabilities](../../src/HAL/HAL_ANALOG.h).

[Advanced topics](README.md)
