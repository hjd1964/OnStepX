# Ethernet management

[EthernetManager](EthernetManager.h) is selected by an Ethernet
`OPERATIONAL_MODE`. It owns address configuration, stored network settings,
station targets, and DHCP maintenance. The header selects Ethernet2 on ESP8266
W5500, NativeEthernet on Teensy 4.1 mode, or Ethernet otherwise; optional mDNS
adds its declared UDP/mDNS dependency. Match the implementation to the board.

Call `init()` after pin/SPI setup. `active` means hardware initialization;
`isReady()` means an address is configured so listeners can use sockets.
A cable or DHCP server can become available later. `poll()` maintains DHCP
without resetting the interface on link loss; initialization retains its task.
`restart()` explicitly resets the interface, while `disconnect()` is ignored.
Check initialization and readiness separately when starting network services.

`setStation()` selects a 1-based remote target; hostname target lookup is not
implemented here. Defaults live in [EthernetManager.defaults.h](EthernetManager.defaults.h).
Settings persistence uses [NV](../nv/README.md), so a successful RAM update is
not immediate flash persistence.

The `cmdServer` and `webServer` subdirectories wrap listeners. TCP Stream
implementations live in [serial](../serial/README.md). Network/DHCP operations
use the underlying library's timing and hardware socket limits; they do not
provide servo deadlines or independent ownership of a shared SPI bus.

Implementation: [EthernetManager.cpp](EthernetManager.cpp). Verify static/DHCP
startup, cable loss/restoration, listeners, and motion timing under traffic on
the selected hardware. OnStepX wiring and ports belong in
[Serial setup](../../../docs/setup/connections.md).
