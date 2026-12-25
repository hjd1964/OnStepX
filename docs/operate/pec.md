# Record, verify, and save PEC

PEC learns and plays a repeating axis-1 tracking correction. Establish stable
tracking, correct axis scale, and usable guiding before recording it. PEC does
not correct an incorrect scale, loose drive, or unrelated pointing error.

## Configure the cycle

Set `PEC_STEPS_PER_WORM_ROTATION` to the axis-1 tracking microsteps per worm
revolution. For a conventional final worm reduction:

```text
steps per worm revolution = AXIS1_STEPS_PER_DEGREE x 360
                          / final-stage reduction
```

Check the actual gearing and cycle duration. `PEC_BUFFER_SIZE_LIMIT` must fit
that cycle; the table uses approximately one entry per sidereal second.
Zero cycle steps or zero buffer limit disables PEC. Alt/Azm does not use the
normal equatorial worm-index arrangement.

If a worm-index detector is fitted, configure `PEC_SENSE` and its actual pin.
Check its electrical state using [Sense setup](../setup/inputs.md). Without a
physical index, correction phase depends on the maintained motor reference.

## Record and save

1. Start normal eligible tracking and confirm guiding works.
2. Arm recording using the client PEC control. Ready-to-record means it is
   waiting for the appropriate timing boundary; it is not yet recording.
3. Guide through the full cycle. Wait for recording to finish and playback to
   become active. Later recordings can average with existing data.
4. Check the resulting tracking. Keep a known good table rather than saving
   an unsuccessful recording over it.
5. Explicitly Save PEC before power-off if you want the new table retained.
   Recording or enabling playback does not itself save the correction table.
   If `PARK_PEC_DATA_SAVE` is `ON`, setting park or completing a successful park
   also saves a table marked recorded; this option defaults to `OFF`.

| Protocol command | Purpose |
| --- | --- |
| `:$QZ+#` | Arm/enable playback. |
| `:$QZ-#` | Disable PEC. |
| `:$QZ/#` | Arm recording. |
| `:$QZ?#` | Read status. |
| `:$QZ!#` | Save the current table to nonvolatile storage. |
| `:$QZZ#` | Clear the current buffer. |

## Check restart and playback

Repeat the intended [park/unpark workflow](park.md), then check PEC
phase and playback after restart. Independent axis movement or an invalid
reference needs recovery; do not assume the old correction phase is still valid.
A real index can re-anchor phase when the next valid index event is detected.

If playback remains Ready, check tracking eligibility and reference/timing.
If correction makes tracking worse, disable it and check cycle length, phase,
guiding quality, and the recording before making another saved table.

State transitions, averaging, smoothing, saved control state, and table commands
are in the [PEC reference](../reference/pec-processing.md).

## Continue

Keep the correction disabled if it worsens tracking. After a good recording,
explicitly save it and repeat the restart/playback checks above.

[Documentation home](../README.md)
