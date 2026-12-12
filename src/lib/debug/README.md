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

Do not print from a hardware timer callback unless the selected implementation
explicitly permits it. Debugging changes timing, especially with software UARTs
or high-volume diagnostics. For OnStepX measurements and profiler setup use
[capture instructions](#capture-onstepx-diagnostics). Implementation helpers are in
[Debug.cpp](Debug.cpp).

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
Restore normal DEBUG settings after testing. For the user recovery sequence,
return to [troubleshooting](../../../docs/maintain/troubleshoot.md).
