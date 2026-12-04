# Experimental Encoder Learning Setup

`LEARNING` is an experimental Axis1 RA servo filter for a repeatable component
of encoder measurement error. It is an advanced option after a stable
[servo setup](SERVO_SETUP.md), not a first remedy for poor tracking.

## Decide whether the measurement supports it

Start with filtering OFF and establish smooth feed-forward motion with stable
position control. Use an independent motion or sky measurement to distinguish
an encoder artifact from real motor, gearbox, or tracking error. A smaller
encoder residual alone does not prove better physical movement.

The intended case uses loose position feedback that does not strongly chase
the artifact. Tight PID can hide the useful residual or turn an encoder
measurement error into real motion. Do not change PID and learning settings
together when comparing results.

## Enable and compare

Set `AXIS1_SERVO_FLTR LEARNING`. Choose history/sampling settings that resolve
several cycles of the identified component; the defaults do not fit every
encoder. The [frequency/range reference](reference/ENCODER_LEARNING.md#configuration-and-frequency-range)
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
the [learning reference](reference/ENCODER_LEARNING.md). The feature still needs
hardware/sky validation for the fitted encoder and drive.

[All setup guides](README.md)
