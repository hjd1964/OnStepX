# Mount State and Motion Internals

Use the setup guides for [startup](../STARTUP_AUTHORITY_NOTES.md),
[goto](../GOTO_NOTES.md), [home](../HOMING_NOTES.md),
[park](../PARKING_NOTES.md), and [brakes](../BRAKE_NOTES.md). This page covers the interactions between
those operations and the position reference.

## Position sources and trust

Coordinate trust, date/time readiness, park state, and motor readiness are
separate conditions. A stored parked flag cannot grant trust. Ordinary sync,
set-park, park, unpark, and coordinate-based return home require trust;
sensed homing has a recovery path that can establish it.

Absolute mount position sources must cover both axes. Supported pairs use
servo absolute encoders or ODrive configured for absolute positioning.
Runtime/NV encoder origins use `UINT32_MAX` for unset; nonzero compile-time
`AXIS*_ENCODER_ORIGIN` values establish the corresponding origins. Origins
saved with Set Origin are used after restart. Coordinate-memory origin
initialization can establish trust immediately.

Coordinate memory restores saved coordinates rather than observing the axes.
Alternating A/B records and CRC checks protect the data; restoration also
requires the record to be marked trusted. Independent movement of the axes
invalidates the physical reference even when the stored CRC is correct.

Motor/encoder faults revoke trust while parked or disabled as well as during
motion. Limit stops and StallGuard stops alone do not revoke it. Fault reasons
remain latched until trust is reestablished or the controller restarts.
See [storage behavior](STORAGE.md) for the distinct general-settings backend.

## Pulse guiding and other operations

With `ST4_HAND_CONTROL OFF`, ST4 inputs request pulse-guide corrections at
no more than 1X. `GUIDE_SEPARATE_PULSE_RATE` selects whether they use the
separate pulse rate or the corresponding manual rate, capped at 1X.
Incoming pulse guides are rejected during slews, goto, homing, and parking,
including gaps between motion stages. ST4 release stops a correction only
when ST4 successfully started it and pulse guiding is still active.

Goto, sync, home/reset, set-park, and park cancel active pulse guides before
checking for competing guide motion. Manual slews already cancel pulse
corrections when taking over. Other guide modes retain their motion checks.
With `ST4_HAND_CONTROL ON`, button release retains its manual-stop behavior.

## Goto planning and refinement

A goto validates readiness, transforms the supplied target into the required
sky/instrument frames, chooses an orientation, checks reachability, and builds
the motion stages. Sync shares coordinate conversion/validation but changes
the coordinate mapping instead of starting that motion plan.

### Orientation and wrapping

| Internal policy | Selection |
| --- | --- |
| `PSS_EAST_ONLY`, `PSS_WEST_ONLY` | Require the specified orientation. |
| `PSS_EAST`, `PSS_WEST` | Prefer that orientation, with fallback where allowed. |
| `PSS_SAME_ONLY` | Keep the current orientation. |
| `PSS_BEST` | Select a reachable branch using the planner's motion criteria. |
| `PSS_AUTO` | Prefer an orientation permitting continued tracking through the meridian-overlap region; uses BEST for ALTAZM/ALTALT. |

Reachability depends on both orientation and the allowed shaft-angle branch.
Equivalent angular representations can have different mechanical paths.
With `AXIS1_WRAP ON`, axis 1 uses a -360 to +360 degree range and bypasses
sync-threshold coordinate-jump checks, while retaining the planner's branch
selection. Fork/non-GEM limit checks can normalize shaft angles into an
east-like representation rather than applying GEM pier-side geometry directly.

![GEM limits east of pier](<../GEM LIMITS EXAMPLE EAST OF PIER.jpg>)
![GEM limits west of pier](<../GEM LIMITS EXAMPLE WEST OF PIER.jpg>)

### Waypoints and horizon avoidance

