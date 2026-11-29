# Parking Notes

Parking saves a destination and records whether the mount successfully reached
it. Coordinate trust is separate: set-park, park, and unpark require a trusted
coordinate basis.

## Commands

| Command | Purpose |
| --- | --- |
| `:hQ#` | Save the current position as the park destination. This does not park the mount. |
| `:hP#` | Request a slew to the saved park position. Wait for parking to finish successfully before powering down. |
| `:hR#` | Restore the parked mount to operation and start tracking. It does not slew the mount back to park. |

An accepted park command means the operation started, not that parking finished.

Step/dir parking rounds the pulse position to a four-full-step electrical cycle,
using the tracking microstep resolution. Residual backlash is included in that
pulse position without changing the pointing coordinates. Use zero axis target
tolerance when exact arrival on this grid is required; nonzero goto tolerances
can stop the slew short of the rounded target.

When relying on this step/dir parking scheme, do not use reset/home to re-zero
the motor counters at an arbitrary position after driver initialization. A
software counter reset, such as `:hF#` or a counter reset after a home-sensor
search, does not reset the driver's internal sequencer. Disabling and enabling
the driver also does not establish a new sequencer zero. Preserving PEC's worm
index across a reset does not preserve this electrical-phase reference.

Physically returning to the original home is fine when resetting the counters
then leaves the original zero unchanged. More generally, a counter adjustment
by a whole number of four-full-step electrical cycles preserves the reference.
Home operations that retain the motor counters do not break this relationship.

Backlash remains disabled throughout the parking move, including when
`GUIDE_DISABLE_BACKLASH` is ON. Backlash setting changes made during parking are
saved immediately and applied when parking finishes or is aborted.

After a successful park, the actual landed axis coordinates are saved separately
as `PARK_AXES`; the configured destination remains unchanged. Unpark restores
those coordinates directly instead of rounding them onto a new grid. Parks saved
by older firmware use the previous restoration behavior until the next successful
park records the landed position. The existing `PARK_SETTINGS` format is unchanged.

While parking, goto requests return `4` (mount parked or parking) and leave
parking running. Use `:Q#` to explicitly abort parking; once the axes stop, the
mount is marked unparked.

## Normal parked startup

1. Establish normal operation and save the desired park position.
2. Request park and wait for a successful parked state.
3. Power down. When relying on saved park coordinates, leave the axes at that
   physical position, including while power is off.
4. Restore microcontroller and motor/driver power in the intended sequence.
   Supply valid date/time and site settings, then restore/unpark before goto.

Do not use a home reset when resuming from a valid parked position. If the mount
was moved independently of its saved coordinates, do not assign the old park
coordinates to its new position. Reestablish its actual coordinate basis using
the workflow appropriate to the configured position source.

Once date/time is ready, OnStepX attempts parked-position restoration:

- With `TRACK_AUTOSTART OFF`, it restores the position while leaving the mount
  parked and tracking off; use unpark to resume operation.
- With `TRACK_AUTOSTART ON`, successful restoration also unparks and starts
  tracking.

Both paths require coordinate trust and healthy motors. A saved parked state
does not itself establish startup authority.

When coordinate memory is enabled, parking does not override its authority or
bypass its trust requirements. A saved park position cannot replace a missing
or untrusted coordinate basis.

## Faults and recovery

Motor/encoder faults revoke trust even when the mount is parked or disabled.
After motor/driver power loss, restore power and restart OnStepX to repeat
motor/encoder initialization and any required motor calibration. Unpark is not
an authority-recovery operation. Resolve NV faults before restoring trust.

See [Startup authority notes](STARTUP_AUTHORITY_NOTES.md) for the applicable
home, encoder-origin, and coordinate-memory recovery workflows.

## Compatibility behavior

The legacy unpark-from-home path is available only when the controller reports
home, coordinate memory is OFF, `SA_STRICT` is not selected, and external
absolute encoders are not active. It restores saved park coordinates without
slewing; it is not an instruction to physically move the mount home first.

Parking is unavailable in TRACKER mode.
