# Connect your computer, hand controller, or website

Use the connection provided with your assembled controller. You do not need to
assign internal processor connections to operate it.

## Connect a computer

1. Power the controller as specified in its [board guide](../hardware/README.md).
2. Connect its command USB socket with a data-capable USB cable.
3. Select the controller's device/COM port in an OnStep-compatible app or driver.
   Match the communication speed supplied for that controller.
4. Connect and check that the app reports the controller and firmware version.

Close other programs using the same USB connection, including the Arduino
Serial Monitor, before connecting your astronomy software. On a board with
several USB sockets, the network-module programming socket may not control
OnStepX.

## Connect over WiFi or Ethernet

Join the controller's WiFi network, or connect through the network it has been
configured to use. Open its supplied web address. For an astronomy app, enter
the controller address and command-service port specified for that installation.

Some controllers run SmartWebServer on a separate processor. A website can open
even when that processor cannot communicate with OnStepX. Confirm that the
website reports live mount status and the OnStepX version before trying motion.
Network names, passwords, and addresses depend on the installed configuration.

## Connect a hand controller

Use the socket and cable specified for that hand controller. ST4 devices can
have different power requirements; follow the board's instructions before
changing a power jumper. A wireless hand controller needs the controller's
network details and a working link to the mount.

Once connected, test a short directional move and Stop at low speed.

## Connect a GPS receiver

An already installed GPS should set time and site after acquiring a valid fix.
Give it a clear sky view and allow acquisition time plus the normal two-minute
stabilization period. Check the displayed date, time, and location before a goto.

For a new installation, use the board's designated GPS connection and set
`TIME_LOCATION_SOURCE GPS`. Receiver output and communication speed must
match the build. The NMEA parser is built in; TinyGPSPlus is unnecessary.
Custom receiver wiring and supported messages are in the
[GPS installation details](../../src/lib/serial/CONFIGURATION.md#connect-a-gps-receiver).

## Check a terminal connection

This optional check helps distinguish a connection failure from an app setup
problem. Open the controller's command connection at its configured speed and
send one command at a time:

| Command | Check |
| --- | --- |
| `:GVP#` | Product name |
| `:GVN#` | Firmware version |

Close the terminal before reopening the astronomy app. Detailed commands and
reply formats are in the [command reference](../reference/commands.md).

## If the connection fails

| Symptom | Check |
| --- | --- |
| USB device is absent | Data cable, correct socket, controller power, and USB adapter driver |
| Device appears but app cannot connect | Selected device, communication speed, and another program holding the connection |
| Website opens but mount is disconnected | Power and connection between SmartWebServer and OnStepX |
| Replies are mixed with diagnostic text | Normal firmware configuration should have `DEBUG OFF` |
| GPS does not set time | Sky view, antenna, valid fix, and acquisition wait |

Builders configuring motor-driver links or encoder bridges can use the
[technical serial guide](../../src/lib/serial/CONFIGURATION.md).
After connecting, [check time, site, and starting position](../operate/startup.md).

[Documentation home](../README.md)
