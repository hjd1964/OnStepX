# Native TCA9555 GPIO

This driver implements the register protocol in the
[TI TCA9555 datasheet, SCPS200E](https://www.ti.com/lit/ds/symlink/tca9555.pdf),
sections 9.5 and 9.6. It uses `HAL_WIRE` directly and does not require the
external TCA9555 Arduino library.

Select `GPIO_DEVICE X9555`. The default I2C address remains `0x27`;
`GPIO_TCA9555_I2C_ADDRESS` may select `0x20..0x27` to match A2/A1/A0.
Other addresses fail initialization before bus access. One device is supported.
The existing `GpioTca9555`, global `gpio`, and Ex APIs are unchanged.

| Pins | `gpio` index | Ex pin number |
| --- | --- | --- |
| P00..P07 | 0..7 | 512..519 (`0x200..0x207`) |
| P10..P17 | 8..15 | 520..527 (`0x208..0x20F`) |

## Initialization and pin behavior

Initialization releases both ports to inputs before clearing output latches,
and clears input polarity inversion. Register readback verifies each setting.
This also handles retained expander state after an MCU-only restart. Failed
initialization may be retried; public operations stay inactive until it succeeds.
Repeated successful `init()` leaves existing outputs and modes intact.

- `INPUT` and `OUTPUT` are supported. `INPUT_PULLUP` and, where defined,
  `INPUT_PULLDOWN` select input mode for compatibility. TI's TCA9555 has fixed
  weak input pull-ups; neither selection can enable, disable, or reverse them.
  Other register-compatible parts can differ in their input biasing.
- Writing an input remembers the initial level for a future output, with no
  bus transaction. Every nonzero value means HIGH.
- Selecting OUTPUT writes its requested level before changing direction.
  Use `pinModeEx2(pin, OUTPUT, level)` to provide the initial level explicitly.
- Output updates preserve neighboring latch bits using acknowledged cached
  output registers, independently for each port. Input levels never enter an
  output latch. Output reads return the last acknowledged latch value.
- Input reads use the actual input register. Invalid pins, uninitialized
  devices, and input-transfer failures return LOW through the existing API.
- Transfer queueing, acknowledgments, read lengths, and missing data are checked.
  Each cached register advances only after its write is acknowledged, including
  partial mode changes. Failed writes can be retried through the same API.

The driver owns the device registers and caches. Do not change them independently.
Calls belong in normal task context; there is no added delay, polling task, or
interrupt handler. The chip's INT output is not used by this API. A power loss
to the expander requires reinitializing the controller/device state.

Host regressions cover port mapping, output preloading, adjacent-bit preservation,
retained register state, initialization readback, invalid addressing, and failed
I2C transfers. Core-header checks verify the native driver and Ex API without
the external TCA9555 library. Actual hardware and bus timing still need testing.
