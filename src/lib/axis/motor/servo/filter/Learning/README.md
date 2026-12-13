# Encoder Learning Fit and Limits

Use [Encoder learning setup](../../CONFIGURATION.md#evaluate-encoder-learning) to evaluate whether the
measurement supports compensation and to enable a comparison. This reference
covers the single-component fit and its computational/measurement limits.
Commanded position is the reference; fitting alone cannot distinguish an
encoder artifact from real gearbox or motor motion.

## What the implementation does

The filter collects a complete circular history on a fixed encoder-position
grid. It fits an offset, a linear trend, and one sine/cosine pair together.
Only the sinusoid contributes to the learned correction; offsets and linear
drift are excluded from that correction. Phase is referenced to encoder
position, so wrapping the history buffer does not move the correction.

By default the sinusoid must explain at least 80% of the detrended residual
variance and have at least 2 encoder counts of peak amplitude. Three fits from
advancing histories must agree in period, phase and amplitude before locking.
Once locked, the filter subtracts 40% of the fitted sinusoid from its smoothed
position residual. It continues analyzing new data and removes the correction
when the fit loses confidence. The corrected output is never fed back into
the smoothing/history state directly.

The filter passes raw encoder position through outside enabled, nonslewing RA
tracking, including DC calibration. Leaving tracking clears the learned model.
A direction reversal or a large encoder/command position gap also restarts
learning. Restarting does not create another analysis task. Allocation or task
creation failure disables the filter and passes raw position through.

## Configuration and frequency range

The following options control fitting and spatial sampling.
`AXIS1_SERVO_FLTR_WSIZE` separately controls residual smoothing; it defaults to
1 in [the shared filter defaults](../FilterBase.h). That value bypasses
it, while a large window can attenuate the component being learned and add
lag. This filter does not change raw encoder velocity.

| Option | Default | Meaning |
| --- | --- | --- |
| `AXIS1_SERVO_FLTR_WSIZE` | `1` | Residual smoothing window; positive integer. One bypasses smoothing. |
| `SERVO_LEARNING_HISTORY_SIZE` | `240` | Number of samples; minimum 25. |
| `SERVO_LEARNING_SAMPLE_INTERVAL_MS` | `250` | Nominal spatial sampling interval at sidereal tracking speed. Must be positive. |
| `SERVO_LEARNING_CORRECTION_FRACTION` | `0.4F` | Fraction of the fitted sinusoid to subtract; clamped to 0-1. Start conservatively. |
| `SERVO_LEARNING_FREQUENCY_HZ` | `OFF` | Pick the strongest acceptable component, or fit only one positive frequency in Hz at nominal sidereal tracking speed. |
| `SERVO_LEARNING_MIN_QUALITY` | `0.8F` | Required explained fraction of detrended variance, from 0 to 1. |
| `SERVO_LEARNING_MIN_AMPLITUDE` | `2.0F` | Minimum fitted peak amplitude in encoder counts. |

The spatial sample spacing is `max(1, R * interval_ms / 1000)` encoder counts,
where `R = AXIS1_COUNTS_PER_DEGREE / 240 * SIDEREAL_RATIO_F`. Counts and
commanded position must use the same axis scale. Actual samples are positioned
on that grid, rather than taken from a wall-clock timer.

With frequency `OFF`, the period search covers 2-10 cycles across the history span, with at least
12 samples per cycle when using a short history. With 240 samples at a nominal
250 ms spacing, the history spans about 60 seconds and the searched periods
are roughly **6-30 seconds**, provided the one-count spacing floor does not
lengthen the window. Faster encoder artifacts require a shorter interval and
enough encoder resolution and poll rate to resolve them. For example, a
10 ms interval gives approximately 0.24-1.2 second periods under the same
conditions. Choose a history containing several cycles of the intended error.
Errors above the sampling bandwidth can alias; a plausible fit is insufficient
to identify them.

A positive `SERVO_LEARNING_FREQUENCY_HZ` fits only that frequency, without
searching for or substituting a stronger component. It is converted to a
spatial period using `R / frequency_hz`, so its phase stays tied to encoder
position when tracking speed varies slightly. The history must span at least
two cycles, and sampling must provide at least 12 samples per cycle. The
automatic search's ten-cycle limit does not apply to this selected-frequency
mode. Invalid frequencies or an insufficient configured history/sample rate
disable the filter and pass raw counts through.

The quality and amplitude requirements still apply in selected-frequency mode.
The default 80% quality can reject a selected component when other disturbances
contain much of the residual variance. Lowering `SERVO_LEARNING_MIN_QUALITY`
permits such fits, with less rejection of unwanted signals. Check repeatability
and actual motion before doing so. A correction fraction of `0.0F` allows
observing fitted diagnostics without subtracting a correction; `1.0F` applies
the full fitted amplitude.

Sampling and analysis need a fast controller. The default history plus its
analysis snapshot use 3,840 bytes, in addition to object/task overhead. In automatic
mode, one analysis scans about 180 candidate frequencies, each over the full history,
with trigonometry and a small least-squares solve. It yields to higher-priority
tasks while fitting. Selected-frequency mode needs only one such fit per analysis.
Analysis runs no more often than the 2-second task period
and requires at least one-eighth of a history of new samples. At the default
spacing that means roughly 7.5 seconds between fits once the history is full.
Measure worst-case servo poll intervals and analysis runtime on the actual
board under normal network/NV load. Poll substantially faster than the intended
sample interval; large gaps intentionally discard the training history.

## Diagnostics and validation

Debug output reports lock, explained variance, fitted period in encoder counts,
and peak amplitude. In code, `filterAxis1.getStatus()` also reports whether the
filter is active, currently tracking, and how many history samples are filled.
It does not add a serial command or save a calibration to NV. Lock normally
needs one complete history plus two further, consistent fits.

Host tests compile the actual filter sources. A 20-count sinusoid plus a fixed
offset previously worsened RMS residual from 14.18 to 14.43 counts; the revised
fit reduces it to 8.48 counts at 40% compensation. Tests also cover reverse and
large coordinates, drift/noise rejection, restarts, allocation/task failures,
and updates/resets during yielded analysis.

A simulated smooth feed-forward plant with loose position P control reduced
true-motion RMS error from 1.18 to 0.71 counts. A two-component test reduced a
20-count primary to about 12 counts while leaving an 8-count secondary near
8 counts. These demonstrate the intended operating case, not a guarantee for
a particular motor or encoder.


Source: [Learning filter](Learning.cpp).
