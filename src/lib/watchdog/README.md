# Watchdog monitor

[Watchdog](Watchdog.h) exposes `enable(seconds)`, `reset()`, and `disable()`
on the global `watchdog` object. Reset/feed must occur within the configured
interval while the watchdog is enabled. The implementation remains compiled
independently of the application `WATCHDOG` selection; the application decides
whether to arm it.

Except on ATmega2560, `enable()` creates a priority-0 100 ms OnTask monitor and
requests a hardware timer. Allocation failure leaves it unarmed. A failed timer
request retains software scheduling, which cannot detect a complete scheduler
stall while that scheduler is no longer being serviced. The timeout counts
monitor callbacks; delayed callbacks can extend wall-clock time to reset.
Rearming resets the count without allocating another monitor. `disable()`
retains the task but suppresses its reset action.

ATmega2560 uses the AVR hardware watchdog and accepts 1, 2, 4, or 8 seconds.
Other requested values are ignored. Elsewhere invalid/nonpositive or overflowing
timeouts are ignored. Expiry invokes the platform's `HAL_RESET()`.

Implementation: [Watchdog.cpp](Watchdog.cpp). Verify reset and rearm on the
selected platform, including timer exhaustion and software fallback. A virtual
monitor's coverage depends on the scheduler and interrupt path that runs it;
see [OnTask contracts](../tasks/README.md).
