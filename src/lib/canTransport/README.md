# CAN request/reply transport

[CanTransport](CanTransportBase.h) provides bounded RX/TX cursors and typed
serialization over the global [canPlus](../canPlus/README.md). Client and server
instances bind request/response CAN IDs; initialize them only after the controller.
Check `init()` for callback, instance-slot, and task allocation failures.
`TRANSPORT_CAN_MAX_INSTANCES` is 1-8 (default 8).

## Wire format and values

Requests contain `[tidop, args...]`; replies contain `[tidop, status, payload...]`.
The top three `tidop` bits are a wrapping transaction ID, and the low five are
opcode 0-31. Status packs handled (bit 7), numeric reply (6), suppress framing
(5), and `CommandError` (4-0). Integers and IEEE-754 floats are little endian.
Fixed-I16 helpers reserve `0x8000` for NaN. Check every read/write result rather
than decoding beyond available bytes or assuming a value fitted its encoding.

The TX payload buffer is 12 bytes. A single reply carries up to six payload
bytes; configured dual-reply opcodes send two frames, each with status and up
to six payload bytes. The second frame advances the transaction ID modulo eight
without changing opcode. The default dual-opcode threshold of 32 disables dual
replies for the representable opcodes; client and server must agree on a threshold.

## Execution and failure

[CanTransportClient](CanTransportClient.h) permits one transaction in flight per
instance. It waits cooperatively for correlated replies and uses a 50 ms default
timeout (`setTimeoutMs()` overrides it). Timeout is a transport failure; returned
command status separately reports whether the remote operation was handled.
The wrapping ID is correlation within this protocol, not proof against arbitrary
delayed traffic after repeated wraparound.

[CanTransportServer](CanTransportServer.h) enqueues frames in its callback and
executes `processCommand()` from `process()`. The default task interval is 2 ms.
The fixed ring has `TRANSPORT_CAN_SERVER_RXQ` entries (default 16), with one
reserved to distinguish empty/full. Long handlers or overloaded buses can lose
work or exceed client deadlines. Keep execution in the intended cooperative
context; serializing a request does not make an application operation ISR-safe.

Feature opcodes, heartbeats, and local/remote command differences belong in
[OnStepX transport behavior](../../../docs/reference/transports.md) and the
[command reference](../../../docs/reference/commands.md#can-remote-node-variants).
