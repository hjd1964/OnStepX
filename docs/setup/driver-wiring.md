# Connect the mount motors and their drivers

Use the connection diagram for your [controller revision](../hardware/README.md).
An assembled controller normally already has its drivers installed and configured.

## Connect an assembled controller

1. Switch the controller off.
2. Connect each motor to its assigned mount output: RA and Dec for an equatorial
   mount, or Azimuth and Altitude for an alt-azimuth mount.
3. Secure the cables so movement will not pull on a connector.
4. Apply the specified power supply and connect your normal controls.
5. Make a brief low-speed movement on one axis, test Stop, and repeat on the other.

Do not plug or unplug motor cables while powered. A modular motor connector is
not an Ethernet connection, and similar-looking cables can have different wiring.

## If you are fitting drivers

Use the board's assembly instructions for module orientation, jumpers, motor
coil connections, supply limits, and cooling. Set current for the motor and
driver actually fitted before testing movement.

The same driver chip can be installed in different operating modes. Match
`AXIS1_DRIVER_MODEL` and `AXIS2_DRIVER_MODEL` to the board's arrangement,
including whether OnStepX configures the driver or its settings are fixed by
jumpers. Current OnStepX includes its TMC drivers; no TMCStepper or separate
TMC2209 library is needed for those paths.

For custom wiring, supported driver models, and communication/readback details,
use the [technical driver guide](../../src/lib/axis/motor/stepDir/WIRING.md).

## If a motor does not move correctly

Stop and check the selected output, motor cable, driver model, and current.
A motor that vibrates without turning can have incorrect coil pairing or an
inappropriate drive setting. Resolve this before increasing power or speed.

Continue with [direction and travel checks](mount.md#check-movement-and-reference).

[Documentation home](../README.md)
