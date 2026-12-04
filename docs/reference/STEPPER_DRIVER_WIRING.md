# Stepper Driver Wiring

This reference covers local STEP/DIR drivers for mount, rotator, and focuser
axes. Use [Mount setup](../MOUNT_SETUP.md) or
[Rotator/focuser setup](../ROTATOR_FOCUSER_SETUP.md) for scale, current, speed,
and motion checks. Encoder-feedback stepper drives also need
[Servo setup](../SERVO_SETUP.md).

## Legacy or TMCStepper implementation

For configurable TMC step/dir drivers, `DRIVER_TMC_STEPPER` selects the
register/communication implementation globally. It is separate from the
per-axis `AXISn_DRIVER_MODEL` and from timer versus PIO pulse generation.

| Choice | Legacy implementation | TMCStepper implementation |
| --- | --- | --- |
| Selection | Leave `DRIVER_TMC_STEPPER` undefined. | Add `#define DRIVER_TMC_STEPPER` before library headers, for example in `Config.h`. |
| Configurable driver families | TMC2130, TMC2209/TMC2226, TMC5160. | Those families plus TMC2160, TMC2208, TMC2660, and TMC5161. |
| Library dependency | SPI support is built in; legacy TMC2209 UART uses the `TMC2209.h` library linked in its source header. | Requires the external `TMCStepper.h` library. |
| SPI transport | Shared software-SPI implementation. | Software SPI by default; `DRIVER_TMC_STEPPER_HW_SPI` selects hardware SPI for the applicable drivers. |
| UART return path | Some legacy configurations can operate write-only, with reduced diagnostics. | Check the selected driver's RX/readback requirements; do not assume the legacy write-only arrangement is sufficient. |
| StallGuard load measurement | Not provided by these legacy driver classes. | Load telemetry and stall detection on supported models when `DRIVER_TMC_STEPPER_STALLGUARD` is also defined; see [StallGuard setup](../SG_NOTES.md). |

Selection tests whether the macro is **defined**. Setting
`#define DRIVER_TMC_STEPPER OFF` still selects TMCStepper; remove/comment out
the definition for legacy. Defining `DRIVER_TMC_STEPPER_HW_SPI` also enables
the TMCStepper selection, so remove it too when returning to legacy.

Standalone drivers such as A4988/DRV8825 and the TMC `S` models keep the
generic mode-pin implementation under either selection. TMC2240 likewise
keeps its dedicated software-SPI implementation and does not require
TMCStepper, despite its source being located under `legacy/`.

Both configurable TMC paths accept OnStepX current settings in **peak mA**;
the TMCStepper adapter performs its library's RMS conversion internally.
Changing libraries does not call for changing the axis scale or reinterpreting
those values as RMS. It can change register initialization, communication,
and available runtime parameters: check active current, microsteps, decay,
and status after rebuilding. Discover runtime parameter names/ranges again
if adding StallGuard rather than assuming the old indices remain valid.

The SPI/UART pin assignments below still apply. Hardware SPI uses peripheral
bus pins, and readback requirements depend on the selected implementation.

## Common control signals

Replace `n` with the axis number. The controller pinmap supplies connector
assignments; module labels and header positions must be checked separately.
A module fitting a socket does not establish electrical or mode compatibility.

| OnStepX assignment | Driver connection / interpretation |
| --- | --- |
| `AXISn_STEP_PIN` | STEP input; `AXISn_STEP_STATE` selects the active step level. |
| `AXISn_DIR_PIN` | Direction input; check physical direction with `AXISn_REVERSE`. |
| `AXISn_ENABLE_PIN` | Enable input; match `AXISn_ENABLE_STATE` to the module. Some pinmaps share enable lines. |
| `AXISn_FAULT_PIN` | Optional fault output from the driver, with compatible controller input levels. |
| Signal ground | Common reference between controller and driver logic. |

Use the module's specified motor supply and logic supply connections. GPIO
provides control signals, not motor power. Check logic levels, input bias,
enable behavior, motor-coil pairing, and connector orientation before applying
power; disconnect power before changing motor wiring.

