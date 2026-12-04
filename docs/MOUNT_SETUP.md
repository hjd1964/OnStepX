# Mount Axis Setup

Use this guide for step/direction RA/Azimuth (axis 1) and Dec/Altitude (axis 2).
For encoder-feedback drives, use [Servo setup](SERVO_SETUP.md).

## Select geometry and drivers

Set `MOUNT_TYPE` to the actual mount geometry in [Config.h](../Config.h).
Configure `AXIS1_DRIVER_MODEL` and `AXIS2_DRIVER_MODEL` for the installed
drivers. A standalone driver and its UART/SPI version are different choices;
selecting a configurable driver also requires its communications wiring.

Check STEP, DIR, ENABLE, mode, and fault pins against the controller pinmap.
Set each driver's tracking microsteps to the mode the hardware actually uses.
Use [Stepper driver wiring](reference/STEPPER_DRIVER_WIRING.md) for standalone,
UART, and SPI signal assignments, including the
[legacy/TMCStepper choice](reference/STEPPER_DRIVER_WIRING.md#legacy-or-tmcstepper-implementation)
for configurable TMC drivers.

## Calculate each axis scale

```text
steps per degree = full motor steps per revolution
                 x configured tracking microsteps
                 x motor revolutions per axis revolution
                 / 360
```

Set `AXIS1_STEPS_PER_DEGREE` and `AXIS2_STEPS_PER_DEGREE` separately. Include
all gearing. For example, 200 full steps, 16 microsteps, and a 144:1 reduction
give 1280 steps/degree. This example is a calculation, not a mount preset.

`AXISn_DRIVER_MICROSTEPS_GOTO` can select larger steps for faster slews on a
supported driver. The coordinate scale remains based on tracking microsteps.
Do not divide the configured steps/degree again for the goto mode.

## Set current and initial speed

Configure supported TMC current settings with `AXISn_DRIVER_IRUN`,
`AXISn_DRIVER_IHOLD`, and `AXISn_DRIVER_IGOTO`. These use peak milliamps;
convert an RMS specification before entering it. A standalone driver's current
may instead be set on the module. Match the motor, driver, and cooling limits.

Start with a modest `SLEW_RATE_BASE_DESIRED`. Check the acceleration and rapid
stop distances for the mechanism. Increase speed only after motion is reliable
under the intended load. Timer/backend limits are described in
[Platform setup](PLATFORM_NOTES.md).

## Check movement and reference

1. Establish the starting reference described in
   [Startup setup](STARTUP_AUTHORITY_NOTES.md).
2. Make a short low-speed move on one axis. Confirm the expected direction;
   correct `AXISn_REVERSE` if needed.
3. Compare commanded and physical angular travel. Correct the scale or
   microstep configuration before testing long moves.
4. Test Stop and reverse movement. Investigate stalls, lost motion, binding,
   or driver faults before increasing speed.
5. Repeat on the second axis, then check both together with normal clients
   connected.

Configure physical switches using [Sense inputs](SENSING_NOTES.md). Set axis
travel bounds, horizon/overhead limits, and GEM meridian limits for the actual
installation. Software limits need valid position and time; they do not replace
physical clearance checks during initial setup.

If runtime axis settings are enabled, inspect their active values after a
firmware change. They can override the corresponding compiled defaults.

Continue with [Goto](GOTO_NOTES.md), [Homing](HOMING_NOTES.md), and
[Parking](PARKING_NOTES.md). Add [StallGuard](SG_NOTES.md) only after normal
movement works.

[All setup guides](README.md)
