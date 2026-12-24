# Find, return to, or reset home

Home can mean returning to known home coordinates, finding a physical sensor
transition, or declaring that the mount is physically at home. Choose the
operation matching your installation and current position reference.

## How home works

Home is a known orientation of the mount, used as a starting point for its
position reference and alignment. It is not necessarily the same place as the
saved park position. The home orientation depends on the mount type and site;
for example, an equatorial mount normally starts pointed toward the celestial
pole.

On an ordinary mount with home switches on both axes, Find Home searches for the physical switch
positions and uses them to establish a position reference. The mount may make
several passes to locate the switches accurately, then move to the configured
home position if offsets are in use. Wait until the operation finishes before
starting another move or alignment.

Without home switches, Return to Home moves to home using the position the
controller already knows. It retains that reference, but cannot check it
against the physical mount. If the mount has moved without the controller
knowing, returning to home will not correct the reference.

Reset at Home is different from both operations: it does not search or move.
Use it only when the mount is physically at its home orientation. Depending on
the startup configuration, a reset alone may not restore a reference that has
been lost; see [Startup](startup.md).

### Position trust and home status

During an ordinary two-axis home switch search, OnStepX treats the position
reference as untrusted until the switches establish a new reference. If the
search is stopped or fails, the reference remains untrusted.
Motor or encoder faults, or an incomplete coordinate reset, can revoke trust.
During the switch search and its abort, position queries report the home
coordinates as a placeholder; they do not describe the mount's actual location.
The at-home indication is suppressed while the search is in progress.

Sector-gear and tangent-arm centering retains the existing position reference,
including if it is stopped or fails to find a switch. It cannot establish an
unknown position reference. A motor or encoder fault can still revoke trust.
On a mount with a Dec tangent arm and no RA sector gear, RA continues tracking
during centering if it was already tracking and the existing limits permit it.
For a sector gear, tracking stops while centering and resumes its prior state
afterward unless a motor, encoder, or storage fault prevents it.
Tangent-arm mounts support single-axis tracking compensation; dual-axis
compensation and a continuous Dec tracking-rate offset are unavailable.
Software position limits are not enforced while the reference is untrusted;
physical limit inputs remain active.
Sector-gear and tangent-arm centering is reported as a home operation in
progress, with or without switches.

The at-home indication means the mount has a trusted position within the
configured home tolerance. It is not shown while a home operation is in
progress. Without switches, this indication is only as reliable as the existing
position reference.

### Alignment and parking

An accepted ordinary home cancels an alignment in progress but retains the
completed pointing model. An unsensed return uses the mount's home coordinates
without applying the pointing model and retains its existing coordinate reference.
Sector-gear and tangent-arm centering retains both the pointing model and any alignment in progress. When
`ALIGN_AUTO_HOME` is enabled and home switches are
fitted, starting an alignment first finds home; tracking and the new alignment
start with a fresh model after homing completes. If homing fails, the alignment
does not start.
After the last alignment star, wait for the pointing model calculation to
finish before requesting a home, goto, park, or sync. Requests made while the
calculation is running are rejected and can be retried once it finishes.

Parking is a separate operation that moves to a saved destination. An accepted
park request cancels an alignment in progress. To start an alignment or home a
parked mount, unpark it first. See [Park and resume](park.md).

## Choose the workflow

| Installation / action | What to do |
| --- | --- |
| No home switches, position reference is valid | Return to Home moves to the computed home coordinates. |
| Ordinary mount with home sensors on both axes | Find Home searches the sensors and establishes home on success. |
| Sector gear or tangent arm | Center the mechanism; the existing sky position reference is retained. |
| Mount has been physically placed at its known home | Reset at Home declares that position; it does not move the axes. |
| Valid saved parked position | Follow [Unpark](park.md), rather than resetting home. |

Return-to-home depends on the existing coordinate reference. Without sensors,
the controller cannot independently verify that the mount arrived at the
physical home orientation. A plain home reset does not establish missing or
revoked coordinate trust under a strict startup policy.

## Configure and check home inputs

Set `AXIS1_SENSE_HOME` and `AXIS2_SENSE_HOME` for the fitted input levels and
assign the corresponding pins. Use [Sense setup](../setup/inputs.md) to verify
state and filtering on each side of the sensor transition before motion.
Home sensing influences the search direction as well as the detected position.
For a mount with both a sector gear and a tangent arm, fit and configure home
switches on both axes, or use neither switch for unsensed centering.

1. Check date/time and the [startup policy](startup.md).
2. Start with room to move and stop. Request sensed home and watch the initial
   direction before allowing a full search.
3. Check the approach, backoff/refinement, final orientation, and Stop.
4. Repeat from both sides of the transition to check repeatability.
5. Only enable automatic home at boot after manual tests work reliably.

Successful ordinary two-axis sensed homing can establish coordinate trust when initially missing.
A failed search does not establish a valid home. After a power loss during
homing, complete the appropriate reference-recovery workflow before goto.

## Offsets and reversal

Use home offsets when a repeatable sensor transition is displaced from the
wanted logical home. Axis offsets are in arcseconds, not motor steps.
Set offsets and switch reversal before starting a home operation; changes are
rejected while it is in progress.
`MOUNT_HOME_AT_OFFSETS` changes whether offsets are incorporated into home
coordinates or used with a finishing move; check the
[offset reference](../reference/mount-control.md#home-offsets-and-reversal) before changing it.

| Protocol command | Purpose |
| --- | --- |
| `:hC#` | Request Home. |
| `:hF#` | Reset at physical home. |
| `:h?#` | Query sensing availability and offsets. |
| `:hC1,120#` | Example: axis 1 offset of +120 arcsec. |
| `:hC2,-300#` | Example: axis 2 offset of -300 arcsec. |
| `:hC1,R#` / `:hC2,R#` | Toggle the respective stored home-sense reversal. |
| `:hA1#` / `:hA0#` | Enable/disable automatic home at startup. |

Axis 1 also has hemisphere-dependent home interpretation on equatorial mounts.
Confirm the site and sensor state before changing reversal merely to reverse a search.

## If home fails

Stop and check the input indication, actual pins, search direction, allowed
travel, timeout, and motor/encoder faults. Check that the sensor transition can
be reached without contact or cable damage. Do not repeatedly reset home to
suppress an unexplained failure.

Home motion requires goto support. For full authority rules, refinement stages,
and special geometries, see the [homing reference](../reference/mount-control.md#sensed-homing-and-coordinate-resets).
For known-origin setup with absolute encoders or coordinate memory, use
[Startup setup](startup.md#first-time-origin-setup).

## Continue

After a repeatable successful home, [test a goto](goto.md).
If the search fails, use [fault diagnosis](../maintain/troubleshoot.md) before another attempt.

[Documentation home](../README.md)
