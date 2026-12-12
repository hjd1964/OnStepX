# Extended GPIO routing

[GpioBase.h](GpioBase.h) defines `pinModeEx`, `digitalReadEx`, `digitalWriteEx`,
and associated routing. Native pins occupy 0x00-0xFF; DAC-as-digital aliases
use 0x100-0x1FF where supported; external GPIO uses 0x200-0x2FF. Negative
sentinels suppress supported digital operations. Use the public pin macros and
pinmap conventions rather than passing encoded values to native Arduino APIs.

[GpioEx.h](GpioEx.h) selects the configured `GPIO_DEVICE` implementation:
DS2413, MCP23008/17, PCF8574/75, TCA9555, 74HC595 shift register, or SWS.
Call the selected global `gpio.init()` and check failure/`lateInitError` where
used by the application. Device headers identify bus/library dependencies.
[PinModeEx2.h](PinModeEx2.h) combines initial mode and output-state setup.

The [native MCP23008/17 driver](mcp23x/README.md) uses `HAL_WIRE` directly;
Adafruit MCP and BusIO libraries are not required. Its device notes describe
pin restrictions, output preload behavior, and handling of bus failures.
The [native TCA9555 driver](tca9555/README.md) also uses `HAL_WIRE` directly,
retaining `GPIO_DEVICE X9555` without the external TCA9555 library.

Capabilities and latency depend on the device: an output shift register is
not an input expander, remote reads can be cached, and bus operations are not
single-cycle MCU GPIO. Do not route STEP, encoder edges, or PPS to an expander
unless its consumer explicitly supports that path. Native ESP32 input-only pins
still need external pulls where the chip has no internal pull resistors.

The [SWS backend](sws/Sws.h) maintains eight digital/PWM channels through the
application command link. `analogWriteEx()` supports its PWM output; this does
not implement remote ADC reads. Normal [Analog](../analog/README.md) reads use
native ADC pins. Polling and link presence bound remote-input freshness.

For OnStepX channel assignments and board wiring see
[Auxiliary setup](../../../docs/setup/accessories.md) and
[Board wiring notes](../../../docs/hardware/README.md). Verify expander startup, input/output
levels, and disconnected-device behavior on the actual bus.
