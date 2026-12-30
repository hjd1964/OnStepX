# Debug output

[Debug.h](Debug.h) selects print macros at compile time through `DEBUG`.
`D`/`DL` print values with/without a newline; `DF`/`DLF` use flash-string literals
on supported cores. The `V` family emits only in verbose or remote mode.
Disabled macros expand away. `DEBUG PROFILER` instead enables OnTask profiling;
see [scheduler statistics](../tasks/README.md#allocation-failure-and-profiler-interpretation).

Normal output uses `SERIAL_DEBUG`, whose initialization and exclusive port use
belong to the application. Remote output uses `SERIAL_ONSTEP`, checks
`debugRemoteConnected`, and frames debug commands. Each remote print includes
a 50 ms delay; it is unsuitable for time-critical callbacks. Local prints can
also block on the underlying Stream. `D1`/`DL1` and verbose counterparts throttle
each call site to approximately once per second; they are not a sampling clock.

OnStepX and OCS can route D-family output to a RAM FIFO instead of a serial
debug port: set `DEBUG` to `ON` and `DEBUG_BUFFER` to `ON` in that controller's
configuration. Both options default to `OFF`. With `DEBUG VERBOSE`, V-family
output also enters the FIFO. Command echo is disabled while it is selected.
The FIFO defaults to 16 lines; `DEBUG_BUFFER_LINES` may be set from 1 to 255.
Each line retains up to 63 printable ASCII characters; longer lines are truncated
and protocol delimiters/control characters become `?`. When full, the oldest
line is overwritten and a lost-line notice is returned. Unfinished lines are
held until a newline. The buffer is volatile and polling removes entries.
Each completed line is timestamped when a clock is available; lines recorded
before the clock is ready and synthetic lost-line notices have no timestamp.

For OnStepX, set `DISPLAY_DEBUG_LOG` to `ON` in SWS to show the controller log.
`:GXDL#` pops one line, returning `L@<8 hex digits> <text>#`, or `E#` when
empty. The timestamp is seconds since 1970-01-01 in UT1, or zero when unavailable;
it follows the mount's UT1 clock. Only one viewer should read it. OCS instead
shows the log on its own debug page when its FIFO is enabled, retaining a shared
snapshot for web viewers. SWS's own debug output continues to use its configured
serial or remote destination.

In OCS with `DEBUG ON`, the buffer retains `MSG:`, `WRN:`, and `ERR:` lines
during setup and only `WRN:` and `ERR:` lines after setup completes. With
`DEBUG VERBOSE`, the buffer retains verbose output as well. The OCS web log
shows each entry's recorded date and time in the configured display timezone;
entries recorded before the clock is set have an unset timestamp.

FIFO writes and reads assume the usual cooperative task context; do not use debug
macros from interrupts or concurrent cores. The profiler remains serial-only.

Do not print from a hardware timer callback unless the selected implementation
explicitly permits it. Debugging changes timing, especially with software UARTs
or high-volume diagnostics. Implementation helpers are in [Debug.cpp](Debug.cpp).

## Capture OnStepX diagnostics

Capture normal startup diagnostics through the rejected operation to distinguish
missing time/site, origins, storage initialization, and motor/encoder faults.
`:Gu#` exposes coordinate-trust status. For repeatable timing problems, set
`DEBUG PROFILER` in `Extended.config.h`, select the debug connection and baud,
rebuild, and capture the failing condition. If debug shares the command channel,
stop the normal client during capture or use a separate debug connection.

Software arrival/runtime statistics identify scheduler delay and callback cost.
Hardware statistics include interrupt-wrapper and prescaler work; they do not
measure physical STEP/DIR or PWM waveforms. Verify pulse width and cadence with
a scope or logic analyzer when validating high rates.

A failed timer allocation can leave a task in software. Inspect startup messages
and resource use after enabling another feature. Software callbacks must yield
regularly; interrupt callbacks must remain short and never yield.
See [allocation and profiler interpretation](../tasks/README.md#allocation-failure-and-profiler-interpretation).
Restore normal DEBUG settings after testing; see the OnStepX troubleshooting
documentation for the user recovery sequence.
