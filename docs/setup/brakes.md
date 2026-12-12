# Check mount brake operation

Use brake support only on a controller built with a compatible brake-control
circuit. For an assembled system, retain the builder's brake and motor-power
settings. The motor must support the load while the brake is released.

## Test the startup sequence

1. Begin with the mechanism supported as required by the installation.
2. Check that the brake is engaged before startup.
3. Power on and confirm both motor drivers are ready before release.
4. Observe the release and, where fitted, transition to the holding control.
5. Check normal movement, stopping, and stationary holding.

Brake release occurs at startup. A latched motor fault or explicit mount disable
engages the brake controls and requires a restart before release. Clearing a
driver error alone does not release the brake again. Normal parking or stopping
tracking retains motor power with the required configuration.

An electronic status report does not confirm mechanical brake engagement.
Test the installation's fault and power-loss behavior using its supported-load
procedure.

## Configure a new installation

Both mount axes must be present. The builder must keep motor power available
in standby and configure output levels and release timing for the fitted brake.
Use the [brake configuration and sequence reference](../reference/mount-control.md#brake-sequencing-and-fault-observation)
before enabling the feature.

After checks pass, return to [mount movement checks](mount.md#check-movement-and-reference)
and [startup](../operate/startup.md).

[Documentation home](../README.md)
