# Checked string conversions

[Convert.h](Convert.h) exposes the global `convert` helper and `sprintF()`.
The implementation depends on [calendar types](../calendars/README.md), uses
caller-owned buffers, and needs no initialization or scheduled task.

Time conversions use decimal hours; angle conversions use decimal degrees.
`PrecisionMode` selects minute/second/fraction formatting. Parsing overloads
can accept an explicit mode or detect it. Checked parsers return false without
changing the result on malformed input; the time/angle parsers retain input
strings. `dateToGregorian()` validates month lengths/leap years for years
1-9999 and sets hour to zero. `tzToDouble()` parses a signed hour offset.

`atoi2()` checks byte/int16 values; `atof2()` accepts finite decimal doubles.
Formatting rounds to the requested precision and returns an empty string for
unsupported modes, nonfinite input, or integer-field overflow. The caller must
provide enough output space: these interfaces have no destination-length
argument. The `sprintF()` fallback supports one `%f`, width 0-99, precision 0-9,
and `%%`; invalid formats return an empty string.

`packSeconds()` compresses 1/64 second through one hour into a byte, clamps
endpoints, and maps NaN to the one-second default. `unpackSeconds()` reverses
that representation with its inherent quantization. `stripNumericStr()` removes
redundant fixed-decimal zeros, leaving other number formats unchanged.

Implementation: [Convert.cpp](Convert.cpp). Coordinate conventions and timezone
sign choices in an application protocol still belong to that protocol's handler.
