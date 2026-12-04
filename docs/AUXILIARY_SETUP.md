# Auxiliary Feature Setup

OnStepX supports up to eight auxiliary feature slots. Configure the slots in
[Config.h](../Config.h) for fitted switches, PWM outputs, dew heaters, or other
supported accessories. Set unused `FEATUREn_PURPOSE` values OFF.

## Assign one output first

| Setting | What to enter |
| --- | --- |
| `FEATUREn_PURPOSE` | `SWITCH`, `MOMENTARY_SWITCH`, `ANALOG_OUT`, `DEW_HEATER`, or another supported purpose. |
| `FEATUREn_NAME` | The label to display to the user. |
| `FEATUREn_PIN` | The actual output pin, or `AUX` to use its pinmap assignment. |
| `FEATUREn_ON_STATE` | The electrical level that activates the output. |
| `FEATUREn_VALUE_DEFAULT` | Initial OFF/ON state, or a 0-255 value for analog output. |
| `FEATUREn_VALUE_MEMORY` | Whether supported feature states are restored after restart. |
| `FEATUREn_TEMP` | Fitted temperature source for a dew-heater feature. |

Use an appropriate driver circuit for the load. A GPIO control pin is not a
power output for a heater, lamp, camera, or relay coil. Match inactive levels
and avoid assigning the same pin to unrelated equipment.

## Check output behavior

1. Leave memory OFF while establishing the expected startup state.
2. Build, upload, and check the feature name and available control.
3. Check OFF and ON electrically before attaching the load, then test with the
   actual output circuit.
4. For `ANALOG_OUT`, check low, middle, and high values. The 0-255 control is
   a logical output level; PWM duty is not a measurement of current or watts.
5. Restart and check startup behavior before enabling value memory.

Stored ON states can reenergize equipment after restart. Record the settings
you expect to retain; see [Saved settings](NV_NOTES.md).

## Dew heaters and remote boards

For a dew heater, select the fitted temperature sensor and confirm a plausible
reading before adjusting heater behavior. Check the load driver and available
power independently of the displayed output value.
Use [Weather and temperature setup](WEATHER_SETUP.md) to check ambient
humidity/dew point as well as the fitted probe.

If these features live on a remote board, use [CAN setup](CAN_NOTES.md). The
main controller proxies the remote feature family; it must not configure an
additional local copy of that family.

For threshold sensing and PWM resolution, see [Analog and PWM](ANALOG_NOTES.md).
Command discovery and per-purpose reply formats are in the
[auxiliary command reference](reference/COMMAND_REFERENCE.md#auxiliary-features).

[All setup guides](README.md)
