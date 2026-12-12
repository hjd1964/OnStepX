# Native MCP23008 and MCP23017 GPIO

The built-in driver implements Microchip's register interfaces directly:

- [MCP23008/MCP23S08, DS20001919I](https://ww1.microchip.com/downloads/aemDocuments/documents/APID/ProductDocuments/DataSheets/MCP23008-and-MCP23008-Data-Sheet-DS20001919.pdf)
- [MCP23017/MCP23S17, DS20001952D](https://ww1.microchip.com/downloads/aemDocuments/documents/APID/ProductDocuments/DataSheets/MCP23017-Data-Sheet-DS20001952.pdf)

MCP23008 and MCP23017 support no longer requires Adafruit MCP23X08/MCP23X17
or Adafruit BusIO. The shared implementation uses `HAL_WIRE` and
`HAL_WIRE_SET_CLOCK()`. The existing `GpioMcp23008`, `GpioMcp23017`, `gpio`
and Ex APIs remain available. SPI MCP23S08/MCP23S17 devices are not selected
by these I2C options.

## Configuration and pins

Select `GPIO_DEVICE MCP23008` or `GPIO_DEVICE MCP23017` in
`Extended.config.h`. Both default to I2C address `0x20`. Optional
`GPIO_MCP23008_I2C_ADDRESS` or `GPIO_MCP23017_I2C_ADDRESS` selects `0x20..0x27`
to match the hardware address pins. One device is supported at a time.
Out-of-range addresses fail initialization before bus access.

| Device | `gpio` pin numbers | Ex pin numbers |
| --- | --- | --- |
| MCP23008 | 0..7 = GP0..GP7 | 512..519 (`0x200..0x207`) |
| MCP23017 | 0..7 = GPA0..GPA7; 8..15 = GPB0..GPB7 | 512..527 (`0x200..0x20F`) |

Microchip's current I2C-device datasheets qualify **GP7 on MCP23008 and
GPA7/GPB7 on MCP23017 as output-only**. Use GP0..GP6 or GPA0..GPA6/GPB0..GPB6
for inputs. The API retains its existing mode/register operations on all
pins for compatibility; that does not remove the manufacturer's restriction.
Unassigned pins start in input mode. Configure the qualified pins as outputs
before using them.

## Behavior

Initialization releases the ports before clearing output latches, disables
pullups, input inversion and interrupt-on-change, and verifies configuration
by readback. MCP23017 is placed in BANK=0 using a byte write that also works
when the expander retained BANK=1 across an MCU-only restart. A successful
repeated `init()` leaves the existing pin configuration and outputs intact.
A failed initialization can be retried; the public GPIO operations remain
inactive until initialization succeeds.

- `pinMode()` supports `INPUT`, `INPUT_PULLUP` and `OUTPUT`.
  `INPUT_PULLDOWN`, where defined by the core, selects plain input as before.
  Invalid pin numbers and unsupported modes are ignored.
- Writing an input selects its pullup and remembers the requested level for
  a future output, including when the pullup transfer fails. Every nonzero
  value means HIGH.
- Selecting OUTPUT preloads OLAT before changing IODIR. Use
  `pinModeEx2(pin, OUTPUT, level)` for an initial output level.
- Output updates modify cached OLAT bytes, preserving adjacent outputs and
  keeping external input levels out of the output latches. Each A/B port is
  handled separately with byte transactions.
- Output reads return the last acknowledged latch value. Input reads read
  GPIO; invalid pins, missing devices and input transfer failures return LOW,
  retaining the existing integer GPIO interface.
- Transfer queueing, acknowledgments, read lengths and missing bytes are
  checked. Each cached register advances only after its write is acknowledged,
  including intermediate steps of a mode change. There are no conversion
  waits, added delays, scheduler yields or extra polling tasks.

The driver owns the selected expander's configuration and caches. Use the GPIO
API consistently rather than writing the device registers independently.
Expanded GPIO uses I2C and should be called from normal task context.

Host checks exercise both chips, port boundaries, old latches, preload order,
pullups, repeated initialization, BANK recovery, rejected configuration,
invalid addresses and failure at every initialization transaction. Core checks
compile both OCS and a temporary OnStepX copy with the native files, excluding
Adafruit MCP/BusIO include paths. Hardware verification remains necessary.
