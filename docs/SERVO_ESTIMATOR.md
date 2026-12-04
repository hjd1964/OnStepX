# Setting Up Encoder Velocity Estimation

Use this after [Servo setup](SERVO_SETUP.md) has established stable scale,
direction, and motion. Verify measured velocity before increasing inner-loop
PI gains. Timing sources, blend equations, startup/reversal behavior, and tick
limits are in the [estimator reference](reference/ENCODER_VELOCITY.md).

## Establish the measurement scale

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

## Enable explicit settings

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
See [velocity-loop details](reference/SERVO_CONTROL.md#optional-dc-velocity-pi).

For first measurement checks, set runtime `Vel Kp` and `Vel Ki` to zero.
Feed-forward duty mapping remains active, as does the outer position loop.
Keep initial speed/duty limited and position feedback conservatively tuned.

## Adjust one measurement setting at a time

1. Start with the 10 ms window. A longer window can reduce count noise but
   adds delay. Confirm that the slowest speed supplies enough counts, or that
   the selected encoder supplies reliable period timing.
2. Set the blend for the timing source. More blend counts favor period timing
   longer; that can help clean low-speed edge timing and worsen irregular
   sampled/batched updates. See the [blend calculation](reference/ENCODER_VELOCITY.md#window-and-reciprocal-blend).
3. Choose a timeout longer than legitimate count gaps plus jitter. At 10
   counts/s, 300 ms allows about three nominal spacings; at 1 count/s it times
   out before the next count. A longer timeout also delays stop recognition.
4. Test a real stop and select the shortest usable timeout. Check the
   [tick limits](reference/ENCODER_VELOCITY.md#stop-timeout-and-tick-limits)
   before requesting seconds-long holds.

Position smoothing does not repair raw velocity noise. If slow counts require
too much delay for stable control, improve resolution/timing before raising PI.

## Verify before tuning PI

Use temporary, throttled diagnostics for measured counts/s; the ordinary servo
monitor shows commanded velocity percent. See
[diagnostic interpretation](reference/ENCODER_VELOCITY.md#diagnostic-interpretation).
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

[All setup guides](README.md)
