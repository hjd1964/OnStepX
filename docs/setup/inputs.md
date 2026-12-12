# Check home and limit switches

A home switch helps the controller find a repeatable starting position.
A limit switch reports a travel boundary. They serve different purposes;
identify each fitted switch before testing it.

## Check the installation

Use the switch connection supplied for your controller and board revision.
If you are adding switches, follow its [board guide](../hardware/README.md).
Leave unfitted inputs disabled.

With the mount stopped, watch the switch status in the supporting website or
diagnostic display. Operate and release each switch by hand where accessible.
The displayed state must change reliably and have the correct meaning.
A reversed or flickering indication needs correction before an automatic move.

Some home sensors indicate which side of home the axis occupies, rather than
only a narrow point. Check the state on both sides of the intended home
transition using the build's test procedure.

## Test before relying on the input

1. Start near the switch with room to stop, using the lowest practical speed.
2. Check that the correct axis and switch are reported.
3. Test stopping at a limit and the permitted movement away from it.
4. For home switches, follow [Find home](../operate/home.md) and watch the entire test.
5. Repeat with the normal motors and communications running to reveal interference.

Switch filtering can suppress chatter but also delay recognition. Correct
mounting, cable routing, and electrical setup before increasing filtering.
A switch indication alone does not prove there is enough stopping distance.

## If you are configuring a new build

The builder must match each input's active state and filtering to the installed
circuit. Settings and examples, including analog thresholds, are in
[Sense configuration](../../src/lib/sense/CONFIGURATION.md).
An input requesting park is different from a sensor confirming physical position.

Once indications are correct, [test home](../operate/home.md) or return to
[mount movement checks](mount.md#check-movement-and-reference).

[Documentation home](../README.md)
