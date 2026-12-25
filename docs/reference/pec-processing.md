# PEC Buffer, Timing, and Playback Processing

Use [PEC setup](../operate/pec.md) for cycle configuration, recording, saving,
and restart checks. Command formats are in the [protocol reference](commands.md#pec).

## Buffer and persistence

The table contains signed `int8_t` corrections at one entry per sidereal
second of worm rotation, rather than one entry per motor step. A 720-second
cycle therefore uses about 720 bytes. Worm steps and the axis tracking scale
determine cycle time, table length, and the current slot.

Small control settings and the table have separate persistence. Playback/record
arming and disable update normal settings; table data live in the dedicated
`PEC` partition and normally require an explicit save. With `PARK_PEC_DATA_SAVE`
`ON`, setting the park position and completing a successful park also save the
table if it is marked recorded. The default is `OFF`. Recording, command
reads/writes, and NV saves all use the raw, unsmoothed table.
If a repeat recording is interrupted, the recorded flag can still be set and
the current table can contain a partially updated average; automatic park
saves will save that table as it stands.

## Index and state transitions

Without a physical sense input, worm wraparound supplies a virtual index.
With one, Sense filtering produces the input state, then PEC accepts an ON
transition only after sufficient worm travel. An accepted event captures
`wormSenseSteps`, establishes a valid reference, and can realign table phase.

| State | Meaning |
| --- | --- |
| `PEC_NONE` | Inactive. |
| `PEC_READY_PLAY` | Playback requested; waiting for eligible phase/timing. |
| `PEC_PLAY` | Applying corrections. |
| `PEC_READY_RECORD` | Recording requested; waiting for eligible phase/timing. |
| `PEC_RECORD` | Accumulating guide-derived corrections. |

Ready states align their start to a one-second worm-position slot boundary.
Work requires tracking, no guide state beyond pulse-guide-style use, and no
parking/parked state. Ineligibility stops recording and returns active playback
to Ready; it does not erase the correction table.

Playback advances once per sidereal second and uses the correction one slot
ahead, a rough allowance for acquisition/response latency. Parking turns PEC
off and stores its worm reference; unpark restores that reference. A later
valid physical index can re-anchor it independently of saved phase.

## Guide integration and repeat recording

Axis-1 guide contribution is integrated at the old requested rate before
every guide-rate change, including continuous guides, timed pulses, and
reversals. PEC polling flushes elapsed time before storing an ended slot.
The guide clock starts fresh on recording and is invalidated on interruption
or disable. Zero/wrapped `micros()` timestamps remain valid; fractional guide
steps carry between slots.

This measures requested guide motion, not physical response or Axis application
delay. Each ended slot quantizes accumulated correction into its signed entry.
The first recording takes new data directly. Later recordings blend one-third
new with two-thirds existing data, carrying rounding between slots. Completion
switches to playback without smoothing the stored table.

## Circular playback filter

`PEC_FILTER` selects a symmetric circular binomial low-pass radius 0-5 seconds,
default 4. Zero bypasses smoothing. A radius includes that many neighbors on
each side of the current slot:

| Radius | Weights |
| --- | --- |
| 1 | `[1, 2, 1] / 4` |
| 2 | `[1, 4, 6, 4, 1] / 16` |
| 4 | `[1, 8, 28, 56, 70, 56, 28, 8, 1] / 256` |
| 5 | Eleven slots. |

Each output reads neighbors directly from the complete raw cycle. It needs no
second buffer or additional playback delay. Fractional corrections remain
until rate conversion. The raw table's mean is subtracted before rate limiting
to remove net cycle drift; clipping can still affect the final cycle sum.
Mean removal and rate limiting remain enabled when smoothing is bypassed.

Changing the radius neither rewrites the table nor requires another recording.
Uploaded tables also pass through the playback filter. Older saved tables,
including curves previously smoothed in place, remain usable; new recordings
progressively replace their contribution. Filtering never feeds back into
repeat-recording averages.

Source: [PEC implementation](../../src/telescope/mount/pec/Pec.cpp).

[Advanced topics](README.md)
