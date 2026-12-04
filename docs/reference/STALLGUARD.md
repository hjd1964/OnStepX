# StallGuard Load Model and Detection

This helper consumes motor-load measurements from supported TMCStepper
drivers. It requires both `DRIVER_TMC_STEPPER` and
`DRIVER_TMC_STEPPER_STALLGUARD`. Legacy TMC implementations do not provide
it. The measurements support telemetry and load-based stall detection during
slewing; this is not a homing implementation.

## Runtime parameter ranges

For tuning instructions, telemetry use, and persistence consequences, use the
[StallGuard setup guide](../SG_NOTES.md). The algorithm consumes these axis
parameters; saved runtime values can override their compiled defaults.

| Parameter | Range | Algorithm input |
| --- | --- | --- |
| `SG_ENABLED` | OFF/ON | Master detection enable; disabling deletes the saved model. |
| `SG_TRAIN` | OFF/ON | Fast learning without fault latching/floor, or protected slow adaptation. |
| `SG_FLOOR` | 0-100 | Raises the steady-motion trip threshold, fading out on ramps. |
| `SG_RAMP_ALLOW` | 0-100 | Extra headroom during acceleration/deceleration/direction changes. |
| `SG_SENS` | 0-100 | Driver SGTHRS (2209) or SGT (StallGuard2) mapping; changing it resets the model. |
| `SG_ARM_FPS` | 50-2000 | Minimum full motor steps/s for arming; below it detector timing resets. |
| `SG_FAULT_MS` | 50-500 | Accumulated bad time required to latch. |

## Compile-Time Settings

These settings are not ordinary runtime axis parameters.

### DRIVER_TMC_STEPPER_STALLGUARD_BASIC

Limits the runtime parameter list to the basic driver parameters. Use this only
when a smaller or simpler parameter set is needed.

### SG_AUTO_SEED

Default: `ON`

Allows an uninitialized bin to seed while training is off, but only from a
warmed-up, nonzero, steady sample when the detector is not latched.

This lets the protected mode become useful without requiring explicit training
for every speed/direction/angle bin. The seed is still conservative because the
trip threshold is placed below the observed sample by the built-in margin.

Set this to `OFF` if you want the older behavior where training-off bins only
adapt slowly through the normal healthy-sample path.

### SG_ANGLE_BINS

Default: 1

Range: 1 to 16

Enables separate learned models across the axis-1 rotation. This can help when
the load varies significantly with axis angle, such as imbalance over a full RA
rotation.

Current behavior:

- `1`: angle binning disabled
- `2` to `16`: axis 1 uses that many angle bins
- axis 2 uses the normal non-angle model

More bins can model more position-dependent variation, but each bin gets fewer
samples and therefore takes longer to learn.

### SG_BIN0_FPS

Default: 0

Optional low-speed anchor for speed bin 0, in fullsteps/second. Leave at 0 for
normal behavior. Raising it can smooth low-speed bin behavior in specialized
setups.

### SG_ARM_WARM_MS

Default: 200 ms

Warm-up time after arming before `sg == 0` is treated as a hard bad sample.
Before warm-up completes, zero readings are ignored instead of being learned or
counted as a fault.

### SG_EVAL_MIN_MS

Default: 20 ms

Minimum time between StallGuard evaluations. This keeps learning and fault
timing reasonably independent of the controller loop rate.

### SG_MODEL_SAVE_MS

Default: 300000 ms

Minimum interval between learned-model save requests on normal NV endurance
devices. Actual writes are deferred until the axis drops below the arm speed.

### SG_MODEL_SAVE_MS_MID

Default: 150000 ms

Save interval used for medium-endurance NV devices.

### SG_MODEL_SAVE_MS_HIGH

Default: 60000 ms

Save interval used for high-endurance NV devices.

### SG_FLOOR_R0 and SG_FLOOR_R1

Defaults: `0.08f` and `0.25f`

These internal thresholds decide how `SG_FLOOR` fades out as ramping increases.
At or below `SG_FLOOR_R0`, the floor is fully applied. At or above
`SG_FLOOR_R1`, the floor is fully removed.

Most users should tune `SG_FLOOR` and `SG_RAMP_ALLOW` first.

### SG_FLOOR_COUNTS_PER_PCT

Default: 2

Converts `SG_FLOOR` percent into raw StallGuard counts before caps and ramp
fade-out.

### SG_MODEL_INIT, SG_MODEL_BASE, SG_MODEL_DEV

Optional compile-time seed arrays for the learned model.

These are mainly useful for advanced users who already captured a known-good
model and want to compile it in as the starting point.

Axis-specific versions are also available:

- `AXIS1_SG_MODEL_INIT`
- `AXIS1_SG_MODEL_BASE`
- `AXIS1_SG_MODEL_DEV`
- `AXIS2_SG_MODEL_INIT`
- `AXIS2_SG_MODEL_BASE`
- `AXIS2_SG_MODEL_DEV`

## How Detection Works

The driver reports a raw StallGuard result named `sg`.

In general:

- higher `sg` means lighter load / more margin
- lower `sg` means heavier load / closer to stall
- `0` may mean unusable data during warm-up or low-speed operation

OnStepX learns a normal healthy `sg` baseline for each model bin. It then
computes a trip threshold below that baseline. If the live `sg` drops below the
threshold long enough, a stall is latched.

The simplified threshold is:

```text
trip = base - margin - rampExtra + floorAdd
```

Where:

- `base` is the learned normal SG value
- `margin` is safety headroom below normal
- `rampExtra` adds more headroom during acceleration/deceleration
- `floorAdd` raises sensitivity during steady motion

A sample is considered bad when:

```text
sg < trip
```

After warm-up, `sg == 0` is also treated as bad.

A single bad sample does not immediately stop the axis. Bad time accumulates in
milliseconds. Healthy samples decay that accumulator back toward zero. A stall is
declared only when bad time reaches `SG_FAULT_MS`.

## The Learned Model

The learned model is indexed by:

- angle bin, when enabled
- direction
- speed bin

`SG_BINS` is fixed at 6 speed bins. Direction has 2 bins:

- `0`: negative motion
- `1`: positive motion

`SG_ANGLE_BINS` controls the number of angle bins. With the default value of 1,
there is no angle-dependent model.

Examples:

- `SG_ANGLE_BINS 1`: `1 x 2 x 6 = 12` learned bins
- `SG_ANGLE_BINS 16`: `16 x 2 x 6 = 192` learned bins for axis 1

Each bin stores:

- `init`: whether the bin has been seeded
- `base`: learned healthy StallGuard baseline
- `dev`: learned downward variation/noise

Speed and angle bins are blended for threshold calculation so the trip threshold
does not jump abruptly at bin boundaries. Learning updates only the nearest bin.

## Training And Normal Operation

When a bin is first seeded, it starts with:

```text
base = sg
dev = 10
```

This does not make the detector trip at the current `sg`. The actual trip point
is below `base` because the margin is subtracted first.

With the current defaults:

```text
margin = 80 + 4 * dev
```

So a fresh seed with `dev = 10` begins with about 120 counts of margin before
floor and ramp effects.

Training on is intentionally permissive. It learns quickly and does not latch a
stall. Training off is intentionally protective. It learns slowly from healthy
samples and can latch a stall.


Sources: [detector](../../src/lib/axis/motor/stepDir/tmc/TmcStepDirDriverSG.cpp)
and [defaults/model definitions](../../src/lib/axis/motor/stepDir/tmc/TmcStepDirDriverSG.h).

[Advanced topics](README.md)