STEP/DIR timing must satisfy the selected driver. Check
[timer waveform limits](PLATFORM_NOTES.md#timer-driven-stepdir-performance)
or [PIO timing](PLATFORM_NOTES.md#capacity-and-timing). PIO additionally
requires a valid native STEP GPIO below 32. Use native MCU pins for fast
signals rather than assuming an expander can carry them.

## Mode-pin assignments

M0-M3 are firmware pin names, not fixed functions on every driver. The
selected driver implementation uses them as follows:

| Assignment | Standalone step/dir | TMC UART, per-axis software serial | TMC software SPI |
| --- | --- | --- | --- |
| `AXISn_M0_PIN` | First mode input, where used. | MS1/address selection. | SDI / MOSI. |
| `AXISn_M1_PIN` | Second mode input, where used. | MS2/address selection. | SCK. |
| `AXISn_M2_PIN` | Third mode input or driver-specific decay control. | Controller TX. | CSN / chip select. |
| `AXISn_M3_PIN` | Usually unused. | Controller RX. | SDO / MISO. |

These UART TX/RX assignments describe the per-axis software-serial path.
A shared hardware UART uses `SERIAL_TMC` and its actual port pins instead.
Hardware SPI, where supported and selected by `DRIVER_TMC_STEPPER_HW_SPI`,
uses the SPI peripheral's bus pins with a separate chip select per driver.
The TMC2240 implementation always uses the software-SPI mapping above.

## Standalone drivers

Models such as A4988, DRV8825, and standalone TMC choices use mode pins or
fixed module straps instead of register communication. Select the model that
matches that interface: for example, `TMC2209S` is the standalone choice,
while `TMC2209` selects UART configuration.

Match physical straps and any controller-driven mode inputs to the configured
microsteps. A hard-wired mode pin cannot also be driven to an incompatible
level by the controller. TMC2209S/TMC2225S/TMC2226S use M2 for decay selection
in the generic driver; do not assume all three M pins select microsteps.
`AXISn_DECAY_PIN` is a separate decay output where the driver uses it.

## UART drivers

Connect the module's UART interface using its documented single-wire TX/RX
coupling circuit; it is not ordinary independent module TX and RX. Keep
STEP, DIR, and enable wired as well: UART configures the driver, while pulses
command motion.

For a shared TMC2209 bus, each module needs a distinct address matching
`SERIAL_TMC_ADDRESS_MAP(axisNumber - 1)`. Its two address bits allow four
addresses. With `DEDICATED_MODE_PINS`, firmware sets M0/M1 from that map;
otherwise it drives those pins HIGH and the hardware straps/isolation must
establish the actual addresses. Per-axis software links normally drive them
LOW for address zero. Inspect the selected pinmap before changing straps.

A write-only connection can configure some legacy paths but supplies no
readback. The legacy software-UART path can disable RX with
`SERIAL_TMC_RX_DISABLE`; other library paths can require a working return
connection. Status and StallGuard need continuing usable communication.
See [Serial setup](../SERIAL_NOTES.md#connect-uart-drivers-or-an-encoder-bridge)
and [transport ownership](CONNECTIONS.md#serial-transport-and-library-ownership).

## SPI drivers

For the software-SPI mapping above, connect controller MOSI to module SDI,
SCK to SCK, and MISO to SDO. Each module needs its own CS; compatible modules
can share the other three bus signals. Select SPI mode on the actual module.
Its CLK input, if present, is different from SPI SCK.

MISO provides register/status readback. Legacy TMC2130/TMC5160 can configure
without it, but cannot monitor SPI status then. Their all-zero response leaves
previous status unchanged, so an old healthy indication is not proof of a
working return connection. TMC servo implementations require readback too.

### TMC2240 exceptions

TMC2240 requires all four SPI signals even with status reporting disabled:
initialization reads chip identity before allowing operation. It uses the
shared software-SPI implementation with either global TMC library selection.
This implementation does not provide StallGuard functionality.

`TMC2240_RREF` describes the module's IREF resistor, not an external sense
resistor. Its default is 12000 ohms, with a supported software range of
12000-60000 ohms; match the fitted resistor. `AXISn_DRIVER_RSENSE` does not
set TMC2240 current. For other applicable TMC drivers, RSENSE must match their
current-sense hardware. Current settings use peak mA, as described in the
setup guides; internal interpolation does not change the external step scale.

## Fault and diagnostic connections

For a physical fault input, select the appropriate HIGH/LOW active level in
`AXISn_DRIVER_STATUS`. Supported TMC register monitoring uses ON instead.
A DIAG output configured for stall pulses is not automatically a general
fault output or home switch; its signal function must match the consumer.
Use [Sense setup](../SENSING_NOTES.md) for physical home/limit wiring and
[StallGuard setup](../SG_NOTES.md) for supported load-based detection.

## Sources

- [Pin defaults](../../src/pinmaps/Pins.defaults.h) and the selected board pinmap
- [Driver implementation selection](../../src/lib/axis/motor/stepDir/StepDir.h)
  and [legacy UART dependency](../../src/lib/axis/motor/stepDir/tmc/legacy/tmc2209/Tmc2209.h)
- [Generic mode/decay pins](../../src/lib/axis/motor/stepDir/generic/Generic.cpp)
- [UART mapping](../../src/lib/axis/motor/stepDir/tmc/tmcStepper/tmc2209/tmc2209.cpp)
  and [SPI mapping](../../src/lib/axis/motor/stepDir/tmc/tmcStepper/tmc2130/Tmc2130.cpp)
- [TMC2240](../../src/lib/axis/motor/stepDir/tmc/legacy/tmc2240/Tmc2240.cpp)

[Advanced topics](README.md)
