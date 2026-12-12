# Go to an object and verify alignment

Use this guide after [axis motion](../setup/mount.md) or [servo setup](../setup/servo.md)
is working. A goto moves to a target; Sync assigns the current physical pointing
to a supplied sky coordinate. Sync does not move the mount to that coordinate.

## Prepare the first goto

1. Check date, time, UTC offset, latitude, and longitude in the connected client.
2. Establish the physical reference and coordinate trust using
   [Startup setup](startup.md).
3. Confirm the mount is unparked, drivers are healthy, and Stop works.
4. Check axis travel, horizon/overhead, and GEM meridian limits against actual
   clearance. Start with a modest slew speed and a nearby reachable target.
5. Watch both axes and stop if the chosen path would contact an obstruction or
   wind a cable beyond its allowed travel.

An accepted command starts an operation; wait for completion before treating
the mount as settled. The target and the route to it must both be usable.

## Center, sync, and align

Use the alignment workflow offered by your OnStep-compatible client. Center
the actual known object before accepting its position. Check that you selected
the correct object and sky coordinates before Sync or an alignment acceptance.
Do not use Sync to conceal an incorrect axis scale or direction.

For GEM mounts, verify pier-side behavior as well as pointing. Meridian flips
can use home waypoints or pause there, depending on the configured/runtime
settings. Prove the route manually before relying on automatic flips.
`MFLIP_HOME_DEFAULT` selects OFF, VISIT, or PAUSE; saved runtime settings may
supersede that default.

## If a goto is rejected or stops

| Symptom | Check first |
| --- | --- |
| Rejected before moving | Parked state, clock/site readiness, coordinate trust, driver faults, and target limits. |
| Stops at horizon, overhead, or meridian | Target/path geometry, actual limit settings, and correct physical reference. |
| Moves to a wrong position | Axis scale, microsteps, reversal, site/time, alignment, and pier side. |
| Pauses near home during a flip | The configured home waypoint/pause policy. |
| Accepts a new clock then aborts | The clock-change protection described below. |

Use Stop (`:Q#` at the protocol level) to abort an active slew. A rapid-stop
ramp still needs stopping distance. Resolve the cause before requesting a new goto.

## Clock changes during a slew

A date/time correction greater than `GOTO_TIME_CORRECTION_LIMIT` seconds
(default 60), or an equivalent sidereal shift from a longitude update, aborts
an active goto. Both axes use the rapid-stop ramp, tracking turns off, and
the corrected clock is applied after abort handling. Request a fresh goto.

The tolerance measures the correction, not the elapsed duration of the slew.
A goto lasting longer than one minute does not itself trigger this guard.
Set/check the clock and site before movement, especially after an RTC battery
problem or when a newly connected client supplies date/time automatically.

Pier-side policies, special geometries, routing stages, return codes, and
no-goto behavior are in the [goto reference](../reference/mount-control.md#goto-planning-and-refinement) and
[command tables](../reference/commands.md#goto--sync--alignment).

## Continue

After nearby targets and the permitted routes work, [test park](park.md).
With stable tracking and guiding, you can [record PEC](pec.md).

[Documentation home](../README.md)
