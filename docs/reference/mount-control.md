# Mount State and Motion Internals

Use the setup guides for [startup](../operate/startup.md),
[goto](../operate/goto.md), [home](../operate/home.md),
[park](../operate/park.md), [brakes](../setup/brakes.md), and
[Tracker](../setup/tracker.md). This page covers the interactions between
those operations and the position reference.

## Position sources and trust

Coordinate trust, date/time readiness, park state, and motor readiness are
separate conditions. A stored parked flag cannot grant trust. Ordinary sync,
set-park, park, unpark, and coordinate-based return home require trust;
ordinary two-axis sensed homing has a recovery path that can establish it.

Absolute mount position sources must cover both axes. Supported pairs use
servo absolute encoders or ODrive configured for absolute positioning.
The mount-axis `AXIS*_ENCODER_ORIGIN` settings default to `ENCODER_ORIGIN_UNSET`
(`INT32_MAX`), which loads the signed V2 origin from NV. An explicit configured
`0` is translated to unset for compatibility; a `0` stored in NV is a valid
origin. Other configured offsets establish the corresponding origins directly.
Rejected local origins cannot establish trust. SerialBridge calibrates and stores
its own origins; OnStepX does not require local origin records for those axes.
Local origins saved with Set Origin are used after restart. Coordinate-memory origin
initialization can establish trust immediately.

SerialBridge Set Origin forwards `:SO#` to the bridge, changing its reference
immediately. This path does not latch the local-origin drive inhibition. If
OnStepX has no automatic reset support or the restart is cancelled by a serial
flush failure, the servos can remain enabled or be reenabled with targets from
the previous reference. This is an accepted commissioning limitation: affected
installations should leave SmartWebServer's `DISPLAY_COORDINATE_ORIGIN OFF` and
set the bridge origins manually with servo drives disabled. Restart OnStepX and
verify the recovered position before enabling motion. Origin setup is normally
a one-time installation operation.

Coordinate memory restores saved coordinates rather than observing the axes.
Alternating A/B records and CRC checks protect the data; restoration also
requires the record to be marked trusted. Independent movement of the axes
invalidates the physical reference even when the stored CRC is correct.

NV faults block/revoke trust with `NV_INIT_ERROR_REVOKES_AUTHORITY ON` (default).
Turning it OFF disables only that storage check; motor/encoder fault handling
still applies. Repair storage faults and restart through the normal startup
workflow; clearing data can remove origins and park records.

Motor/encoder faults revoke trust while parked or disabled as well as during
motion. Limit stops and StallGuard stops alone do not revoke it. Fault reasons
remain latched until trust is reestablished or the controller restarts.
See [storage behavior](../../src/lib/nv/README.md) for the distinct general-settings backend.

## Startup policy and motion before readiness

`MOUNT_STARTUP_MODE` selects the trust policy:

| Policy | Startup trust |
| --- | --- |
| `SA_AUTO` | Grants initial session trust on a basic mount. With absolute encoders or coordinate memory, requires a valid position from that source. |
| `SA_STRICT` | Requires a valid absolute/memory position or successful ordinary two-axis sensed homing. |
| `SA_PERMISSIVE` | Grants initial session trust regardless of configured position sources; runtime fault revocation still applies. |

Ordinary sync and a plain home reset cannot establish missing or revoked trust.
Ordinary two-axis sensed homing can establish it, subject to its date/time, parked-state, motion,
and hardware checks. Paired trusted absolute positions from SWS v2.10d or later
can also establish trust when accepted by OnStepX.

Software limits require trust and valid date/time. Before initial trust,
directional guiding is allowed on basic mounts. With coordinate memory it
requires both records to be absent; invalid/untrusted records do not reopen
that permission. Absolute encoders with coordinate memory OFF permit initial
guiding, but not guiding after established trust is revoked.
`GUIDE_TIME_NO_LIMITS` defaults to five seconds per command; zero disables the
timeout. Pulse and spiral guides are rejected while software limits are disabled.

`TRACK_AUTOSTART ON` permits tracking without active software limits and can
start an unparked equatorial mount before date/time is ready when automatic
homing is not configured. `TRACK_WITHOUT_LIMITS ON` permits requested tracking
without active software limits. Neither grants trust nor bypasses goto, sync,
or unpark checks. Hardware protections remain active.

