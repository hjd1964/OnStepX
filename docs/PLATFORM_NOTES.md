# Platform and PIO Setup

Match the Arduino board/core and OnStepX `PINMAP` to the actual controller.
Processor recognition, timer support, and connector assignments are separate.
A pinmap for another board is not established merely by choosing the same CPU.

## Check timing support

Check your processor/core in the
[platform support table](reference/PLATFORM_NOTES.md#hardware-timers-and-resolution).
Check timer sharing with PWM and other libraries before assigning pins. M0/SAMD,
ESP8266, and RP Mbed builds use software fallback; RP PIO requires Arduino-Pico.

Backend channel counts are not free motor-channel guarantees. The sidereal
clock normally requests a timer first. Existing timer step/dir motors request
hardware callbacks for axes 1/2; auxiliary motors use software callbacks.
PIO motor capacity is separate from timer alarms.

If a hardware-timer request fails, inspect startup messages and the
[allocation/fallback details](reference/ONTASK.md#allocation-failure-and-profiler-interpretation)
before increasing speed.

## Enable RP2040 / RP2350 PIO stepping

With the Arduino-Pico core, add to `Config.h`:

```cpp
#define STEP_DIR_PIO ON
#define STEP_WAVE_FORM SQUARE
```

The default is OFF, retaining the existing timer motor. ON selects PIO for
all configured local step/dir motors: mount, rotator, and focusers. SQUARE and
PULSE are supported. Each motor uses two state machines; count all local
step/dir axes against four motors on RP2040 or six on RP2350. Servo motors
keep their own backend.

STEP must be a valid native GPIO below 32. Other PIO users can reduce capacity.
Initialization fails if resources or a compatible GPIO mapping are unavailable.
No DMA channel is used. Motor calls must stay on the initialization core.

## Choose a realistic rate

Choose speed from the motor, active microsteps, and complete gearing. Start
low and confirm reliable travel under the intended load. Check the
[timer limits](reference/PLATFORM_NOTES.md#timer-driven-stepdir-performance)
or [PIO rate calculations](reference/PLATFORM_NOTES.md#capacity-and-timing)
before requesting higher rates. Those are configured/calculated ceilings,
not sustained hardware benchmarks with all motors active.

## Test the installed backend

1. Start at low rate with motors only. Check both directions, scale, and Stop.
2. Check tracking cadence, finite target completion, backlash, and mode changes.
3. Repeat with all intended axes and normal communications active.
4. Measure physical STEP/DIR timing before relying on high rates.

PIO counts emitted edges and latches faults for edge discrepancies or an expired
controller heartbeat when service/refill checks run. A long low-rate delay is
not protected by an independent 100 ms cutoff. The fault handler retains
holding current; explicitly disable to release it. Diagnose a latched fault
before restarting. See the
[fault reference](reference/PLATFORM_NOTES.md#motion-state-and-fault-handling).

Use [Timing checks](ONTASK.md) for profiler/fallback diagnostics. Host and
cross-compile checks, timing formulas, and bench-verification limits are in the
[technical platform notes](reference/PLATFORM_NOTES.md#performance-verification).

[All setup guides](README.md)
