# Servo Motor Setup

Use this guide for an axis whose motor closes the position loop using encoder
feedback. It is different from a hobby servo controlled by position pulses.
Configure one axis at a time, with a way to remove drive power during first tests.

## Match the motor interface

| Driver family | What to check |
| --- | --- |
| `SERVO_PE` | Direction on PH1 and hardware PWM on PH2. |
| `SERVO_EE` | Hardware PWM on both PH1/PH2, one input per direction. |
| TMC stepper servo | Correct SPI/UART wiring, encoder feedback, motor-to-encoder scale, and fixed internal 256x microstep setup. |
| Serial/CAN drive | The drive's own configuration and the selected feedback/interface requirements. |

For a DC bridge, check supply, continuous/start/stall current ratings, logic
levels, current limiting, cooling, enable/fault wiring, and inactive/braking
behavior. GPIO supplies control signals, not motor current. Use native MCU pins
for PWM and encoder signals. Match `AXISn_SERVO_PH1_STATE` and
`AXISn_SERVO_PH2_STATE` to the actual bridge truth table.

TMC servo SPI requires MISO as well as MOSI, SCK, and CS. TMC2209 servo UART
requires both TX and RX capability, even with status reporting disabled.
Check [Serial setup](SERIAL_NOTES.md) for port ownership and wiring.

## Configure feedback and scale

Start with the selected `AXISn_DRIVER_MODEL`, actual `AXISn_ENCODER`,
`AXISn_SERVO_FEEDBACK DUAL_PID` or `PID`, and `AXISn_SERVO_FLTR OFF`.
Keep the other mount axis configured for its own installed hardware.

For a rotary encoder:

```text
counts per degree = decoded counts per encoder revolution
                  x encoder revolutions per axis revolution
                  / 360
```

Set `AXISn_COUNTS_PER_DEGREE` for rotary axes, or
`AXISn_COUNTS_PER_MICRON` for a focuser. Defaults can inherit the corresponding
STEPS scale; inspect the actual values. For quadrature AB, determine whether
the specification gives cycles or already-decoded counts. Multiply cycles by
four for full quadrature decoding; do not multiply decoded counts again.

For a stepper-based servo, also configure the motor-side `AXISn_STEPS_PER_DEGREE`
or `_STEPS_PER_MICRON`. The ratio between steps and counts couples motor
motion to encoder position. TMC stepper servos require
`AXISn_DRIVER_MICROSTEPS 256` and `AXISn_DRIVER_MICROSTEPS_GOTO OFF`.
A DC axis's coordinate scale follows encoder counts, not a fictitious microstep
resolution. Full configuration relationships are in the
[scale reference](reference/SERVO_CONTROL.md#feed-forward-and-position-feedback).

## Verify scale and both directions

1. Check encoder counts and sign with drive power limited or disabled as the
   mechanism permits. Compare a known physical movement with the reported angle.
2. Set `AXISn_ENCODER_REVERSE` if needed to correct feedback sign.
3. Make a very short, low-speed powered move and check motor direction.
   `AXISn_REVERSE` is a separate motor/axis direction setting.
4. Test Stop, reverse movement, and settled holding. Remove drive power if the
   axis runs away, oscillates, or moves unexpectedly.
5. Correct scale, wiring, and direction before increasing gains or speed.

An absolute encoder also needs its known physical origin. Follow
[Startup setup](STARTUP_AUTHORITY_NOTES.md#first-time-origin-setup); a plausible
encoder reading alone does not establish an accepted mount reference.

## Set output limits and tune

For DC drives, `AXISn_SERVO_DC_PWR_MIN` and `AXISn_SERVO_DC_PWR_MAX` set initial
PWM duty limits, not measured current, torque, or watts. Keep minimum duty
conservative so small corrections do not produce abrupt starts. Use a modest
initial slew rate and retain room for stopping.

Start with modest P, small I, and little/no D. Change one setting at a time.
The normal gains are `AXISn_PID_P`, `_PID_I`, and `_PID_D`; DUAL_PID also uses
`_PID_P_GOTO`, `_PID_I_GOTO`, and `_PID_D_GOTO` for slewing.

| Observation | Check or adjust after scale/direction are correct |
| --- | --- |
| Large lag or weak correction | Available output and a cautious increase in P. |
| Hunting/oscillation | Excess P or I, mechanical play, noise, and filtering lag. |
| Settled offset | A small amount of I. |
| Ringing after a stop | Reduce P or try a small amount of D while watching noise. |
| Abrupt tiny corrections | Minimum output, deadband, and mechanical breakaway behavior. |

A supporting SWS/website can change runtime parameters. Check their active
names/values after a build because saved values can override defaults.
Do not use target tolerance to hide unstable feedback or a wrong scale.

## Calibrate one DC servo

After basic direction and motion checks, optional DC calibration measures
breakaway/holding behavior. `CALIBRATE_SERVO_DC` and `CALIBRATE_SERVO_AXIS`
select it; enabling the chosen axis starts forward/reverse test motion.
Use a clear test area and read the
[calibration procedure](reference/SERVO_CONTROL.md#calibrate-one-dc-servo) before
enabling it. Remove calibration options when finished.

## Enable the optional DC velocity loop

The normal position loop works without the inner velocity loop. If you enable
`ENCODER_VELOCITY ON` and `SERVO_DC_VPID ON`, first verify measured speed using
[Velocity estimation](SERVO_ESTIMATOR.md). Then follow the
[inner-loop procedure](reference/SERVO_CONTROL.md#optional-dc-velocity-pi).
`DUAL_PID` does not enable that inner loop.

## Controller speed and timing

Check encoder count rate, PWM capabilities, task load, and stop behavior under
normal communications and the expected mechanical load. A faster CPU alone
cannot correct insufficient encoder resolution or transport delay. Platform
limits are in [Platform setup](PLATFORM_NOTES.md); detailed throughput/PWM
calculations are in the
[timing reference](reference/SERVO_CONTROL.md#control-timing).

Before normal use, check long/short moves, reversals, low-speed tracking,
clean stops, stable holding, and home/limits. Experimental
[encoder learning](SERVO_LEARNING.md) comes after a stable baseline.
Feed-forward, control-loop behavior, and parameter layout are explained in
[Servo control](reference/SERVO_CONTROL.md#feed-forward-and-position-feedback).

[All setup guides](README.md)
