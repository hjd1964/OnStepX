# Configure, test, and tune a servo

Use this guide for an axis whose motor closes the position loop using encoder
feedback. It is different from a hobby servo controlled by position pulses.
Configure one axis at a time, with a way to remove drive power during first tests.

Complete the wiring, scale, direction, and basic tuning checks first.
[Velocity estimation](#verify-encoder-velocity) and [encoder learning](#evaluate-encoder-learning)
are optional later tasks in this same guide.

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

TMC servo modes using the chip's internal velocity generator require SPI
readback or both UART TX/RX, even with status reporting disabled.
The encoder-feedback PIO modes are different: they can configure the driver
through write-only SPI when register status is disabled. See
[PIO servo modes](README.md#tmc-pio-servo-modes).
Check [Serial setup](../../../../../docs/setup/connections.md) for port ownership and wiring.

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
[scale reference](README.md#feed-forward-and-position-feedback).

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
[Startup setup](../../../../../docs/operate/startup.md#first-time-origin-setup); a plausible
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
[calibration procedure](README.md#calibrate-one-dc-servo) before
enabling it. Remove calibration options when finished.

## Enable the optional DC velocity loop

The normal position loop works without the inner velocity loop. If you enable
`ENCODER_VELOCITY ON` and `SERVO_DC_VPID ON`, first verify measured speed using
[Velocity estimation](#verify-encoder-velocity). Then follow the
[inner-loop procedure](README.md#optional-dc-velocity-pi).
`DUAL_PID` does not enable that inner loop.

## Controller speed and timing

Check encoder count rate, PWM capabilities, task load, and stop behavior under
normal communications and the expected mechanical load. A faster CPU alone
cannot correct insufficient encoder resolution or transport delay. Platform
limits are in [Platform setup](../../../../../docs/setup/platform.md); detailed throughput/PWM
calculations are in the
[timing reference](README.md#control-timing).

Before normal use, check long/short moves, reversals, low-speed tracking,
clean stops, stable holding, and home/limits. Experimental
[encoder learning](#evaluate-encoder-learning) comes after a stable baseline.
Feed-forward, control-loop behavior, and parameter layout are explained in
[Servo control](README.md#feed-forward-and-position-feedback).

## Verify encoder velocity

Use this after the checks above have established stable scale,
direction, and motion. Verify measured velocity before increasing inner-loop
PI gains. Timing sources, blend equations, startup/reversal behavior, and tick
limits are in the [estimator reference](../../../encoder/VELOCITY.md).

### Establish the measurement scale

Calculate decoded counts/s at the slowest continuous motion and maximum slew:

```text
counts/s = decoded counts/degree x degrees/s
count spacing in seconds = 1 / absolute counts/s
counts per window = absolute counts/s x window_us / 1000000
```

For equatorial RA sidereal tracking, about 0.004178 degrees/s gives roughly
100 counts/s with 24000 counts/degree, or 10 counts/s with 2400 counts/degree.
Confirm the scale with known physical travel. Do not multiply an encoder's
already-decoded specification by four again.

### Enable explicit settings

In `Extended.config.h`, start with:

```cpp
#define ENCODER_VELOCITY ON
#define SERVO_DC_VPID ON
#define ENCODER_VEL_WINDOW_US 10000UL
#define ENCODER_VEL_STOP_US 300000UL
#define ENCODER_VEL_BLEND_COUNTS 4.0F
```

These are global build settings, not runtime axis parameters. Keep window,
timeout, and blend positive. Changing VPID changes the saved parameter layout;
reinitialize the affected axis settings and restore tuning deliberately.
See [velocity-loop details](README.md#optional-dc-velocity-pi).

For first measurement checks, set runtime `Vel Kp` and `Vel Ki` to zero.
Feed-forward duty mapping remains active, as does the outer position loop.
Keep initial speed/duty limited and position feedback conservatively tuned.

### Adjust one measurement setting at a time

1. Start with the 10 ms window. A longer window can reduce count noise but
   adds delay. Confirm that the slowest speed supplies enough counts, or that
   the selected encoder supplies reliable period timing.
2. Set the blend for the timing source. More blend counts favor period timing
   longer; that can help clean low-speed edge timing and worsen irregular
   sampled/batched updates. See the [blend calculation](../../../encoder/VELOCITY.md#window-and-reciprocal-blend).
3. Choose a timeout longer than legitimate count gaps plus jitter. At 10
   counts/s, 300 ms allows about three nominal spacings; at 1 count/s it times
   out before the next count. A longer timeout also delays stop recognition.
4. Test a real stop and select the shortest usable timeout. Check the
   [tick limits](../../../encoder/VELOCITY.md#stop-timeout-and-tick-limits)
   before requesting seconds-long holds.

Position smoothing does not repair raw velocity noise. If slow counts require
too much delay for stable control, improve resolution/timing before raising PI.

### Verify before tuning PI

Use temporary, throttled diagnostics for measured counts/s; the ordinary servo
monitor shows commanded velocity percent. See
[diagnostic interpretation](../../../encoder/VELOCITY.md#diagnostic-interpretation).
Compare against count change over a known interval at steady speed, then
through starts, stops, and reversals. Avoid logging every control cycle.

| Symptom | Check first |
| --- | --- |
| Estimate drops to zero while creeping | Count spacing, timeout, missing transitions, resolution. |
| Speed spikes between sampled changes | Transport batching, timing source, count density, blend. |
| Position looks smooth but speed is noisy | Raw encoder noise, quantization, timestamps; position filtering is separate. |
| Smooth but late response | Window, transaction/poll delay, and stop timeout. |
| Wrong sign or unstable reversal | Encoder reversal and motor/encoder agreement. |
| Lost counts at maximum speed | Throughput, interrupt blackout, filtering, electrical edges. |

Test lowest speed, maximum slew, both directions, stationary holding, and load
changes with normal network/accessory activity. Then raise `Vel Kp` cautiously,
add limited `Vel Ki`, and retune the outer position loop.

## Evaluate encoder learning

`LEARNING` is an experimental Axis1 RA servo filter for a repeatable component
of encoder measurement error. It is an advanced option after a stable
baseline established above. Diagnose poor tracking before trying this filter.

### Decide whether the measurement supports it

Start with filtering OFF and establish smooth feed-forward motion with stable
position control. Use an independent motion or sky measurement to distinguish
an encoder artifact from real motor, gearbox, or tracking error. A smaller
encoder residual alone does not prove better physical movement.

The intended case uses loose position feedback that does not strongly chase
the artifact. Tight PID can hide the useful residual or turn an encoder
measurement error into real motion. Do not change PID and learning settings
together when comparing results.

### Enable and compare

Set `AXIS1_SERVO_FLTR LEARNING`. Choose history/sampling settings that resolve
several cycles of the identified component; the defaults do not fit every
encoder. The [frequency/range reference](filter/Learning/README.md#configuration-and-frequency-range)
explains the spatial sampling and one-count floor.

Optional settings in `Extended.config.h` include:

```cpp
#define SERVO_LEARNING_CORRECTION_FRACTION 0.4F
#define SERVO_LEARNING_FREQUENCY_HZ OFF
```

OFF searches for a suitable component. A positive frequency selects that
frequency instead; choose it from measurements, not merely a visually pleasing
fit. Keep the correction fraction conservative and compare with filtering OFF
under the same gains, load, and tracking conditions.

Check actual motion/star tracking, not just the diagnostic residual. Disable
the filter if physical behavior worsens. Learning is cleared outside normal
tracking or when its reference becomes invalid; a loss of lock is not a reason
to increase gains or correction blindly.

Fit confidence, diagnostics, operating limits, and simulation results are in
the [learning reference](filter/Learning/README.md). The feature still needs
hardware/sky validation for the fitted encoder and drive.

## Continue

After stable motion and feedback checks, [establish the mount reference](../../../../../docs/operate/startup.md)
and [test a goto](../../../../../docs/operate/goto.md). Use [timing diagnosis](../../../../../docs/maintain/troubleshoot.md#investigate-irregular-motion)
if performance changes with communications or accessory load.

[Documentation home](../../../../../docs/README.md)
