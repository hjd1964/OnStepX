# Application reference

Use [task guides](../README.md) to install, operate, or repair a controller.
These references explain application behavior when a procedure needs more detail.

| Detail to look up | Reference |
| --- | --- |
| Position trust, goto routing, home resets, park phase, brakes, and tracker state | [Mount control](mount-control.md) |
| PEC recording, playback, index handling, and persistence | [PEC processing](pec-processing.md) |
| OnStepX timer reservations and configured motion-rate ceilings | [Platform limits](platform-limits.md) |
| How the application interprets home/limit and auxiliary I/O | [Input/output integration](input-output.md) |
| Port ownership, CAN dispatch, and remote presence | [Connections](transports.md) |
| Command frames, replies, errors, and subsystem tables | [Command protocol](commands.md) |

For STEP/DIR, UART, SPI, mode pins, and fault connections, use the
[technical driver wiring guide](../../src/lib/axis/motor/stepDir/WIRING.md).
For saved settings use [Settings maintenance](../maintain/settings.md).
The [NV reference](../../src/lib/nv/README.md) owns storage backends and commit timing.

Shared servo, encoder, StallGuard, scheduler, storage, and sensor internals
are maintained beside their implementations in the [Library index](../../src/lib/README.md).

[Documentation home](../README.md)
