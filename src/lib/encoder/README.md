# Encoder services

[EncoderBase.h](EncoderBase.h) defines the shared `Encoder` interface when an
axis encoder is configured. Derived implementations supply quadrature, pulse,
sampled, serial-bridge, BiSS-C, and virtual encoder paths. The selected driver
owns acquisition; the servo consumer owns encoder-to-axis scale and reversal.

## Position, readiness, and errors

Call the selected encoder's `init()` and check its return, `ready`, and
`errorThresholdExceeded()` as appropriate. `read()` returns signed counts;
`write()` has driver-specific effects. `restoreOriginNative()` restores a saved
absolute origin in native counts; use `zeroAtCurrentPosition()` for calibration.
`isAbsolute()` reports
whether the hardware can provide position after boot. It does not by itself
establish the mount's physical reference or authorize rewriting its origin.
`isVirtual` identifies a synthesized encoder with no physical feedback.

`zeroAtCurrentPosition()` calibrates supported absolute encoders from a fresh
valid frame. BiSS-C calculates the origin in native counts before resolution
division, then clears the index and cached coordinates. A failed calibration
preserves the previous reference; unsupported drivers return false.

The base status monitor accumulates warnings/errors and compares errors over
a minute against `ENCODER_ERROR_COUNT_THRESHOLD` (default 20). Derived paths
can add device-specific failure checks. Initialization retains the status task
across retries. A count alone does not prove readiness or healthy communication.

Slow encoders can advertise `supportsTimeAlignedMotorSteps()` and capture a
supplied motor-step pointer at acquisition. Consumers must test
`hasMotorStepsAtLastRead()` before using that snapshot. This aligns commanded
position with a delayed reading without treating completion time as acquisition.

## Velocity and filtering

`readVelocityCps()` reports signed raw counts/second when velocity estimation is
enabled. Timing, sparse counts, reversal, stop detection, and numeric limits are
documented in [Velocity estimation](VELOCITY.md). `ENCODER_FILTER` transition
rejection is separate from servo position smoothing and can reject legitimate
fast edges if configured too aggressively.

Encoder-specific headers and [EncoderBase.cpp](EncoderBase.cpp) define the
actual acquisition costs. Verify maximum count rate, origin, direction, link
failures, and velocity on the fitted hardware. OnStepX setup and application
trust rules are in [Servo setup](../../../docs/setup/servo.md) and
[Startup authority](../../../docs/operate/startup.md).
