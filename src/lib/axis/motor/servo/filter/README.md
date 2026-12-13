# Servo encoder filters

`AXISn_SERVO_FLTR` defaults to `OFF`. `ROLLING` and `KALMAN` are available on
axes 1 through 9. `LEARNING` is available on axis 1 for RA tracking; see
[Learning](Learning/README.md) for its fit, sampling and correction settings.

The shared [FilterBase.h](FilterBase.h) supplies these defaults for every axis:

| Setting | Default | Used by |
| --- | --- | --- |
| `AXISn_SERVO_FLTR_WSIZE` | `1` | Rolling residual smoothing and axis 1 Learning residual smoothing. |
| `AXISn_SERVO_FLTR_MEAS_U` | `2.0F` | Kalman measurement uncertainty, also its initial estimation uncertainty. |
| `AXISn_SERVO_FLTR_VARIANCE` | `0.01F` | Kalman process-noise parameter. |

Every default has a `#ifndef` guard. Explicit per-axis definitions in project
configuration take precedence; selecting a filter requires no extra tuning
definitions merely to compile. These values are starting points, not a measured
noise model for a particular encoder.

A window of one bypasses residual smoothing. Increase it deliberately: smoothing
can reduce noise but also adds lag, and can attenuate the component Learning is
trying to fit. Kalman requires the SimpleKalmanFilter library. Tune its uncertainty
and process-noise parameters to the encoder and actual sample rate.
