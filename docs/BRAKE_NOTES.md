# Mount Brake Setup

Use `MOUNT_BRAKE ON` only with a brake-control circuit matching the firmware's
startup release behavior. GPIO controls the external circuit; it does not
supply brake-coil current.

## Configure the controls

Both mount axes must be present. Set `MOUNT_ENABLE_IN_STANDBY ON` and keep
`AXIS1_POWER_DOWN` and `AXIS2_POWER_DOWN` OFF.

| Setting | Purpose |
| --- | --- |
| `MOUNT_BRAKE_PIN` | Required brake release/pull-in output. |
| `MOUNT_BRAKE_RELEASE_STATE` | Active level of the release output. |
| `MOUNT_BRAKE_HOLD_PIN` | Optional lower-current holding control; use OFF for one-output control. |
| `MOUNT_BRAKE_HOLD_STATE` | Active level of the hold output. |
| `MOUNT_BRAKE_STARTUP_DELAY` | Wait before starting release; default 250 ms. |
| `MOUNT_BRAKE_RELEASE_DELAY` | Pull-in interval before hold handoff; default 500 ms. |
| `MOUNT_BRAKE_HOLD_DELAY` | Release/hold overlap; default 100 ms. |

Use distinct output-capable native MCU pins; expander and DAC outputs are not
accepted. Match the active levels to the actual circuit. All configured
controls inactive must mean mechanically engaged. Delay settings accept
0-10000 ms; set them for the brake/circuit, not merely to speed startup.

## Test the startup sequence

1. Check inactive control levels and mechanical engagement at power-up.
2. Confirm both drivers initialize and enable without faults.
3. Observe release after the startup delay. With a hold output, verify pull-in,
   overlap, and the handoff to lower-current holding.
4. With no hold output, verify that the release output remains active to hold
   the brake released.
5. Test the intended fault and explicit-disable behavior without an unsupported
   load that could move when drive torque changes.

Brake release occurs at startup only. A reported/latching mount motor fault
or explicit mount disable engages the brake controls and requires a reboot
before release. Clearing a driver report alone does not release it again.
Normal parking/tracking stops retain motor power under the required standby policy.

Fault observation depends on driver reporting and the mount monitor. This is
not mechanical confirmation that a brake has engaged, nor a guarantee that
brake engagement precedes every driver's internal shutdown. Check the complete
power-loss behavior of the installation.

The precise sequence, reset handling, monitoring, and fault limitations are in
the [brake reference](reference/MOUNT_CONTROL.md#brake-sequencing-and-fault-observation).

[All setup guides](README.md)
