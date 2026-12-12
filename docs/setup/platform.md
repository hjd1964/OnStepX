# Choose and test a reliable movement speed

The useful slew speed depends on the mount, motors, gearing, load, and controller.
A processor's advertised speed does not establish how fast a particular mount
can move reliably.

## Choose a realistic rate

Begin with a modest slew speed and normal acceleration. In a new firmware
configuration, `SLEW_RATE_BASE_DESIRED` sets the desired base slew rate.
A supporting client may also provide runtime speed controls; check active
settings after an update.

## Test under the expected load

1. Check brief low-speed movements in both directions and test Stop.
2. Check a longer move with room to stop and no cable snag.
3. Repeat with both mount axes and any normally used accessories active.
4. Check that tracking is smooth after slewing and that the mount reaches the
   expected position without slipping, stalling, or driver faults.
5. Increase speed gradually only while these checks continue to pass.

If motion becomes unreliable, reduce speed and investigate power, mechanical
resistance, current, acceleration, and driver temperature. Repeatedly commanding
a faster speed does not correct lost movement.

## Custom controller timing

Keep the board's established timing settings for ordinary setup.
Builders selecting a different stepping backend can use
[HAL configuration](../../src/HAL/CONFIGURATION.md) and
[calculated platform limits](../reference/platform-limits.md).
Those ceilings are not measured performance guarantees for a complete mount.

Continue with [mount checks](mount.md#check-movement-and-reference) or
[servo checks](servo.md#controller-speed-and-timing).

[Documentation home](../README.md)
