# Find, return to, or reset home

Home can mean returning to known home coordinates, finding a physical sensor
transition, or declaring that the mount is physically at home. Choose the
operation matching your installation and current position reference.

## Choose the workflow

| Installation / action | What to do |
| --- | --- |
| No home switches, position reference is valid | Return to Home moves to the computed home coordinates. |
| Fitted home sensors | Find Home searches the sensors and establishes home on success. |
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

1. Check date/time and the [startup policy](startup.md).
2. Start with room to move and stop. Request sensed home and watch the initial
   direction before allowing a full search.
3. Check the approach, backoff/refinement, final orientation, and Stop.
4. Repeat from both sides of the transition to check repeatability.
5. Only enable automatic home at boot after manual tests work reliably.

Successful sensed homing can establish coordinate trust when initially missing.
A failed search does not establish a valid home. After a power loss during
homing, complete the appropriate reference-recovery workflow before goto.

## Offsets and reversal

Use home offsets when a repeatable sensor transition is displaced from the
wanted logical home. Axis offsets are in arcseconds, not motor steps.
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
