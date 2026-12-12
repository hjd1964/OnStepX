# Configure an equatorial tracker

Tracker mode provides fork-style equatorial operation with an RA motor and no
connected Dec motor. Dec still has a configured step/dir driver and software
position accounting; its dedicated hardware enable remains inactive.

## Check the required configuration

Enable support with `MOUNT_TRACKER ON`. Dec must use a step/dir driver and a
native MCU enable pin that is not shared with another axis or enable group.
Azimuth wrap, tangent arms, sector gears, alternate orientation, and ALTALT
builds cannot enable this support; configuration validation checks the constraints.

RA direction, scale, tracking, and motor protection still need normal
[mount setup](mount.md). Do not use Tracker to bypass a failing Dec
motor in an installation that expects normal two-axis movement.

## Select and check the mode

1. Build and upload with Tracker support enabled.
2. Select Tracker in a supporting SWS control, or send `:SXEM,5#`, then restart.
3. Confirm the saved selection with `:GXEM#`.
4. Check RA movement, tracking, Stop, and physical limit indications.
5. Confirm Dec hardware enable remains inactive and no Dec motor is connected.

Tracker has no software position/sync limits. Physical switches and reported
motor faults retain their normal protection. Check mechanical travel and cable
clearance before normal use; session coordinate trust does not enable those
software limits in Tracker.

## Return to a normal mount

Select a normal mount type, or `0` for the configured default, and restart.
With coordinate memory enabled, establish physical home/origin and use Set
Origin (`:SEO#`) again. Tracker marks persistent coordinate-memory records
untrusted; it does not preserve a position reference for normal mode.

If a saved Tracker selection prevents startup, restore support or select a
normal type and restart. Runtime motor/NV faults still require normal recovery.
For persistence, Dec inhibition, and startup details, see the
[Tracker reference](../reference/mount-control.md#tracker-persistence-and-dec-inhibition).

## Continue

Verify the tracking-only startup behavior under the selected
[startup policy](../operate/startup.md#tracking-only) and [check retained settings](../maintain/settings.md).

[Documentation home](../README.md)
