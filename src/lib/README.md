# Shared libraries

This directory contains reusable services, hardware drivers, and motion-control
components. Many are shared with OCS. A library can expose capabilities that an
individual application does not use; its README documents the complete library.
Project configuration still enters through `Common.h`, so these directories are
not all standalone Arduino packages. [Constants.h](Constants.h) supplies shared
symbolic selections used by those configurations.

## Library index

| Section | Responsibility |
| --- | --- |
| [1wire](1wire/README.md) | Shared Dallas/Maxim 1-Wire bus. |
| [analog](analog/README.md) | ADC units, PWM configuration, and cached handles. |
| [axis](axis/README.md) | Axis coordinates, motion, motor interfaces, and limits. |
| [bluetooth](bluetooth/README.md) | ESP32 Bluetooth master station management. |
| [calendars](calendars/README.md) | Gregorian and Julian date conversion. |
| [canPlus](canPlus/README.md) | CAN controllers, callback dispatch, and send pacing. |
| [canTransport](canTransport/README.md) | Typed CAN request/reply transactions. |
| [commands](commands/README.md) | Text framing, checksums, error codes, and channel wrappers. |
| [convert](convert/README.md) | Checked numeric, date, angle, and time strings. |
| [debug](debug/README.md) | Debug output and profiler selection. |
| [encoder](encoder/README.md) | Encoder position, velocity, readiness, and errors. |
| [environment](environment/README.md) | Indoor/outdoor measurements and native sensor drivers. |
| [ethernet](ethernet/README.md) | Ethernet addressing, DHCP servicing, and listeners. |
| [gpioEx](gpioEx/README.md) | Native, expanded, and remote GPIO routing. |
| [math](math/README.md) | CRC algorithms and incremental checksums. |
| [nv](nv/README.md) | Storage devices, shims, partitions, and persistence. |
| [pulse](pulse/README.md) | Continuous RP PIO STEP output for servo control. |
| [pushButton](pushButton/README.md) | Button events, analog comparisons, and tone detection. |
| [sense](sense/README.md) | Filtered digital and analog threshold inputs. |
| [serial](serial/README.md) | TCP, local, and ST4 Stream implementations. |
| [softSpi](softSpi/README.md) | Synchronous software SPI mode 3. |
| [sound](sound/README.md) | Buzzer and tone indications. |
| [tasks](tasks/README.md) | Cooperative scheduler and hardware timer backends. |
| [tls](tls/README.md) | Time/location sources and PPS support. |
| [tmc](tmc/README.md) | Native Trinamic register drivers and transports. |
| [watchdog](watchdog/README.md) | Watchdog monitoring and platform reset. |
| [wifi](wifi/README.md) | ESP WiFi AP/station management and listeners. |

The empty `sensors` directory has no implementation; environmental drivers live
under [environment](environment/README.md).

## Documentation ownership

Keep API contracts, units, initialization, scheduling, resource ownership,
failure behavior, dependencies, and verification beside the library. Add child
documents when a driver or algorithm needs a substantial explanation. Headers
remain the detailed declaration reference; READMEs explain how to use them.

[OnStepX setup guides](../../docs/README.md) own installation, wiring, application
configuration, and user checks. [Application references](../../docs/reference/README.md)
own mount behavior and interactions between components. User board guides
belong in [hardware support](../../docs/hardware/README.md); processor pin assignments
and shared resources belong beside [pinmaps](../pinmaps/README.md). Link to the owning
document instead of maintaining another copy of its technical explanation.