Coordinate memory requires supported FRAM and mechanics that cannot move
independently of their drive while powered down. The general settings-memory
backend is separate from this feature.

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
With `ST4_HAND_CONTROL ON`, a hand-controller direction press aborts an active
goto or park. At a meridian-flip home pause, it continues the goto instead.
Button release retains its manual-stop behavior.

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

![GEM limits east of pier](../hardware/images/gem-limits-east-of-pier.jpg)
![GEM limits west of pier](../hardware/images/gem-limits-west-of-pier.jpg)

### Waypoints and horizon avoidance

Orientation changes can insert `GG_WAYPOINT_AVOID` and `GG_WAYPOINT_HOME`
before the destination. The home policy is configured in the
[goto guide](../operate/goto.md#center-sync-and-align). Avoidance can route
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

The [clock-change guard](../operate/goto.md#clock-changes-during-a-slew)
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

Tangent-arm mounts support only single-axis tracking compensation. A saved
dual-axis mode is restored as its single-axis equivalent; dual-axis mode requests
and nonzero Dec tracking-rate offsets are rejected.
`MOUNT_COORDS_MEMORY` must be OFF on sector-gear and tangent-arm mounts.
When both a sector gear and a tangent arm are configured, home switches must be
configured for both axes or neither axis.

Mount home requests enter guide-home coordination; each axis performs
`Axis::autoSlewHome()`. An active home input initially selects forward travel
off the switch; an inactive input selects reverse travel toward it. Expected
transitions stop the axis and advance `HOME_FAST`, `HOME_SLOW`, and usually
`HOME_FINE`. A correction approach can precede the final pass if the slow
pass leaves the input in the wrong state.

If no explicit timeout is supplied, home travel bounds and slew rate determine
it. Timeout, motion errors, motor faults, or conflicting common min/max sense
can abort the search. For ordinary two-axis homing, `home.guideDone(true)`
performs an authoritative reset; a failed search does not assign home coordinates.
An ordinary switch search revokes coordinate trust; a stopped or failed search
leaves it untrusted, while a successful two-axis search can establish trust. Sector-gear and
tangent-arm searches center the mechanism and cannot establish missing trust.
They retain both the pointing model and any alignment in progress.
Motor or encoder faults and incomplete coordinate resets can revoke trust.
Coordinate memory is marked untrusted during the search, including if power is lost.

Ordinary home operations retain the completed pointing model and cancel an
unfinished alignment. Unsensed return to home uses mount coordinates without
the pointing model and does not reset the axis coordinate reference on arrival.

A home reset stops tracking, clears rate offsets and goto first-use state,
and restores applicable backlash/slow-slew defaults. Coordinate and motor
counter changes depend on the position source and reset authority:

| Context | Reset behavior |
| --- | --- |
| Authoritative home/origin workflow | Can establish trust and capture nominal indexes. |
| Ordinary non-authoritative reset | Cannot grant missing/revoked trust. |
| Absolute motor encoder or accepted external absolute position | Subsequent resets preserve motor counters and instrument coordinates; startup explicitly establishes the home mapping before encoder counter initialization. |
| Non-authoritative reset, no absolute source, with sync limits active | Motor positions are retained. Sync-distance checks apply and the nominal sync reference is retained, unless the reset is an explicit Home/Reset or an unsensed alignment-start reset in a non-strict startup mode; those resets establish a new nominal reference. A successful sensed home also establishes a new reference without these checks. |

`MOUNT_STARTUP_MODE SA_AUTO` or `SA_PERMISSIVE` bypasses axis sync-distance checks
for an explicit Home/Reset and for the unsensed reset at the start of an alignment.
`SA_STRICT` retains those checks when limits are enabled. With coordinate memory
enabled, `SA_AUTO` and `SA_STRICT` have similar startup trust requirements, but
differ in this reset policy. The motor counters are retained, and after both axes
are updated successfully the reset captures a new nominal sync reference for later
Syncs. This does not establish a new coordinate origin or restore missing/revoked
trust. Normal Sync, startup and park restoration
retain their existing behavior. Use it only when the mount is physically at home:
an incorrect home position can make the coordinate-based motion limits incorrect.

Automatic home at boot uses this same machinery. Failure does not silently
establish home or allow startup to continue as though the search succeeded.

### Home offsets and reversal

With `MOUNT_HOME_AT_OFFSETS OFF`, sensed home resets at the switch-derived
reference, then can make an offset finishing move toward logical home.
With it ON, the offsets are folded into the computed home position itself.
Offsets use arcseconds; the commands are listed in the
[home guide](../operate/home.md#offsets-and-reversal).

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

Successful parking retains servo power and suspends servo idle power-down.
Step/dir axes follow `MOUNT_ENABLE_IN_STANDBY`. Same-session Unpark retains the
live counters, feedback and coordinate basis, including on mixed servo/stepper
mounts. Servo idle power-down settings resume after Unpark, abort or failed
parking. Cold-start restoration continues to use the saved park records.

For a successfully parked mount whose coordinate authority is already trusted,
the internal home reset used during restoration bypasses sync-distance thresholds.
It prepares the coordinate basis before restoring the saved park position; it
does not move the mount home. Ordinary Sync, plain home resets, and the legacy
unpark-from-home path retain their sync-threshold checks. This distinction applies
with coordinate memory either ON or OFF.

The legacy unpark-from-home path is restricted to reported home, coordinate
memory OFF, a non-strict startup policy, and no external absolute authority.
It assigns saved park coordinates without a slew; it is not a request to move
the physical mount home first. Normal startup/unpark steps are in the
[park guide](../operate/park.md#resume-after-power-off).

## Brake sequencing and fault observation

Enable `MOUNT_BRAKE ON` only with both mount axes configured,
`MOUNT_ENABLE_IN_STANDBY ON`, and both axis power-down options OFF.

| Setting | Purpose |
| --- | --- |
| `MOUNT_BRAKE_PIN` | Required release/pull-in output |
| `MOUNT_BRAKE_RELEASE_STATE` | Active release level |
| `MOUNT_BRAKE_HOLD_PIN` | Optional holding output; OFF for single-output control |
| `MOUNT_BRAKE_HOLD_STATE` | Active holding level |
| `MOUNT_BRAKE_STARTUP_DELAY` | Before release; default 250 ms |
| `MOUNT_BRAKE_RELEASE_DELAY` | Pull-in interval; default 500 ms |
| `MOUNT_BRAKE_HOLD_DELAY` | Pull-in/hold overlap; default 100 ms |

Use distinct output-capable native MCU pins; expander and DAC outputs are not
accepted. Inactive controls must mean mechanically engaged. Delays accept
0–10000 ms. The external circuit supplies brake-coil current.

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

## Tracker persistence and Dec inhibition

Tracker uses fork-style equatorial motion without flips. Dec's software motor
remains logically enabled and advances counts while its dedicated physical
enable stays inactive. Calibration and StallGuard motion detection are skipped
for that unused driver. Brake readiness still sees two enabled software motors.
Software position/sync limits are bypassed; physical limit and fault handling
remain active.

Before Tracker starts, both coordinate-memory records are present and marked
untrusted even with coordinate memory configured OFF. A read/write/flush failure
blocks startup. Tracker neither restores nor saves coordinate memory, including
after Set Origin, but grants session trust for its motion commands. Returning
to ordinary mode does not reopen first-time commissioning: coordinate memory
requires an explicit new origin. A saved Tracker selection without compiled
support blocks mount startup until a supported type is selected and restarted.

## Sources

- [Goto planner](../../src/telescope/mount/goto/Goto.cpp) and
  [clock rebasing](../../src/telescope/mount/site/Site.cpp)
- [Home controller](../../src/telescope/mount/home/Home.cpp),
  [axis search](../../src/lib/axis/Axis.cpp), and
  [park controller](../../src/telescope/mount/park/Park.cpp)
- [Startup authority](../../src/telescope/mount/startupAuthority/StartupAuthority.cpp),
  [brakes](../../src/telescope/mount/Mount.brake.cpp), and
  [Tracker](../../src/telescope/mount/Mount.tracker.cpp)

[Advanced topics](README.md)
