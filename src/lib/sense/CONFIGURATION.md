# Connect and verify home and limit inputs

Use this guide for mount/accessory home and limit switches, park signals,
and worm-index inputs. Configure each input so its reported active state
matches the physical condition it represents.

## Assign the pin and active level

Axis settings select the electrical trigger and filtering. Pins are assigned
separately by the pinmap or the corresponding
`AXISn_SENSE_HOME_PIN`, `AXISn_SENSE_LIMIT_MIN_PIN`, and
`AXISn_SENSE_LIMIT_MAX_PIN` settings.

For a switch that closes to ground, an example is:

```cpp
#define AXIS1_SENSE_HOME (LOW | HYST(20))
#define AXIS1_SENSE_HOME_INIT INPUT_PULLUP
```

Use the input bias and HIGH/LOW level appropriate to the circuit. Check the
controller's voltage limits and common ground before connecting a powered
sensor. Home sensing also uses the input state to determine search direction;
confirm its state on both sides of the home transition.

Other shared Sense users include `LIMIT_SENSE`, `PARK_SENSE`, `PARK_SIGNAL`,
and `PEC_SENSE`. These settings have different jobs: a park-request signal is
not a physical parked-position indication. Enable only the inputs actually fitted.

## Add filtering only as needed

For a digital input, `HYST(20)` requires 20 milliseconds of observed stability
before accepting a changed state. More filtering can suppress chatter, but it
also delays a genuine limit indication. Check travel during that delay at the
intended speed.

## Analog thresholds

Use a threshold only on an analog-capable pin. For example:

```cpp
#define AXIS1_SENSE_HOME (HIGH | THLD(512) | HYST(20))
#define AXIS1_SENSE_HOME_INIT INPUT
```

`THLD` uses a common 0-1023 scale. This becomes HIGH at 532 or more and LOW
at 492 or less, retaining the last state between those levels. HIGH is active
in this example. Here `HYST(20)` is a margin in input counts, not milliseconds.
A zero threshold selects digital mode. ADC normalization and API units are in
the [Analog library](../analog/README.md#adc-units).

## Test before relying on the input

1. Build and upload with the actual pin assignments.
2. Activate and release the input while watching the relevant status indication.
   It must change in both directions with the correct meaning.
3. Check home-side interpretation before initiating a search; follow
   [Homing setup](../../../docs/operate/home.md).
4. Check each limit at low speed with room to stop, including allowed retreat
   from the limit. A shared min/max pin needs special attention to its recovery
   behavior; see the [shared-input reference](../../../docs/reference/input-output.md#higher-level-interpretation).
5. Repeat under normal motor and communications activity to reveal noise.

| Problem | Check first |
| --- | --- |
| Backward indication | HIGH/LOW choice, wiring, and any stored home-sense reversal. |
| No change | Pinmap, pin assignment, ground, input mode, and whether the input is fitted. |
| Flicker | Input bias, cable routing/noise, contact bounce, and a suitable small debounce. |
| Late stop | Filtering delay, speed, switch placement, and stopping distance. |
| Home searches the wrong way | Input state on each side of home and configured/stored reversal. |

Filtering boundaries, startup samples, reversal, and the library API are in the
[Sense reference](../../../docs/reference/input-output.md).

## Continue

Once indications match the physical inputs, [test home](../../../docs/operate/home.md)
or return to [axis motion checks](../../../docs/setup/mount.md#check-movement-and-reference).

[Documentation home](../../../docs/README.md)
