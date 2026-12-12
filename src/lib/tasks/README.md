# OnTask Scheduler Contracts

Use [diagnostic capture](../debug/README.md#capture-onstepx-diagnostics) for profiler setup. Timer
resources are in [Hardware backends](BACKENDS.md); motor
edge-rate limits are in [Platform timing](../../../docs/reference/platform-limits.md).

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

`TASKS_MAX` controls software task slots (library default 8, maximum 128).
`TASKS_HWTIMERS` enables up to four logical hardware channels. These are
configured limits, not a count of physical timers guaranteed to be available.
Other libraries and the Arduino core can further limit availability. See
[hardware backends](BACKENDS.md) for resource tables and
[OnStepX allocation](../../../docs/reference/platform-limits.md#hardware-timers-and-resolution)
for application reservations.

The current hardware backends clamp nonzero periods below 1 us to 1 us and
treat periods above about 134 seconds as stopped. Most extend the hardware's
interval range by counting several timer interrupts before invoking the task.
A stopped callback can still have an internal timer interrupt running so it
can adopt a new period. OnTask's 1/16 us period representation does not mean
that every backend has 1/16 us hardware resolution.

## Allocation failure and profiler interpretation

`tasks.add(periodMs, durationMs, repeat, priority, callback, name)` returns a
1-based handle or zero on allocation/capacity/argument failure. The name is
optional and at most seven characters. Retain the handle for period changes
or `remove()`; do not assume a callback was registered when the handle is zero.
Task objects require allocation even though the scheduler's slot count is bounded.

A failed hardware-timer request leaves the existing task in software; it
does not remove the task. Unsupported backends return false from timer
initialization. Software callbacks still require continuing `tasks.yield()`
service, so fallback changes latency/jitter and achievable motion rates.

The profiler's software arrival/runtime statistics describe scheduler delay
and callback cost. Hardware statistics include timer-wrapper work and any
software-prescaler interrupts; they do not measure physical STEP pulse width.

Sources: [OnTask.cpp](OnTask.cpp),
[OnTask.h](OnTask.h),
[timer selector](HAL_HWTIMERS.h), and
[configured limits](../../Constants.h).
