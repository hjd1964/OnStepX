# WiFi management

[WifiManager](WifiManager.h) is enabled by `OPERATIONAL_MODE WIFI` on ESP32 or
ESP8266. It configures the AP/station modes through the core WiFi libraries,
with optional mDNS. [WifiManager.defaults.h](WifiManager.defaults.h) defines
compiled AP, station, address, and fallback defaults.

Call `init()` and inspect its result and `active` state. That flag covers an
active AP or station; it is not proof that a remote host is reachable.
`setStation()` selects a 1-based configured station and updates `sta`/`staPwd`;
it does not by itself establish a new connection. `staNameLookup` controls
optional host lookup for a station target. `STA_AUTO_RECONNECT` enables the
corresponding reconnect path. Startup, disconnect, and fallback sequencing
are implemented in [WifiManager.cpp](WifiManager.cpp).

Settings are loaded once from [NV](../nv/README.md) and written through
`writeSettings()`; the AP/station structures and passwords use separate stored
records as implemented by the manager. Pending storage writes retain the NV
backend's commit behavior. Avoid simultaneous reconfiguration from independent
contexts while network consumers use the selected station pointers.

The `cmdServer` and `webServer` subdirectories wrap network listeners;
[serial](../serial/README.md) owns the TCP Stream adapters. Association, DNS,
and socket operations inherit core/library latency. Test startup, AP fallback,
station loss/reconnect, and normal motion timing under traffic on the target
board. OnStepX connection setup belongs in
[Serial setup](../../../docs/setup/connections.md).
