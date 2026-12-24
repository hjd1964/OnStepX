# Park and resume after power-off

Parking moves to a saved destination and records successful arrival. Saving a
park destination, parking, and restoring/unparking are separate operations.
They require a trusted coordinate reference; park state does not create one.

## Save and test a park position

1. Establish normal motion and a valid [startup reference](startup.md).
2. Move to the wanted physical park position with clearance for the telescope,
   cables, and any enclosure movement.
3. Save Set Park. This saves the destination without parking the mount.
4. Move a short distance away, request Park, and wait for a successful parked
   status. An accepted request alone is not completion.
5. Test Unpark and a short move, then park successfully again before power-off.

Park positions use mount coordinates, so changing the pointing model does not
change the destination. The model is retained during parking. After updating,
save and test a new park position; previously saved park positions and parked
state are not retained.

| Protocol command | Purpose |
| --- | --- |
| `:hQ#` | Save the current park destination. |
| `:hP#` | Request parking. |
| `:hR#` | Restore/unpark and start tracking; this does not slew back to park. |
| `:Q#` | Abort the active parking slew. |

A new goto, manual direction request, or Reset at Home does not cancel an
active park. Use Stop explicitly, then wait for the axes to stop.

Successful parking keeps mount servos powered so they hold their position.
Servo idle power-down is suspended while parking and parked, then restored
when Unpark resumes operation or parking is aborted. Same-session Unpark keeps
the live coordinate reference. Step/dir axes follow the normal standby policy.

## Resume after power-off

1. Leave the axes at the saved physical park position while powered off when
   relying on saved park coordinates.
2. Restore controller and drive power, supply valid date/time and site, and
   check startup status.
3. With `TRACK_AUTOSTART OFF`, successful parked-position restoration leaves
   the mount parked with tracking off; use Unpark to resume.
4. With `TRACK_AUTOSTART ON`, successful restoration also unparks and starts
   tracking. Enable that behavior only when it matches the installation.

Do not reset home while resuming from a valid parked position. If the axes
moved independently of the saved reference, establish their actual reference
using the appropriate home/origin workflow before normal motion.

## Position accuracy and faults

Step/dir parking uses an electrical-cycle grid. If relying on that behavior,
retain the original relationship between motor counters and driver phase;
arbitrary counter re-zeroing can break it. Disable/enable does not establish a
new sequencer zero. Exact target arrival also depends on target tolerance.
See the [stepper parking details](../reference/mount-control.md#park-electrical-phase-and-landed-coordinates).

A motor/encoder fault, missing origin, or invalid coordinate memory cannot be
repaired by Unpark. After motor/driver power loss, restore power and restart
OnStepX to repeat initialization. Follow
[startup recovery](../maintain/troubleshoot.md#recover-after-a-fault) for faults.

Stored landed positions, backlash handling, older park records, and legacy
unpark behavior are in the [parking reference](../reference/mount-control.md#park-electrical-phase-and-landed-coordinates).

## Continue

After a successful restart/unpark test, [check saved settings](../maintain/settings.md)
and verify a short move before returning to normal operation.

[Documentation home](../README.md)
