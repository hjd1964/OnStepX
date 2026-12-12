# TSL2591

The hardware driver is our own implementation of the
[ams OSRAM TSL2591 datasheet DS000338 v3-00 (2023-Feb-08)](https://look.ams-osram.com/m/c901de8e97608f8/original/TSL2591-DS000338.pdf).
It has no dependency on another sensor library or on the environment reading API.
It returns the two ADC counts and the settings used to acquire them. It contains
no lux formula, magnitude conversion, temperature correction, or autoscaling.

`Tsl2591Wire` uses primary address 0x29. Configuration value 0x28 is accepted for
compatibility, but register access uses 0x29; the secondary address is read-only.
The environment adapter uses `HAL_WIRE`.

## Raw acquisition

```cpp
Tsl2591Wire sensor(HAL_WIRE);
sensor.begin();
sensor.start(Tsl2591::Gain::High, 600);
// Return to OnTask between calls; do not busy-wait.
Tsl2591::Reading reading;
auto result = sensor.poll(reading);
```

The caller initializes the bus and clock. `begin()` checks device ID 0x50 and
powers down the sensor. `start()` selects one of the four gain encodings and a
nominal integration time of 100, 200, 300, 400, 500 or 600 ms. It checks CONFIG
before enabling the oscillator and ADCs. Reserved bits and interrupt enables
are written as zero. Invalid settings leave an active acquisition untouched.

`poll()` returns Pending, Ready or Failed, with no wait or yield inside the
driver. It first checks validity after 105 ms per nominal 100 ms step, using the
datasheet's maximum integration step. Missing validity fails after a further
200 ms; any acquisition expires at 20 seconds. These are software deadlines,
checked on the next call. Configuration and enable readback reject a reset or
changed exposure. All four ADC bytes are read sequentially, low then high for
each channel, as recommended to minimize interchannel skew.

A Ready reading contains `channel0`, `channel1`, `gain`, `integrationMs`,
`capturedAt` (monotonic milliseconds at the ADC read), and `saturated`.
Both zero and saturated counts are valid raw results. Saturation is reported if
either channel reaches 36863 at 100 ms or 65535 at longer integration times,
following the datasheet's Control Register table. ADCs integrate continuously
while enabled, so a delayed read can return a more recent completed cycle.
The driver powers down after reading or failing; `stop()` abandons work.
Power-down is best effort if communication fails.

## Environment sky quality

Enable with `WEATHER_SENSOR_SKYQ_TSL2591 0x29`. The environment adapter starts
an acquisition every 30 seconds through short priority-7 callbacks every 25 ms.
Our exposure policy compares the larger ADC channel with 1/8 and 3/4 of its
saturation count, increasing or decreasing the next exposure by one gain/time
setting. Darkness and saturation can trigger another exposure within the same
acquisition, bounded by 24 attempts and 20 seconds overall. Every check returns
to OnTask without waiting or yielding inside the callback.

The brightness estimate is our own two-source approximation derived from the
datasheet's ALS Characteristics tables. No third-party sensor code is used.
Normalize each ADC count to the datasheet's High gain / 100 ms reference:

```
C0 = raw0 * (400 / gain0) * (100 / integrationMs)
C1 = raw1 * (400 / gain1) * (100 / integrationMs)
```

The typical channel gains relative to Low are 1, 24.5, 400 and 9200 for CH0,
and 1, 24.5, 400 and 9900 for CH1. Maximum gain therefore needs separate channel
normalization. Integration times here are nominal; the gain/time tolerances
and device variation still apply.

Subtract each calibrated dark offset from its normalized channel, clipping
negative residuals to zero, then apply the optical temperature response
correction below. The resulting counts enter the two-source equations.

Model illumination as a mixture of the datasheet's 4000 K white LED reference
and 850 nm reference. Their tabulated responses give these equations:

```
C0 = 264.1 W + 257.5 I
C1 =  34.9 W + 154.1 I
```

`W` is white-LED-equivalent irradiance and `I` is 850 nm irradiance, both in
uW/cm^2. Solving the equations gives:

```
W = (154.1 C0 - 257.5 C1) / (264.1 * 154.1 - 34.9 * 257.5)
magnitude = ZERO - 2.5 * log10(SCALE * W / (1 uW/cm^2))
```

The implementation adds the logarithms of SCALE and W rather than multiplying
them first, avoiding intermediate overflow or underflow for finite positive scales.

These equations are our inferred spectral approximation, not a manufacturer
lux algorithm. They remove the modeled infrared contribution rather than
assuming the infrared count is a fixed fraction of broadband. Arbitrary sky
spectra need not match either reference. The temperature approximation below
can normalize channel response; dark offsets come from covered measurements
of the actual sensor.
Zero, negative inferred visible flux and saturated exposures publish NAN.
Failures do not refresh the last-valid timestamp.

## Ambient temperature correction

When `environment.getTemperature()` supplies a valid outdoor temperature, the
adapter clamps it to -10..50 C and divides each channel by its estimated response
at that temperature before solving the brightness equations. This normalizes the
channels to 25 C; correction at exactly 25 C changes neither channel.
It uses these approximate readings of Figure 14 on printed page 12 of the
datasheet, plus our estimated -10 C point, with linear interpolation between
adjacent points:

| Temperature (C) | CH0 response / response at 25 C | CH1 response / response at 25 C |
| --- | --- | --- |
| -10 (estimated) | 0.970 | 1.070 |
| 5 | 0.983 | 1.040 |
| 25 | 1.000 | 1.000 |
| 50 | 1.017 | 0.952 |

The plotted curves start near 5 C, although the axis starts at zero. The -10 C
point extends the 5..25 C slopes and rounds the estimated response factors to
three decimal places; it is our engineering estimate, not a datasheet value.
Temperatures below -10 C use the -10 C factors, and temperatures above 50 C use
the 50 C factors. Missing, failed, expired or nonfinite
ambient temperature leaves both channels uncorrected; sky quality can still
be available. Ambient temperature should be measured near the TSL2591 so it
represents the sensor's temperature. Reading this cached value adds no bus
transfer or wait to the acquisition callback.

These are typical white-LED response curves, not guaranteed per-device trims
or a specified compensation algorithm. Applying them to other spectra,
particularly the modeled 850 nm component, remains an approximation. They do
not correct dark current or replace optical calibration and hardware checks.
The raw register driver continues to return unmodified ADC counts.

## Calibration and migration

`WEATHER_SKY_QUAL_ZERO` defaults to 0; `WEATHER_SKY_QUAL_SCALE` defaults to 1.
Both must be finite and the scale must be positive. Optional
`WEATHER_SKY_QUAL_DARK_CH0` and `WEATHER_SKY_QUAL_DARK_CH1` default to zero
and must be finite and nonnegative. With these defaults the
result is an instrumental magnitude relative to 1 uW/cm^2. A measured optical
zero point is required before treating it as an estimate of mag/arcsec^2.
The datasheet alone does not specify the installed optics or an absolute
sky-quality conversion.

The adapter's `startDarkCalibration()` cancels any ordinary acquisition and
averages 16 covered frames at Maximum gain / 600 ms. Each frame starts and
finishes in separate callbacks; a 20-second deadline, saturation or a bus
failure rejects the capture. Zero counts are valid here. Offsets are saved
as equivalent High gain / 100 ms counts, with separate maximum channel gains.
The sensor powers down between frames. After completion or failure, ordinary
sky acquisition resumes after 30 seconds so the cover can be removed.

This is a first-order dark correction: scaling one covered exposure across
all gain/time combinations assumes the dark signal scales proportionally.
ADC offsets and dark current can vary with gain, integration time and sensor
temperature; the optical response curves do not model that variation.
Calibrate near the intended operating temperature and verify the result
across exposure settings. Repeat both dark and sky calibration after changing
the installation or its optics.

`calibrateSky(referenceMagnitude)` assigns an entered magnitude to the latest
valid ordinary acquisition by adjusting the zero point. It rejects missing,
failed, expired or covered readings and does not refresh the acquisition
timestamp. An online estimate for a clear, moonless zenith sky can supply a
first-order reference; its uncertainty limits absolute accuracy. A reference
meter observing the same stable, uniform field is preferable for accuracy.

OCS exposes these operations as `:SQD#`, `:SQn#` and `:GQC#`; the
"Sky quality and charts" section of OCS's `docs/WEATHER_SETUP.md` describes
the field calibration procedure.
OCS installs a persistence callback and stores the three floats in the
existing KV settings record `SKYQ_TSL_CAL1`. No volume layout or storage
version changes are needed. Failed saves reject a new active calibration;
missing, unreadable, wrong-sized or semantically invalid records use compiled
defaults at startup. Normal acquisition and status queries do not write NV.
Writes use the normal background NV flush; command acceptance is not a
synchronous hardware commit barrier.
The library itself does not depend on NV: applications may install their own
save callback and call `restoreCalibration()` after initialization. These
OCS commands and persistence changes have not been applied to OnStepX.

For manual configuration, start with ZERO 0 and SCALE 1, aim the installed sensor and a reference
sky-quality meter at the same stable, uniform sky, and record both readings.
Set `newZero = oldZero + referenceReading - sensorReading`. For example,
a sensor reading of 6.2 against a reference of 20.8 needs ZERO 14.6 when starting
from zero. Keep SCALE fixed while calibrating ZERO, then check several sky
brightness levels. A zero-point adjustment cannot correct spectral mismatch,
noise near darkness, field-of-view differences or nonlinear behavior.

The previous brightness formula's calibration values do not transfer reliably.
Reset ZERO/SCALE to 0/1 and calibrate again when migrating. The replacement also
uses datasheet gain ratios, separate maximum channel gains, our own exposure
policy and the independently derived temperature approximation above.

Keep SCALE fixed when using the NV calibration commands as well. Saved dark
offsets and zero point override their compiled defaults; SCALE remains a
compile-time multiplier.

## Verification

The [shared regression suite](../README.md#verification) is maintained in OCS;
its harnesses are not bundled in this checkout.

Host checks cover all 24 gain/time encodings, raw count boundaries, known
white/IR mixtures, infrared rejection, magnitude scaling, calibration, validity
timing, register/transport failures, cancellation, rollover, bounded autoscaling,
environment expiry, disconnect/reconnect recovery and real OnTask scheduling.
Temperature checks cover 25 C neutrality, curve points and interpolation across
all exposure settings, range boundaries and expired ambient readings.
Calibration checks cover asynchronous covered capture, dark subtraction,
timeouts and capture across timer rollover, saturation, stale references,
command parsing, both production KV formats, reboot restore, damaged record
fallback, save failures and preservation of unrelated settings. Dark capture
also runs under real OnTask scheduling with competing tasks and nested yieldAll.
Teensy and ESP8266 checks compile the implementation with actual core headers.
Actual sensors, optics, calibration and bus timing still need hardware checks.
