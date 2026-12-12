# Input/output integration

For wiring and checks use [Sense setup](../setup/inputs.md) and
[threshold configuration](../../src/lib/sense/CONFIGURATION.md#analog-thresholds). Shared library contracts are maintained
beside their implementations:

| Topic | Technical reference |
| --- | --- |
| Sense registration, triggers, filtering, and startup | [Sense](../../src/lib/sense/README.md) |
| ADC units and PWM resource sharing | [Analog](../../src/lib/analog/README.md) |
| Native, expanded, and remote pin routing | [Extended GPIO](../../src/lib/gpioEx/README.md) |
| Button events and tone detection | [Button](../../src/lib/pushButton/README.md) |

## Higher-level interpretation

`Axis::setHomeReverse()` layers home interpretation above Sense filtering.
Home search uses that result to choose its initial direction. Min/max inputs
sharing a pin are marked `commonMinMaxSense`; the limit layer relaxes their
interpretation unless `LIMIT_SENSE_STRICT ON` is selected. Check that option
against the mechanism's retreat behavior; see
[home motion](mount-control.md#sensed-homing-and-coordinate-resets).

Park signals and worm indexes share filtering, but their consumers decide
what an accepted transition means. PEC adds minimum worm-travel spacing
before accepting another index. The separate Button helper also supports
range comparisons and button events; it is not the Sense state machine.

Auxiliary ANALOG_OUT controls use 0-255 before conversion to the configured
PWM range. Servo output has a separate duty/velocity mapping; see
[servo PWM budgeting](../../src/lib/axis/motor/servo/README.md#encoder-throughput-and-pwm-resolution).

## Auxiliary output configuration

Configure up to eight feature slots in `Config.h`; leave unused purposes OFF.
The circuit must be rated for the load: a processor control pin cannot supply
heater, lamp, or relay-coil power.

| Setting | Purpose |
| --- | --- |
| `FEATUREn_PURPOSE` | SWITCH, MOMENTARY_SWITCH, ANALOG_OUT, DEW_HEATER, or another supported purpose |
| `FEATUREn_NAME` | Display label |
| `FEATUREn_PIN` | Output pin or AUX for the pinmap assignment |
| `FEATUREn_ON_STATE` | Active electrical level |
| `FEATUREn_VALUE_DEFAULT` | Initial state or 0–255 adjustable level |
| `FEATUREn_VALUE_MEMORY` | Restore supported states after restart |
| `FEATUREn_TEMP` | Dew-heater temperature source |

Check inactive polarity and avoid competing pin assignments. Start with memory
OFF, verify OFF/ON electrically before attaching the load, then test the actual
output circuit. For ANALOG_OUT, check low/middle/high values. PWM duty is not a
measurement of voltage, current, or watts.

PWM frequency and resolution can share resources with other outputs, including
servo PWM. Make such changes at startup using accepted configuration values;
the [analog library](../../src/lib/analog/README.md) owns the units and constraints.
Remote auxiliary families are configured on the serving controller; the main
controller proxies them rather than enabling a duplicate local family.

[Advanced topics](README.md)
