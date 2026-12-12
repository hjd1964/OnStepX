# Train and verify StallGuard detection

StallGuard provides motor-load measurement and telemetry through supported
native TMC drivers. The helper uses those readings to detect stalls during
slewing. It is not a homing feature. First establish reliable normal movement,
current, gearing, and limits; load-based detection does not replace physical clearance or switches.

## Check the driver and mode

Enable `DRIVER_TMC_STEPPER_STALLGUARD` for a supported driver. Set its
slewing decay mode correctly:

| Driver family | Slewing mode |
| --- | --- |
| TMC2209 / TMC2226 | `STEALTHCHOP` |
| TMC2130 / TMC2160 / TMC2240 / TMC5160 / TMC5161 | `SPREADCYCLE` |

Detection only operates above the configured arm speed. Status communication
must remain available during motion; check [Serial setup](connections.md).
Motor configuration alone does not prove that load readings are available.
For custom driver wiring and readback requirements, use the
[technical driver guide](../../src/lib/axis/motor/stepDir/WIRING.md) and
[StallGuard reference](../../src/lib/axis/motor/stepDir/tmc/STALLGUARD.md).

## Start conservatively

The following illustrates the available controls; tune them for the actual axis:

```cpp
#define SG_ENABLED ON
#define SG_TRAIN OFF
#define SG_FLOOR 20
#define SG_RAMP_ALLOW 40
#define SG_SENS 50
#define SG_ARM_FPS 150
#define SG_FAULT_MS 200
```

Check active runtime values if axis settings have already been saved.
`SG_ARM_FPS` uses motor full steps/second, not tracking microsteps/second.

1. Verify normal slews through the intended travel with the expected load.
2. Observe telemetry and normal acceleration/deceleration before raising
   sensitivity.
3. `SG_TRAIN ON` can learn a baseline faster, but **suppresses stall fault
   latching**. Set it OFF for normal protected operation.
4. Raise `SG_FLOOR` gradually if detection is too insensitive. Increase
   `SG_RAMP_ALLOW` if acceleration causes false trips.
5. Check actual stopped motion and recovery behavior before relying on detection.
   Do not use a hard mechanical collision as the first tuning test.

## Read and adjust the result

`:GXSGn#` returns `sg,trip,badMs,armed,latched#` for axis `n` when supported.
Watch the normal reading relative to the trip threshold rather than treating
a single raw number as a universal tune.

| Problem | Check first |
| --- | --- |
| No usable reading | Driver support, bus communication, decay mode, and speed above arm. |
| False trips during ramps | Ramp allowance, arm speed, mechanical load, and current. |
| False trips at steady speed | Floor/sensitivity, baseline, load changes, and wiring. |
| No protection while training | Turn `SG_TRAIN OFF`; training does not latch stalls. |
| Behavior changes after a driver setting change | Allow the baseline to relearn. |

The learned model is saved, but changes to goto current, slewing microsteps,
or `SG_SENS` invalidate it. Disabling `SG_ENABLED` deletes its saved model.
Do not repeatedly disable it merely to clear an unexplained fault.

Parameter ranges, learning bins, persistence, and tuning internals are in the
[StallGuard reference](../../src/lib/axis/motor/stepDir/tmc/STALLGUARD.md).

## Continue

Repeat normal slews at the intended speeds and loads, then
[check saved settings](../maintain/settings.md) and verify operation after restart.

[Documentation home](../README.md)
