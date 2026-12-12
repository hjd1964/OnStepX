# Filtered digital and analog inputs

[Sense.h](Sense.h) defines the global registry and standalone
`SenseInput` objects. Consumers can own a private input without taking a global
handle; both use the same filtering implementation.
[Application configuration](CONFIGURATION.md) covers pin assignments, active
levels, debounce, and analog thresholds. The user guide covers
[switch checks](../../../docs/setup/inputs.md).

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

## Scheduling and ownership

There is no independent hardware debounce timer. The caller must continue polling;
`isOn()` and `changed()` also poll their input. The registry allocates entries on
registration, bounded by `SENSE_MAX` (default 8 unless the application overrides
it). Standalone `SenseInput` lifetime belongs to its caller. GPIO expansion can
add bus/cached-input latency; see [extended GPIO](../gpioEx/README.md).

For ADC units and scaling use [Analog](../analog/README.md).
For mount interpretation use [Input/output integration](../../../docs/reference/input-output.md), and
for wiring use [Sense setup](../../../docs/setup/inputs.md).
Implementation: [Sense.cpp](Sense.cpp).
