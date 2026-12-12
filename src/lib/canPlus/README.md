# CAN controller service

[CanPlus.h](CanPlus.h) selects a backend when `CAN_PLUS` is enabled:
Teensy FlexCAN, ESP32, MCP2515, or the serial-associated network backend.
[CanPlusBase.h](CanPlusBase.h) supplies the shared packet, callback, statistics,
and pacing interface; backend headers identify their platform dependencies.
Check the selected controller's initialization and `ready` state.

Classic CAN data frames carry up to eight bytes. Use `writePacket()` or
`beginPacket()`/`write()`/`endPacket()`. ID callbacks receive all matching
frames; message callbacks additionally match the first payload byte.
Length-aware callbacks should validate length before decoding. Registration
uses fixed arrays bounded by `CAN_MAX_CALLBACKS` (default 16 per callback kind).
Backend receive paths reject extended frames, RTR frames, and invalid lengths;
transmit RTR support is backend-dependent. Drop/send counters expose these cases.

`CAN_BAUD` defaults to 1 Mbit/s, send pacing to 10 ms, and receive polling to
2 ms. `txTryLock()` attempts a nonblocking pacing reservation; `txWait()` waits.
`rxBurst()` can temporarily accelerate polling where supported. These are
service settings, not guaranteed round-trip deadlines. Backends differ in
interrupt and polling dispatch, so callbacks must avoid lengthy work; use
[CanTransportServer](../canTransport/README.md) to defer feature commands.

This layer owns controller frames, not remote feature presence or motor-drive
protocols. Those consumers share the bus and affect its load. See
[OnStepX CAN setup](../../../docs/setup/can-peripherals.md) for wiring and node roles,
and [application presence](../../../docs/reference/transports.md#can-proxy-dispatch-and-heartbeats)
for heartbeat policy. Verify traffic, termination, loss, and timing on hardware.
