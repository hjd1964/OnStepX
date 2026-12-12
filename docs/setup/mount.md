# Configure and test mount axes

Use this guide for step/direction RA/Azimuth (axis 1) and Dec/Altitude (axis 2).
For encoder-feedback drives, use [Servo setup](servo.md).

## Select geometry and drivers

Set `MOUNT_TYPE` to the actual mount geometry in [Config.h](../../Config.h).
Configure `AXIS1_DRIVER_MODEL` and `AXIS2_DRIVER_MODEL` for the installed
drivers and their installed operating mode. Use the board's assembly settings;
the same driver chip can be wired for different modes.

Set each driver's tracking microsteps to the mode the hardware actually uses.
For an assembled controller, retain the builder's driver connections.
Use [Motor connection checks](driver-wiring.md) before powered tests.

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
[Platform setup](platform.md).

## Check movement and reference

1. Establish the starting reference described in
   [Startup setup](../operate/startup.md).
2. Make a short low-speed move on one axis. Confirm the expected direction;
   correct `AXISn_REVERSE` if needed.
3. Compare commanded and physical angular travel. Correct the scale or
   microstep configuration before testing long moves.
4. Test Stop and reverse movement. Investigate stalls, lost motion, binding,
   or driver faults before increasing speed.
5. Repeat on the second axis, then check both together with normal clients
   connected.

Configure physical switches using [Sense inputs](inputs.md). Set axis
travel bounds, horizon/overhead limits, and GEM meridian limits for the actual
installation. Software limits need valid position and time; they do not replace
physical clearance checks during initial setup.

If runtime axis settings are enabled, inspect their active values after a
firmware change. They can override the corresponding compiled defaults.

Continue with [Goto](../operate/goto.md), [Homing](../operate/home.md), and
[Parking](../operate/park.md). Add [StallGuard](stallguard.md) only after normal
movement works.

## Continue

Once both axes pass direction, scale, and Stop checks,
[establish the starting position](../operate/startup.md), then [test a goto](../operate/goto.md).

[Documentation home](../README.md)
