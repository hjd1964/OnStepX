# Connect a client, GPS, or serial device

Use this guide for computer command ports, GPS, UART motor drivers, and serial
encoder bridges. Check the pinmap before assigning a port: a name such as
`Serial1` has board-specific pins and availability.

## Plan the ports

Give independent devices separate ports. A command channel, GPS receiver,
encoder bridge, motor bus, and debug stream must not compete for the same UART.
Some driver buses intentionally share addressed devices; follow that driver's
bus wiring and addressing requirements rather than sharing arbitrary roles.

For a UART, match voltage and baud, cross TX to RX as needed, and connect
signal grounds. Use a suitable transceiver for RS-232/RS-485 equipment. USB
virtual serial is a connection to a host, not an extra TTL UART on GPIO pins.

## Connect a computer

1. Use `SERIAL_A`, normally the main USB/serial command connection, and match
   `SERIAL_A_BAUD_DEFAULT` in the client.
2. Enable another `SERIAL_B_BAUD_DEFAULT` through `SERIAL_E_BAUD_DEFAULT`
   only where the pinmap provides that command port.
3. Send `:GVP#` or `:GVN#` from a terminal and confirm the product/version reply.
4. Keep debug output separate or set `DEBUG OFF` for normal client operation.

The defaults in another installation are not a guarantee of this controller's
baud rate. Full framing and reply rules are in the
[command reference](../../../docs/reference/commands.md#protocol-basics).

## Connect a GPS receiver

1. Select `TIME_LOCATION_SOURCE GPS`; the NMEA parser is built in.
2. Check the pinmap's `SERIAL_GPS` assignment and `SERIAL_GPS_BAUD`; the
   shared default baud is 9600. Reserve the port for GPS after synchronization.
3. Connect receiver TX to controller RX, ground, and any required configured
   TX connection. Created `HardSerial`/`SoftSerial` ports require their RX/TX
   pin definitions as well.
4. Enable standard RMC output for UTC date/time and position, and GGA for
   altitude. GP, GN, and other standard talker IDs are supported. Allow a valid
   fix and the default two-minute stabilization wait; acquiring a fix can add time.
5. Verify date, time, site coordinates, and the client UTC-offset display.

TinyGPSPlus is not required. The built-in parser validates sentence checksums,
calendar/time fields, and position bounds. Explicit fix loss or stale reception
restarts acquisition's stabilization wait. The receiver remains polled until the
site/time handoff, then its serial link closes as before. With PPS enabled,
paired RMC date/time samples retain their pulse association; otherwise time
uses the NMEA fraction and sample age. See [GPS driver notes](../tls/gps/README.md).

A clock that appears wrong needs those settings checked before motion; increasing
slew speed or changing alignment cannot correct it.

## Connect UART drivers or an encoder bridge

For configurable TMC UART drivers, check `SERIAL_TMC`, the driver's bus wiring,
RX/TX capability, baud, and device addressing. Some standalone TMC models do
not use UART at all. Runtime status or native TMC StallGuard load readings
require usable communication after startup; startup success alone is not sufficient.
Signal assignments and shared-bus addressing are in
[Stepper driver wiring](../axis/motor/stepDir/WIRING.md#uart-drivers).

For an encoder bridge, select `AXISn_ENCODER SERIAL_BRIDGE`, assign a dedicated
`SERIAL_ENCODER` port, and match `SERIAL_ENCODER_BAUD` (default 460800).
Confirm counts, scale, and direction before servo motion. Missing or invalid
replies are encoder faults; continue with [Servo setup](../../../docs/setup/servo.md).

## Check a terminal connection

Connect to the configured command port/baud and send one command at a time:

| Command | Expected use |
| --- | --- |
| `:GVP#` | Read the product name. |
| `:GVN#` | Read the firmware version. |
| `:GU#` | Read mount status when the mount feature is present. |
| `:Q#` | Stop slews / abort an active goto. |

Commands normally start with `:` and end with `#`. Replies vary: some end in
`#`, some are single numeric results, and some operations have no reply.
Check the specific table instead of assuming every reply ends in `#`.
An accepted movement request is not arrival confirmation.

A command can be absent when its feature is not compiled in. Use the current
[protocol rules](../../../docs/reference/commands.md#protocol-basics) and subsystem
tables for return codes and parameter formats. Keep debug text off the command
stream during normal client operation.

## Troubleshooting

| Problem | Check first |
| --- | --- |
| No reply | Port, baud, command framing, TX/RX wiring, ground, and power. |
| Mixed or corrupt replies | Shared roles, debug text, signal levels, and cable noise. |
| GPS never sets time | NMEA output, receiver baud, RX pin, sky view, and acquisition wait. |
| Driver starts but runtime status fails | Continuing UART availability and driver communication wiring. |
| Encoder bridge faults | Dedicated port, baud, valid replies, and bridge power. |
| Works only on another board | Pinmap assignments and available UART/USB resources. |

Hardware UART is generally the better fit for continuing high-rate traffic.
Software serial has platform and interrupt-load constraints; see the
[serial reference](../../../docs/reference/transports.md#serial-transport-and-library-ownership) before using it for runtime drivers.

## Continue

After the link works, return to [controller setup](../../../docs/setup/controller.md),
[servo setup](../../../docs/setup/servo.md), or [time/site and startup](../../../docs/operate/startup.md) for the connected device.

[Documentation home](../../../docs/README.md)
