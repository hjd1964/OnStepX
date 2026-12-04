# OnStepX Setup Guides

Start with [Controller setup](GETTING_STARTED.md), then configure the equipment
fitted to your telescope. The guides explain what to connect, which settings
to change, how to check the result, and what to do if it fails.

## First installation

1. Select the controller and upload a configuration matching your hardware.
2. Set up the [mount axes](MOUNT_SETUP.md), or follow the
   [servo guide](SERVO_SETUP.md) for encoder-feedback drives.
3. Confirm input indications, movement direction, position scale, and Stop
   before increasing slew speed.
4. Set date, time, site, and the physical position reference using
   [Startup and position reference](STARTUP_AUTHORITY_NOTES.md).
5. Test a short [goto](GOTO_NOTES.md), then establish
   [home](HOMING_NOTES.md) and [park](PARKING_NOTES.md) as fitted.
6. Restart and check the settings you expect to keep. See
   [Saved settings and upgrades](NV_NOTES.md).

## Set up your equipment

| What you want to do | Guide |
| --- | --- |
| Configure the controller, clock, and first connection | [Controller setup](GETTING_STARTED.md) |
| Set scale, direction, current, and speed for a stepper mount | [Mount axes](MOUNT_SETUP.md) |
| Set up an encoder-feedback or DC drive | [Servo motors](SERVO_SETUP.md) |
| Configure a rotator or focuser | [Rotator and focusers](ROTATOR_FOCUSER_SETUP.md) |
| Add switches, PWM outputs, or dew heaters | [Auxiliary features](AUXILIARY_SETUP.md) |
| Add ambient sensors or temperature probes | [Weather and temperature](WEATHER_SETUP.md) |
| Add a remote rotator, focuser, or accessory board | [CAN peripherals](CAN_NOTES.md) |
| Release and check mount brakes | [Mount brakes](BRAKE_NOTES.md) |

## Connect, calibrate, and operate

| Task | Guide |
| --- | --- |
| Connect a computer, GPS, TMC UART, or encoder bridge | [Serial connections](SERIAL_NOTES.md) |
| Check standalone, UART, or SPI motor-driver connections | [Stepper driver wiring reference](reference/STEPPER_DRIVER_WIRING.md) |
| Check home, limit, park, or worm-index inputs | [Sense inputs](SENSING_NOTES.md) |
| Understand analog thresholds and PWM output values | [Analog and PWM setup](ANALOG_NOTES.md) |
| Establish the mount's starting position | [Startup and position reference](STARTUP_AUTHORITY_NOTES.md) |
| Make gotos and check meridian-flip behavior | [Goto and alignment](GOTO_NOTES.md) |
| Set up home switches or return to home | [Homing](HOMING_NOTES.md) |
| Save park and resume after power-off | [Parking](PARKING_NOTES.md) |
| Record and save a worm-error correction | [PEC](PEC_NOTES.md) |
| Tune driver load measurement and stall detection | [StallGuard](SG_NOTES.md) |
| Tune low-speed encoder velocity measurement | [Velocity estimation](SERVO_ESTIMATOR.md) |
| Evaluate experimental encoder compensation | [Encoder learning](SERVO_LEARNING.md) |
| Choose a timing backend or enable RP PIO stepping | [Platforms and PIO](PLATFORM_NOTES.md) |
| Investigate timing delays | [Timing checks](ONTASK.md) |
| Back up, upgrade, or reset settings | [Saved settings](NV_NOTES.md) |

Settings normally go in [Config.h](../Config.h), with additional options in
[Extended.config.h](../Extended.config.h). Rebuild and upload after editing.
Saved runtime settings can override compiled defaults; check the active values
before repeating a configuration change.

## Technical reference

For command tables, algorithms, state transitions, control-loop details, and
timing constraints, use [Advanced topics and technical reference](reference/README.md).
The setup guides link directly to the relevant details when a task needs them.
