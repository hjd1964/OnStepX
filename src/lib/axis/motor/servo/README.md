# Servo Control and Calibration

Start with [Servo setup](../../../../../docs/setup/servo.md). This page covers control-loop
coupling, optional DC calibration, parameter layout, and timing budgets.
[Configuration and tuning](CONFIGURATION.md) covers hardware interfaces,
feedback scale, velocity checks, and experimental learning.

## Feed-forward and position feedback

The position controller produces a velocity correction in encoder counts/s.
Requested motion supplies feed-forward velocity; feedback does not have to
generate all movement from position error.

```text
requested motion --------------------------+
target - encoder -> position PID ----------+-> velocity command
                                                  |
                          acceleration / deadband / reversal delay
                                                  |
                               duty mapping or optional velocity PI
                                                  |
                                           driver -> motor
                                                       |
                          position and velocity <--- encoder
```

TMC stepper servos convert the combined command to motor velocity using the
counts-to-steps coupling. Its default is motor steps/degree divided by encoder
counts/degree, or the corresponding per-micron ratio for focusers. It is also
a runtime axis parameter. The fixed internal 256x microstep mode is independent
of encoder resolution; the required configuration is in the setup guide.

DC drivers map commanded velocity to duty using the axis maximum with 10%
headroom. Minimum/maximum motor-power parameters constrain duty, not current
or torque. Reported servo velocity percent is normalized commanded velocity,
not measured speed or applied duty.

Runaway protection requires three consecutive safety checks, about one second
apart, with increasing absolute position error at 90% or more commanded velocity.
`SERVO_SAFETY_RUNAWAY_DEADBAND` defaults to 2 encoder counts per check: growth
must exceed that amount to count toward shutdown. Set it to 0 for the previous
behavior. Increasing it also ignores slower divergence, so keep it small relative
to the encoder resolution. Stall and oscillation checks are independent.

`DUAL_PID` selects tracking/goto gains for the outer position loop.
`AXISn_PID_SENSITIVITY` controls their transition. It does not enable the
optional inner velocity loop. Target tolerance governs arrival; driver zero
deadband suppresses small velocity commands; reversal protection holds output
at zero during a direction change. These act at different stages and do not
replace one another or compensate for backlash.

## Optional DC velocity PI

`ENCODER_VELOCITY` defaults OFF. Unless explicitly set, `SERVO_DC_VPID` follows
it. These global build options apply to applicable DC axes; explicitly setting
VPID OFF retains estimation while using ordinary duty mapping. Estimator
behavior is described in [Encoder velocity](../../../encoder/VELOCITY.md).

The inner loop normalizes commanded and measured counts/s against the driver's
maximum. It projects measured velocity onto the commanded direction, adds
feed-forward, proportional error correction, and a bounded integral, then clips
the result to 0-1. Nonzero output maps into the configured minimum/maximum duty
range; zero selects inactive outputs. It has no derivative or current loop.

| Runtime parameter | Default | Range / interpretation |
| --- | ---: | --- |
| `Vel Kp` | 0.2 | 0-10, normalized velocity proportional gain. |
| `Vel Ki` | 0.5 | 0-10, integral gain using elapsed seconds. |
| `Vel Imax` | 0.2 | 0-1, maximum absolute integral contribution before duty mapping. |

Integration is conditional at saturation. A zero command, reversal handling,
or a control gap over 200 ms clears old integral state. That gap threshold is
recovery behavior, not an acceptable control period.

