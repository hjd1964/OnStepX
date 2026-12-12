# Bluetooth master management

[BluetoothManager](BluetoothManager.h) is enabled by `SERIAL_BT_MODE MASTER`
and requires ESP32 Bluetooth support. The configured `SERIAL_BT` object owns
the underlying SPP connection. This manager selects a saved station, discovers
an available SPP channel, applies its passkey, and attempts connection.

Call `init()` after the serial/Bluetooth platform setup and check the returned
connection result. `setStation()` selects a 1-based station and updates `sta`;
it does not itself reconnect. `BluetoothStationCount` controls the fixed
station array (intended range 1-6), with defaults in
[Bluetooth.defaults.h](Bluetooth.defaults.h).

`readSettings()` loads the settings once; `writeSettings()` persists them when
`NV_BT_SETTINGS` is enabled. [NV commit rules](../nv/README.md) still apply.
`disconnect()` clears the manager's active flag; its implementation does not
call the underlying port's disconnect operation. The manager has no background
reconnection task. Discovery and connection use the underlying library's timing
and should not be treated as bounded motion-control operations.

Implementation: [BluetoothManager.cpp](BluetoothManager.cpp). Verify discovery,
pairing, reconnect, and stream traffic with the actual ESP32 core and peer.
OnStepX port roles are described in [Serial setup](../../../docs/setup/connections.md).
