# Serial Connection Setup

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
[command reference](reference/COMMAND_REFERENCE.md#protocol-basics).

## Connect a GPS receiver

1. Install TinyGPSPlus and select `TIME_LOCATION_SOURCE GPS`.
2. Check the pinmap's `SERIAL_GPS` assignment and `SERIAL_GPS_BAUD`; the
   shared default baud is 9600. Reserve the port for GPS after synchronization.
3. Connect receiver TX to controller RX, ground, and any required configured
   TX connection. Created `HardSerial`/`SoftSerial` ports require their RX/TX
   pin definitions as well.
4. Provide NMEA date, time, and position output and allow a valid fix. The
   default stabilization wait is two minutes; acquiring a fix can add time.
5. Verify date, time, site coordinates, and the client UTC-offset display.

A clock that appears wrong needs those settings checked before motion; increasing
slew speed or changing alignment cannot correct it.

## Connect UART drivers or an encoder bridge

For configurable TMC UART drivers, check `SERIAL_TMC`, the driver's bus wiring,
RX/TX capability, baud, and device addressing. Some standalone TMC models do
not use UART at all. Runtime status or TMCStepper StallGuard load readings
require usable communication after startup; startup success alone is not sufficient.
Signal assignments and shared-bus addressing are in
[Stepper driver wiring](reference/STEPPER_DRIVER_WIRING.md#uart-drivers).

For an encoder bridge, select `AXISn_ENCODER SERIAL_BRIDGE`, assign a dedicated
`SERIAL_ENCODER` port, and match `SERIAL_ENCODER_BAUD` (default 460800).
Confirm counts, scale, and direction before servo motion. Missing or invalid
replies are encoder faults; continue with [Servo setup](SERVO_SETUP.md).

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
[serial reference](reference/CONNECTIONS.md#serial-transport-and-library-ownership) before using it for runtime drivers.

[All setup guides](README.md)
