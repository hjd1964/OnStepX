# Transport Ownership and Remote Presence

Use [Serial setup](../setup/connections.md) and [CAN setup](../setup/can-peripherals.md) for
port assignments, wiring, and first tests. Serial command formats and remote
variants are maintained in the [command reference](commands.md).

## Serial transport and library ownership

A serial role, its port instance, and the consuming library are separate
layers. A role such as `SERIAL_TMC` can resolve to an existing hardware UART,
a created `HardSerial`, or a `SoftSerial` instance where supported. Pinmaps
decide the actual available ports and RX/TX assignments. Teensy can expose
additional host USB channels; these do not create TTL UARTs on GPIO pins.
ESP32 mappings can separate a named role from the pins used to construct it.

Compile-time checks catch some missing pins, unavailable roles, and invalid
combinations. They do not prove electrical compatibility, runtime latency,
or that the feature library supports every operation on that transport.
OnStepX can supply a port while the driver library owns reads, writes,
timeouts, and blocking behavior.

Software serial is especially sensitive to core/library implementation and
interrupt load. GPS is a low-rate startup acquisition case and can close its
port once synchronization finishes. TMC mode changes/status and native TMC
StallGuard load measurements can require runtime transactions. A transport
sufficient for initialization can therefore still disturb motion during
continuing driver traffic.
Per-driver software links can accommodate topologies beyond a shared addressed
UART bus, but their runtime cost must be measured rather than inferred from
successful initialization.

An encoder bridge adds acquisition/transaction delay to the feedback path.
Its baud rate alone does not establish velocity-update cadence; see
[sampled encoder timing](../../src/lib/encoder/VELOCITY.md#timing-sources).

## CAN proxy dispatch and heartbeats

The main controller's client-facing command handler encodes an operation for
the selected remote feature. The remote local implementation executes it and
returns feature-specific data, which the client decodes into its normal reply.
This is OnStepX peripheral transport, separate from CAN motor-driver protocols.

Presence is dynamic. Remote nodes send heartbeats about once per second, and
client handlers require a fresh heartbeat before dispatching supported work.
A feature compiled into the controller is not necessarily present on the bus.
Rotator and auxiliary presence each use a heartbeat; focusers track presence
per focuser, allowing selection among available nodes. Presence does not verify
the remote scale, wiring, or mechanical state.

Transport latency includes CAN service pacing, request/reply handling, remote
processing, and bus load. A supported CAN controller does not establish equal
performance in main-controller and peripheral roles. The original platform
experience favored Teensy 4.1 as the main proxy and used ESP32 for remote
servers; other combinations require system-level timing checks.

For remote reply layouts and compatibility differences, see
[CAN command variants](commands.md#can-remote-node-variants).
Keep protocol tables there rather than assuming every local text-command
detail has an identical remote representation.

## Sources

- [Serial wrappers](../../src/lib/commands/SerialWrapper.h) and
  [command-channel definitions](../../src/lib/commands/SerialWrapper.cpp)
- [CAN transport](../../src/lib/canTransport/CanTransportBase.h)
- Remote clients: [rotator](../../src/telescope/rotator/remote/Rotator.cpp),
  [focusers](../../src/telescope/focuser/remote/Focuser.cpp), and
  [auxiliary features](../../src/telescope/auxiliary/remote/Features.cpp)

[Advanced topics](README.md)
