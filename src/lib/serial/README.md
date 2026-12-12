# Stream transports

This section implements Arduino `Stream` adapters for TCP, in-process commands,
and the ST4 hand-controller link. Ordinary hardware/software UART role creation
is supplied by the HAL/pinmap. [SerialWrapper](../commands/README.md) maps
configured application channels onto these implementations.
[Application configuration](CONFIGURATION.md) covers UART ownership, GPS,
motor-driver links, and encoder bridges. Ordinary users can start with
[connecting a controller](../../../docs/setup/connections.md).

## TCP streams

`Serial_IP_Wifi` and `Serial_IP_Ethernet` expose listener-side streams; their
`_Client` counterparts connect to configured remote targets. The matching
[WiFi](../wifi/README.md) or [Ethernet](../ethernet/README.md) manager owns network
configuration. Check each header's connection and timeout interfaces. Stream
availability, client acceptance, buffering, and remote loss are separate from
text-command framing; no TCP operation guarantees a motion-control deadline.

## Local command loop

[SerialLocal](Serial_Local.h) is enabled by `SERIAL_LOCAL_MODE ON`. `transmit()`
queues a whole command string only if it fits; `receive()` returns the latest
response string in object-owned storage. The command queue has 256 bytes and
the response queue 128 bytes. Response `write()` returns zero on a full queue
or NUL input, and block writes return the number accepted. Check these results
rather than assuming a complete reply was buffered. ESP32 operations use a mutex.
`begin()`/`end()` control initialization; this transport needs continued
application command processing to make progress.

## ST4 byte link

[Master](Serial_ST4_Master.h) and [slave](Serial_ST4_Slave.h) implement a
clocked, bidirectional link with basic error detection/recovery over the
hand-controller connector. The master polls the transfer state machine;
24 calls exchange one byte each way. At 100 us per call the nominal rate is
about 350 characters/s. A zero byte means no data, not a transferable payload.
The nominal 12.5 Hz presence waveform distinguishes an SHC before repurposing
guide lines. This protocol is not an ordinary UART or general binary stream.

Transport delay and blocking depend on the selected implementation. OnStepX
port assignments, electrical checks, and shared-port restrictions are in
[Serial setup](../../../docs/setup/connections.md); feature presence rules are in
[Connections](../../../docs/reference/transports.md).
