# OnTask Scheduler Contracts

Use [Timing checks](../ONTASK.md) for diagnosis and profiler setup. Timer
selection, platform resources, and edge-rate limits are in
[Platform timing](PLATFORM_NOTES.md).

## Software scheduling

Software tasks run when the main loop or another task calls `tasks.yield()`
(also available as `Y`). Priorities range from 0, the highest, to 7, the lowest.
Tasks at the same priority are visited in rotation. A long callback must yield
periodically to let higher priority work run; it cannot be preempted by another
software task. A nested `tasks.yield()` serves only priorities above the
calling task, and OnTask prevents a callback from recursively running itself.

Periods can be specified in milliseconds, microseconds, or OnTask's
1/16 microsecond units. Software scheduling uses `millis()` or `micros()`;
fractional microseconds are rounded when a software task's period is set.
Requesting a fine period does not guarantee that the main loop will service
it at that resolution. Callback duration, other work, and time spent with
interrupts disabled all affect timing.

The default `TM_BALANCED` mode adjusts deadlines to maintain the requested
average cadence. `TM_MINIMUM` measures the next interval from callback start,
while `TM_GAP` measures it from callback completion. Missed periods are normally
skipped rather than queued indefinitely. A zero period disables the callback;
tasks can also run once or expire after a specified duration.

## Hardware scheduling

`tasks.requestHardwareTimer(handle, hwPriority)` tries to move an existing
task to a free hardware timer channel. The task must have a callback, repeat,
and have software priority 0. Success returns `true`; subsequent callbacks run
from a timer interrupt instead of the software poller. Removing the task stops
its timer and makes the logical channel available again.

Interrupt callbacks must be short and must not call `tasks.yield()`. Use only
operations suitable for interrupt context. The separate `hwPriority` argument
controls interrupt priority where the backend supports it; it is not the
software priority. Its interpretation is platform dependent.

OnStepX configures 60 task slots. It enables four hardware channels on ESP32
and non-Mbed RP2350 builds, and three elsewhere. Those are configured limits,
not a count of timers guaranteed to be available. The sidereal clock normally
requests the first channel before motor tasks request the remaining channels.
Other libraries and the Arduino core can further limit availability.

The current hardware backends clamp nonzero periods below 1 us to 1 us and
treat periods above about 134 seconds as stopped. Most extend the hardware's
interval range by counting several timer interrupts before invoking the task.
A stopped callback can still have an internal timer interrupt running so it
can adopt a new period. OnTask's 1/16 us period representation does not mean
that every backend has 1/16 us hardware resolution.

## Allocation failure and profiler interpretation

A failed hardware-timer request leaves the existing task in software; it
does not remove the task. Unsupported backends return false from timer
initialization. Software callbacks still require continuing `tasks.yield()`
service, so fallback changes latency/jitter and achievable motion rates.

The profiler's software arrival/runtime statistics describe scheduler delay
and callback cost. Hardware statistics include timer-wrapper work and any
software-prescaler interrupts; they do not measure physical STEP pulse width.

Sources: [OnTask.cpp](../../src/lib/tasks/OnTask.cpp),
[OnTask.h](../../src/lib/tasks/OnTask.h),
[timer selector](../../src/lib/tasks/HAL_HWTIMERS.h), and
[configured limits](../../src/Constants.h).

[Advanced topics](README.md)