Enabling the inner loop inserts three parameters before position gains, changing
the saved axis-parameter layout. Reinitialize the affected saved parameters
and deliberately restore tuning after changing the option. Discover names,
values, and ranges through `:GXAa,p#`; do not hard-code parameter indices.
See [axis service commands](../../../../../docs/reference/commands.md#axis--motor--driver-service-commands).

## Calibrate one DC servo

This optional measurement procedure bypasses normal position control and
commands test motion. Complete the setup guide's direction, scale, Stop, and
clearance checks first. Add to `Extended.config.h` and rebuild:

```cpp
#define CALIBRATE_SERVO_DC
#define CALIBRATE_SERVO_AXIS 3
```

The axis selector is a single number 1-9, default 1, not a bitmask. It must
identify a configured servo with a real encoder; virtual encoders are skipped.
The application must expose that axis. The obsolete
`CALIBRATE_SERVO_AXIS_SELECT` option produces a compilation error.

Enabling the selected axis starts forward/reverse tests. With `DEBUG VERBOSE`,
the final report gives `u_break`, `u_hold`, counts, and measured speeds for
both directions. Breakaway attempts start at 2.5% of the driver's velocity
range and rise in 0.1% steps, with zero-command settling between attempts.
Holding tests apply a kick followed by a lower command.

The report neither saves nor applies its results. After completion or failure,
the selected axis holds zero output with position PID and motion feed-forward
bypassed. Disable/re-enable starts another calibration. Other axes retain
normal control and acceleration. Remove the calibration option and rebuild
to return the selected axis to ordinary control.

## Control timing

The motion-synthesis timer advances requested position. Encoder reading and
feedback computation remain in the cooperative servo poll, including the inner
velocity loop. A hardware motion timer does not put feedback control in an ISR.

| HAL family | Nominal servo poll | Period |
| --- | ---: | ---: |
| Teensy 4.0/4.1, STM32H7 | 526.3 Hz | 1.9 ms |
| Teensy 3.6, STM32F407/F446 | 263.2 Hz | 3.8 ms |
| Teensy 3.5, STM32F303/F4x1 | 175.4 Hz | 5.7 ms |
| Teensy 3.2 | 131.6 Hz | 7.6 ms |
| ESP32, STM32F103 | 105.3 Hz | 9.5 ms |
| AVR, M0, ESP8266, RP2040/RP2350, generic | 100 Hz | 10 ms |

These are requested scheduler periods, not measured worst-case intervals.
QuickPID defaults to `PID_SAMPLE_TIME_US 10000` and computes on an eligible
poll. With ideal 1.9 ms polling, a 10 ms PID interval is reached after roughly
11.4 ms. The inner loop can update faster than the position PID on a fast
platform. PWM carrier frequency is a third, separate rate.

Measure polling under network, encoder, and NV load before shortening PID
sample time or increasing gains. Tune the outer response slower than the
established inner response. If the required feedback deadline is shorter than
the measured cooperative path can deliver, a drive closing fast loops locally
is needed; PWM frequency cannot shorten that path.

## Encoder throughput and PWM resolution

For full-quadrature AB decoding:

```text
counts/s = encoder cycles/revolution x 4 x encoder-shaft RPM / 60
```

Do not multiply an already-decoded counts specification by four again. A
1024-cycle encoder at 3000 RPM requires 204800 counts/s, about 4.9 us between
transitions. This is an input budget, not a benchmark. The AB implementation
interrupts on both pins; both axes and interrupt blackouts share that budget.
`AB_ESP32` uses supported hardware counting but does not raise the servo poll
rate. Sampled/serial encoders add acquisition and transport delay.
`PULSE_ONLY` infers direction and cannot independently detect back-driving;
`VIRTUAL` supplies no physical feedback.

`SERVO_ANALOG_WRITE_FREQUENCY` and `SERVO_ANALOG_WRITE_RANGE` request PWM
carrier/range. A higher carrier can reduce duty resolution; range uses
`2^bits - 1`. Shared hardware must accept compatible servo/general frequency
and range values, even where pins appear independent in the API. See
[PWM resource sharing](../../../analog/README.md#pwm-units-and-resource-sharing).

## TMC PIO servo modes

`SERVO_TMC2240_PIO` and `SERVO_TMC5160_PIO` use the
[native TMC chip backends](../../../tmc/README.md) with
a continuous PIO STEP source on the Arduino-Pico RP2040/RP2350 core. They
require the normal STEP/DIR socket wiring, with the 5160 in hardware STEP/DIR
mode; its internal motion-controller interface is not used. Each servo claims
one PIO state machine and shares a four-instruction program on its PIO block.
Resources are claimed alongside other PIO users; initialization fails if none
are available. These options do not require `STEP_DIR_PIO ON`.

Set `AXISn_DRIVER_MICROSTEPS 256`, `AXISn_DRIVER_MICROSTEPS_GOTO OFF`, and
`AXISn_DRIVER_IGOTO OFF`. Use the normal servo encoder, PID, acceleration,
current and steps/count settings. STEP is active HIGH (PH1 inactive LOW),
and DIR is PH2; the pinmaps select the socket's STEP and DIR accordingly.
These PIO servo modes also allow write-only SPI when register status is OFF
or a physical fault input is selected. Status ON requires MISO and readback.
The chip remains at full run current while enabled, with CoolStep disabled.
Pulse widths, rate limits, quantization, and phase preservation are defined by
the [continuous pulse source](../../../pulse/README.md). The servo adapter uses
its achieved rate when returning velocity.
The existing `SERVO_TMC5160` continues to use the chip's internal generator.

## Sources

- [Servo orchestration](Servo.cpp)
- [DC output and inner loop](dc/DcServoDriver.cpp)
- [Calibration](dc/calibration/TrackingVelocity.cpp)
- [Feedback controllers](feedback/Feedback.h)
