# Rotator and Focuser Setup

The local rotator is axis 3. Focusers 1 through 6 use axes 4 through 9.
Enable only axes with installed drivers and mechanics. For CAN-connected
accessories, follow [CAN setup](CAN_NOTES.md) instead of configuring a second
local copy on the mount controller.

## Configure the axis

For local step/dir connections, see
[Stepper driver wiring](reference/STEPPER_DRIVER_WIRING.md).

| Setting | What to enter |
| --- | --- |
| `AXISn_DRIVER_MODEL` | The installed step/dir or supported servo driver. |
| `AXIS3_STEPS_PER_DEGREE` | Rotator motor steps per degree, including gearing and microsteps. |
| `AXISn_STEPS_PER_MICRON` | Focuser motor steps per micrometer of travel. |
| `AXISn_REVERSE` | Direction confirmed by a short move. |
| `AXISn_DRIVER_MICROSTEPS` | The tracking/normal microstep setting used by the driver. |
| `AXISn_LIMIT_MIN`, `AXISn_LIMIT_MAX` | Permitted physical travel; rotator limits use degrees, focuser limits use millimeters. |
| `AXISn_SLEW_RATE_BASE_DESIRED` | Initial travel speed; rotator uses degrees/s, focusers use micrometers/s. |
| `AXISn_SENSE_HOME` / `AXISn_SENSE_LIMIT_*` | Enabled input levels, with separately assigned pins. |

For a linear stepper drive:

```text
steps per micron = full motor steps/revolution x microsteps x motor reduction
                 / output travel per revolution in micrometers
```

For a servo, configure the encoder counts scale as well as any motor-side step
scale; see [Servo setup](SERVO_SETUP.md). Do not substitute motor microsteps for
decoded encoder counts.

## Establish travel and direction

1. Start away from an endpoint and use a short, low-speed manual move.
2. Confirm physical direction and measured travel against the commanded amount.
3. Test Stop, reverse travel, and fitted home/limit inputs.
4. Establish the accessory's position reference before relying on its software
   travel limits. Leave room for focuser hard stops and rotator cable wrap.
5. Check a longer move and return to a known position. Repeat after restart.

Use [Sense setup](SENSING_NOTES.md) for switch polarity and filtering. A larger
filtering delay can postpone a real endpoint indication.

## Temperature and idle power

`FOCUSER_TEMPERATURE` selects a supported thermistor or DS18B20 identifier.
Check the displayed temperature against a known measurement before enabling
temperature-based operation. Identify the actual fitted sensor rather than
copying another installation's identifier.
See [Weather and temperature setup](WEATHER_SETUP.md) for probe checks.

`AXISn_POWER_DOWN` can release a driver after idle time. Check that the mechanism
holds its position without power and that resumed movement remains repeatable.

With [PIO stepping](PLATFORM_NOTES.md#enable-rp2040--rp2350-pio-stepping), count
all configured local step/dir motors against the RP2040 four-motor or RP2350
six-motor capacity.

[All setup guides](README.md)
