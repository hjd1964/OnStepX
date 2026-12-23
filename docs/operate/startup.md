# Start an observing session

Before a goto, the controller needs the correct time and observing site, and a
position reference matching where the mount is physically pointing.
A coordinate on the display does not prove the mount is actually there.

## Check date, time, and location

Check the date, time, UTC offset, latitude, and longitude in the connected
website or client. Supply them from the client if the controller has no fitted
clock or GPS. Location can be restored from the last session; check it when
moving to another site.

An installed GPS needs a valid fix and acquisition time. A battery-backed
clock should retain time after power-off. Correct these readings before motion.

## Choose the starting procedure

| Mount condition | What to do |
| --- | --- |
| Basic mount, no position sensors | [Begin at physical home or sync](#by-user-action) |
| Home switches fitted | [Find home](#from-home-switches) |
| Previously parked and left unmoved | [Resume from park](#starting-from-park) |
| Absolute encoders or saved position memory | [Check recovered position](#from-absolute-encoders-or-coordinate-memory) |
| Position uncertain after a fault or independent movement | [Recover the reference](../maintain/troubleshoot.md#recover-after-a-fault) |

### By user action

On a basic mount with the normal startup configuration, OnStepX assumes home
at power-on. Put the mount at the home orientation specified for your mount
before switching on. If you instead use the direction buttons to reach physical
home after switching on, stop there and use **Reset Home** before a goto.

Another supported workflow is to point at a known object and sync its
coordinates. Sync corrects the coordinate reference; it does not move the mount.
It is available only when the controller's configured startup checks permit it.

Do not declare an arbitrary position to be home just to clear an error.
Strict startup configurations and a reference lost after a fault need their
proper recovery procedure.

### From home switches

On an ordinary mount with switches on both axes, run **Find Home** and observe
the search. A successful sensed home establishes the physical reference. Sector
gear and tangent arm centering retains an existing reference but cannot establish
one that is missing. An interrupted search retains the existing reference; check
the result before continuing. See [Home checks](home.md).

### From absolute encoders or coordinate memory

Allow the configured source to recover the position, then check readiness and
the displayed position before proceeding. If the origin has never been set,
use [First-time origin setup](#first-time-origin-setup).

Saved coordinate memory does not measure physical movement. The mount must not
move independently of its drive, including while switched off. Absolute encoders
also need a valid origin for both axes.
Coordinate memory must be OFF on sector-gear and tangent-arm mounts; the user
is responsible for maintaining their position reference.

## Starting from park

Park successfully before switching off and leave the axes at that position.
At the next startup, check time and location, then use **Unpark** or the
configured park-restoration procedure. Do not reset home while physically parked.

If clutches were released or the mount otherwise moved without the controller
knowing, reestablish its real position first. See [Park and resume](park.md).

## First-time origin setup

Do this when installing absolute encoders or coordinate memory, not as a routine
session-start or fault-clear action.

1. Physically establish the known home/origin and stop motion and tracking.
2. Use the origin control appropriate to the installed position source.
3. Complete any required restart and check that the recovered position is correct.

For OnStepX absolute-encoder servos or mount coordinate memory, a supporting
SmartWebServer/Website can show **Set Origin** on the Mount page when its
`DISPLAY_COORDINATE_ORIGIN` option is enabled.

For SerialBridge servos, if OnStepX cannot reliably complete the automatic
restart after **Set Origin**, leave `DISPLAY_COORDINATE_ORIGIN OFF` in
SmartWebServer. The bridge changes its encoder reference immediately, and this
path does not keep the servos inhibited until restart. Perform the one-time
origin setup manually on the bridge with the servo drives disabled, then restart
OnStepX and verify the recovered position before enabling motion.

For encoders hosted by SmartWebServer, use **Set Origin** on its Encoders page.
That uses OnStepX's current axis coordinates, so first make those coordinates
match the physical position using the installation's origin procedure.

Local absolute-encoder origins take effect after restart; supported platforms restart
automatically. Once local encoder calibration starts, the drives stay disabled
until restart, including if calibration or saving fails. Correct any reported
failure before restarting. Coordinate-memory origin setup can establish the reference
immediately. Detailed requirements are in the
[position-source reference](../reference/mount-control.md#position-sources-and-trust).

With an unset BiSS-C origin, the encoder uses origin zero and continuously counts
wrap crossings for manual commissioning. The servo uses those readings for
feedback, including across multiple encoder revolutions. This temporary turn
count is lost at restart and does not establish coordinate trust; goto and
tracking remain blocked until Set Origin saves the physical home reference and
the controller restarts. Movement between valid readings must stay below half
an encoder revolution. Normal strict single-turn checks resume with a saved origin.

Directly connected encoder origins are saved as `int32_t` under `AXIS1_ENCODER_ORIGIN_V2` and
`AXIS2_ENCODER_ORIGIN_V2`, with `INT32_MAX` meaning unset. Older origin records
are ignored; use Set Origin to establish the V2 references. SerialBridge manages
its own origins and does not use these local records.

## Motion safety whenever soft limits are disabled

During initial setup, direction buttons may be available before a position
reference is established. Movement normally times out after five seconds per
command in this state. Release and press again if further movement is needed,
watching the mount throughout.

Software travel limits need a valid position reference and time. Keep physical
clearance and Stop under direct observation while establishing them.
After some position faults, manual movement is also blocked; follow recovery
rather than changing startup settings to bypass it.

## Tracking only

The normal configuration stops tracking when software limits are unavailable.
Some dedicated installations intentionally allow tracking before full startup
readiness. These are builder settings; they do not establish a position
reference or make goto/unpark ready. See the
[startup policy reference](../reference/mount-control.md#startup-policy-and-motion-before-readiness).

Once time, site, position, and motor status are correct,
[try a nearby goto](goto.md).

[Documentation home](../README.md)