Orientation changes can insert `GG_WAYPOINT_AVOID` and `GG_WAYPOINT_HOME`
before the destination. The home policy is configured in the
[goto guide](../GOTO_NOTES.md#center-sync-and-align). Avoidance can route
through approximately 4 or 3 hours HA before home to reduce low-altitude
passage during a side change.

Separately, equatorial `MOUNT_HORIZON_AVOIDANCE` scales axis frequencies near
the minimum altitude limit. Which axis is slowed depends on whether
declination is increasing or decreasing. This runtime heuristic does not
replace target validation or the altitude limit itself.

### Final approach

`GG_NEAR_DESTINATION_START`, `GG_NEAR_DESTINATION_WAIT`,
`GG_NEAR_DESTINATION`, and `GG_DESTINATION` support settling/refinement.
The final approach can normalize backlash by arranging a consistent last
direction. Encoder/tolerance support affects whether refinement is available;
homing, parking, and simpler cases can reduce or skip it.

Target acceptance and live limit monitoring act at different times. During
motion, the limit monitor can stop an axis, stop the mount, or abort goto.
Automatic GEM flips reuse the goto planner: a tracking limit event requests
the current sky position on the alternate side.

### Clock rebasing

The [clock-change guard](../GOTO_NOTES.md#clock-changes-during-a-slew)
compares both UTC correction and the wrapped sidereal shift, so a longitude
change is covered too. `Site::setLAST()` allows half a fractional-clock tick
for rounding at the inclusive tolerance boundary.

An excessive correction freezes target updates, disables tracking, and yields
until normal goto abort handling has stopped the axes and completed any
park/home cleanup. The replacement clock is advanced by time elapsed during
that stop before installation. For an allowed correction, whole sidereal
turns are removed from the goto reference without dropping the permitted
correction. This keeps a live goto's unwrapped RA reference continuous.

### Other geometries and no-goto builds

ALTALT has its primary axis toward the north horizon, a different singularity
pattern, and field rotation. Sector-gear and tangent-arm travel require
specialized reachability/origin handling. These modes use the same planning
framework with geometry-specific conversions and bounds.

With `GOTO_FEATURE OFF`, coordinate conversion, sync, tracking, and limit
handling still exist, but automatic goto/home motion is unavailable.

## Sensed homing and coordinate resets

Mount home requests enter guide-home coordination; each axis performs
`Axis::autoSlewHome()`. An active home input initially selects forward travel
off the switch; an inactive input selects reverse travel toward it. Expected
transitions stop the axis and advance `HOME_FAST`, `HOME_SLOW`, and usually
`HOME_FINE`. A correction approach can precede the final pass if the slow
pass leaves the input in the wrong state.

If no explicit timeout is supplied, home travel bounds and slew rate determine
it. Timeout, motion errors, motor faults, or conflicting common min/max sense
can abort the search. `home.guideDone(true)` performs an authoritative reset;
failure attempts non-authoritative recovery and marks home failed. Coordinate
memory is marked untrusted during the search, including if power is lost.

A home reset stops tracking, clears rate offsets and goto first-use state,
and restores applicable backlash/slow-slew defaults. Coordinate and motor
counter changes depend on the position source and reset authority:

| Context | Reset behavior |
| --- | --- |
| Authoritative home/origin workflow | Can establish trust and capture nominal indexes. |
| Ordinary non-authoritative reset | Cannot grant missing/revoked trust. |
| Absolute motor encoder or accepted external absolute position | Subsequent resets preserve motor counters and instrument coordinates; startup explicitly establishes the home mapping before encoder counter initialization. |
| No absolute source, with sync limits active | Both axes must pass the sync-limit checks before home instrument coordinates change; motor positions and the nominal sync reference are retained. |

Automatic home at boot uses this same machinery. Failure does not silently
establish home or allow startup to continue as though the search succeeded.

### Home offsets and reversal

With `MOUNT_HOME_AT_OFFSETS OFF`, sensed home resets at the switch-derived
reference, then can make an offset finishing move toward logical home.
With it ON, the offsets are folded into the computed home position itself.
Offsets use arcseconds; the commands are listed in the
[home guide](../HOMING_NOTES.md#offsets-and-reversal).

Stored home-sense reversal is applied through `setReversal()` above the raw
Sense state. Equatorial axis 1 also has southern-hemisphere interpretation;
changing the electrical trigger and changing home reversal are separate inputs.

## Park electrical phase and landed coordinates

Step/dir parking rounds pulse position onto a four-full-step electrical-cycle
grid at tracking microstep resolution. Residual backlash contributes to pulse
position without changing pointing coordinates. Nonzero target tolerances can
finish short of that grid; exact grid arrival requires zero target tolerance.

The grid assumes the relationship between motor counters and driver sequencer
phase established at initialization. Counter re-zeroing, including some home
resets, does not reset the sequencer. Driver disable/enable does not reset it
either. An adjustment by whole four-full-step cycles preserves the reference;
home operations retaining motor counters do not disturb it. Preserving PEC's
worm index alone does not preserve electrical phase.

Backlash remains disabled throughout parking, including with
`GUIDE_DISABLE_BACKLASH ON`. New backlash settings are saved immediately and
applied when parking completes or aborts. New goto requests return 4 while
parking and leave the operation running; explicit abort marks the stopped
mount unparked.

Successful park saves actual landed coordinates separately as `PARK_AXES`.
Unpark restores those directly, without rounding again; the configured park
destination stays unchanged. Older records retain the previous restoration
behavior until a successful park records landed coordinates. `PARK_SETTINGS`
keeps its existing format.

The legacy unpark-from-home path is restricted to reported home, coordinate
memory OFF, a non-strict startup policy, and no external absolute authority.
It assigns saved park coordinates without a slew; it is not a request to move
the physical mount home first. Normal startup/unpark steps are in the
[park guide](../PARKING_NOTES.md#resume-after-power-off).

## Brake sequencing and fault observation

Inactive brake levels are written before and after output configuration,
before mount motor initialization. Driver calibration runs with brakes
engaged; release requires successful initialization, both motors reporting
enabled, and no observed fault. Asynchronous enable acknowledgement has up
to one second before the release sequence begins.

The release state machine waits the startup delay, asserts pull-in, waits
the release delay, then optionally asserts hold, waits the overlap delay,
and deasserts pull-in. Without a hold output, pull-in remains asserted.
Startup waits service the scheduler, including the fault monitor.

A mount task samples motor fault reports every 10 ms; driver status-update
latency still applies. A fault seen by that task or `Mount::motorFault()`
deactivates the brake controls and latches until reboot. Explicit disable
also engages them; release occurs only during startup. Monitor creation,
motor enable, or initialization failure leaves brakes engaged.

A transient report clearing before mount observation can be missed. A servo
can shut down its own driver before the mount sees its fault. This mechanism
therefore provides neither mechanical engagement feedback nor a guaranteed
brake-before-driver-shutdown ordering.

`:ERESET#` and absolute-origin restart explicitly disable the mount before
flushing storage and resetting. If flush fails and reset is cancelled, the
mount remains disabled with brakes engaged. Calibration has no success
return; subsequent readiness/fault reports govern release.

## Sources

- [Goto planner](../../src/telescope/mount/goto/Goto.cpp) and
  [clock rebasing](../../src/telescope/mount/site/Site.cpp)
- [Home controller](../../src/telescope/mount/home/Home.cpp),
  [axis search](../../src/lib/axis/Axis.cpp), and
  [park controller](../../src/telescope/mount/park/Park.cpp)
- [Startup authority](../../src/telescope/mount/startupAuthority/StartupAuthority.cpp) and
  [brakes](../../src/telescope/mount/Mount.brake.cpp)

[Advanced topics](README.md)
