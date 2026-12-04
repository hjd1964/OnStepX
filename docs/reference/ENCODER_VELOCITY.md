# Encoder Velocity Estimation Internals

Use [Velocity estimation setup](../SERVO_ESTIMATOR.md) for scale calculations,
initial settings, measurement checks, and tuning. This page explains the
estimator's timing sources, blending, transitions, and numeric limits.

## Timing sources

Interrupt-based `AB`, `CW_CCW`, `PULSE_DIR`, and `PULSE_ONLY` paths timestamp
accepted transitions and accumulate counts. `PULSE_ONLY` infers direction.
Sampled paths such as `AB_ESP32`, BiSS-C, `KTECH_IME`, and `SERIAL_BRIDGE`
timestamp detected count changes instead of individual physical edges.
Transport delay, batching, and poll jitter therefore affect their reciprocal
period estimate. A path without timing updates can use count differences
between timed servo polls instead.

Zero-count sampled reads retain the timing baseline until a count changes.
One change every 100 ms yields an inferred 10 counts/s even with 1 ms polling;
the final poll interval is not treated as the whole count period. This avoids
systematically overstating speed between sparse updates but cannot recover
the actual physical transition time.

## Window and reciprocal blend

The count-window estimate divides count change by actual elapsed time when
a read reaches `ENCODER_VEL_WINDOW_US`. It is not an independent periodic
interrupt. A 10 ms request read at 9.5 ms intervals updates after 19 ms.
The established result is held between updates, subject to stop detection.

When a period estimate is valid, a window update combines them as:

```text
a = clamp(abs(count change) / ENCODER_VEL_BLEND_COUNTS, 0, 1)
velocity = a x count-window velocity + (1 - a) x period velocity
```

Without a valid period, the count-window estimate is used directly. At the
default blend count 4, one count contributes 25% count-window weight and four
counts contribute 100%. An ideal 10 ms window reaches that point at 400 counts/s;
actual elapsed windows move the crossover. The parameter is a count threshold,
not a smoothing time constant.

Raw encoder information feeds velocity before position filtering. Increasing
position smoothing does not smooth this path. Transition rejection through
`ENCODER_FILTER` is separate and can discard legitimate high-rate edges.

## Starts, reversals, and fallback

An edge-period estimate needs successive transitions in the same direction.
The first reverse edge clears the old period; the second establishes a new
one. Count windows remain available, including windows spanning a reversal.
A sampled path needs a baseline and a later change. After an observed stop,
the first new count starts fresh period timing and the next establishes it;
idle time is excluded, including across a microsecond-clock wrap.

An initial `NaN` can mean insufficient timing information. Once initialized,
an established zero estimate means zero speed and does not select fallback.
If native velocity is unavailable, `ServoMotor::poll()` uses successive raw
encoder positions and elapsed poll time. Its baseline stays current while
native velocity is usable, avoiding old motion on a switch to fallback.
First/same-timestamp reads report zero; count changes at the same timestamp
carry into the next timed interval.

## Stop timeout and tick limits

The configured stop timeout is converted to `HAL_FAST_TICKS` and capped at
`0x7FFFFFFF` ticks:

```text
maximum timeout seconds = 2147483647 / HAL_TICKS_PER_SECOND()
```

This is about 3.58 s at 600 MHz, 8.95 s at 240 MHz, or 2147 s at 1 MHz.
Inspect [HAL_FAST_TICKS.h](../../src/HAL/HAL_FAST_TICKS.h); CPU clock alone
does not identify the active tick source. Oversized timeout settings cannot
extend this cap, and the 32-bit clock does not represent arbitrary edge gaps.

Sampled encoders also require inferred ticks per count to fit 32 bits. A long
interval exceeding that range makes the reciprocal estimate unavailable,
leaving count-window velocity. At 600 MHz, one count over more than about
7.16 s exceeds the range; multiple counts over that interval can still give
a representable per-count period. This avoids wrapping a long pause into a
false high speed but retains low-count window quantization.

## Diagnostic interpretation

`encoder->readVelocityCps()` reports raw signed encoder velocity.
`ServoMotor::poll()` applies encoder reversal to its local `encoderVelocity`.
The `:GXS1#` monitor exposes position error and normalized commanded velocity,
not direct measured speed; it cannot alone validate the estimator.

Use throttled diagnostics to compare estimated counts/s with independent
count change over a known interval. Include starts, stops, reversal, sparse
counts, timer wrap, and normal communications load. An apparently smooth
position trace does not establish accurate velocity timing.

Sources: [EncoderBase.cpp](../../src/lib/encoder/EncoderBase.cpp),
[EncoderBase.h](../../src/lib/encoder/EncoderBase.h), and
[Servo.cpp](../../src/lib/axis/motor/servo/Servo.cpp).

[Advanced topics](README.md)
