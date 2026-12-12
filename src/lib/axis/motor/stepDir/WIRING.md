# Connect standalone, UART, or SPI motor drivers

This reference covers local STEP/DIR drivers for mount, rotator, and focuser
axes. Use [Mount setup](../../../../../docs/setup/mount.md) or
[Rotator/focuser setup](../../../../../docs/setup/rotator-focuser.md) for scale, current, speed,
and motion checks. Encoder-feedback stepper drives also need
[Servo setup](../../../../../docs/setup/servo.md).

## Native TMC implementation

Configurable TMC drivers use built-in per-chip register implementations.
Neither TMCStepper nor the separate TMC2209 driver library is required.
Select the chip with `AXISn_DRIVER_MODEL`; timer/PIO pulse generation remains
a separate choice.

| Interface | Supported programmable models |
| --- | --- |
| SPI, hardware or software | TMC2130, TMC2160, TMC2660, TMC5160, TMC5161, TMC2240 |
| UART, hardware or software | TMC2208, TMC2225, TMC2209, TMC2226 |

For register, transport, and failure semantics see the
[native TMC reference](../../../tmc/README.md). Standalone drivers and TMC
`S` models use the generic mode-pin driver.

Software SPI is the default. Define `DRIVER_TMC_HW_SPI` to use the default
hardware SPI bus. The existing `DRIVER_TMC_STEPPER_HW_SPI` name is an alias.
For a mixture of hardware buses and software SPI, supply a bus pointer per axis:

```cpp
#define DRIVER_TMC_SPI_BUS(axis) ((axis) == 1 ? &SPI : nullptr)
#define DRIVER_TMC_SPI_FREQUENCY 2000000UL
```

A non-null bus must already use the pins routed to that socket. A null pointer
selects software SPI on its M0/M1/M2/M3 assignments. CS remains private to each
socket. The old `DRIVER_TMC_STEPPER` selector is accepted without selecting an
external library. Existing `DRIVER_TMC_STEPPER_STALLGUARD` and
`DRIVER_TMC_STEPPER_AUTOGRAD` feature names remain supported.

Current settings remain **peak mA**. Runtime parameter names and ranges are
available through the normal parameter interface; SG and non-SG drivers retain
their respective parameter sets. TMC2660 provides SpreadCycle and run-current
control, with no separate automatic hold-current register.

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
[timer waveform limits](../../../../../docs/reference/platform-limits.md#timer-driven-stepdir-performance)
or [PIO timing](README.md#capacity-and-timing). PIO additionally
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
Hardware SPI uses the selected peripheral bus pins with a separate chip
select per driver. TMC2240 follows the same transport selection.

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

For TMC2209/TMC2226, addresses must match
`SERIAL_TMC_ADDRESS_MAP(axisNumber - 1)`. With dedicated M0/M1 pins,
firmware sets the two address bits. A shared hardware-UART pinmap without
`DEDICATED_MODE_PINS` retains the standard HIGH/HIGH convention; module
straps or isolated pins establish the required addresses. Separate software
links also use the address map. TMC2208/TMC2225 always use address zero, so
multiple such devices need isolated links.

The existing `SERIAL_TMC`, `SERIAL_TMC_HARDWARE_UART`,
`SERIAL_TMC_BAUD`, `SERIAL_TMC_RX`, `SERIAL_TMC_TX`,
`SERIAL_TMC_INVERT`, and address-map options remain available.
Software step/dir UART defaults to write-only when `SERIAL_TMC_RX_DISABLE` is true;
set it false and connect RX for readback. Hardware UART uses its port's RX,
or write-only operation when `SERIAL_TMC_RX` is OFF. Define
`DRIVER_TMC_UART_WRITE_ONLY ON` to force write-only operation on either
transport. Servo UART modes retain their required RX path independently of the
legacy step/dir RX-disable default; an OFF RX pin or forced global write-only
mode still prevents servo initialization. `SERIAL_TMC_RXTX_SET` preserves
port pins that have already been configured.

Write-only links configure the driver without status, detection, or
StallGuard readback. With RX enabled, replies must have the correct register
address and CRC. Echoes and unrelated bytes are skipped; failed or timed-out
reads are reported as communication failures. The driver does not silently
switch a failed bidirectional link to write-only operation. TMC servo modes
using a chip's internal velocity generator require bidirectional communication.

See [Serial setup](../../../serial/CONFIGURATION.md#connect-uart-drivers-or-an-encoder-bridge)
and [transport ownership](../../../../../docs/reference/transports.md#serial-transport-and-library-ownership).

## SPI drivers

For the software-SPI mapping above, connect controller MOSI to module SDI,
SCK to SCK, and MISO to SDO. Each module needs its own CS; compatible modules
can share the other three bus signals. Select SPI mode on the actual module.
Its CLK input, if present, is different from SPI SCK.

MISO is optional for step/dir configuration on every supported SPI model.
Assign M3 to OFF, or define `DRIVER_TMC_SPI_WRITE_ONLY ON`, for write-only
operation. Driver detection, register status, and StallGuard are then
unavailable; a separately configured physical fault input can still be used.
TMC servo modes using the chip's internal motion generator require a return
path. `SERVO_TMC2240_PIO` and `SERVO_TMC5160_PIO` also support write-only SPI
with register status disabled; their STEP output is generated by RP2040/RP2350
PIO. Connect the socket's normal STEP, DIR and enable pins in addition to SPI.
The 5160 must be in hardware STEP/DIR mode (SD_MODE high), as on a normal
StepStick installation. Neither option uses the chip's internal motion engine.
These choices require the Arduino-Pico core and an encoder for servo feedback.
See [PIO servo configuration](../servo/README.md#tmc-pio-servo-modes).

With MISO enabled, chip identity and status reads identify communication
failures on the register-based parts. TMC2660 uses its own 20-bit response
format and has no readable identity register: an all-high response is rejected,
while an all-low moving status cannot conclusively establish connection health.

The StallGuard helper's intentional zero/all-one rejection is unchanged.

### TMC2240 current reference

TMC2240 supports the same hardware/software SPI and write-only choices as the
other SPI drivers. Its current reference remains chip-specific; the step/dir
driver supports the existing StallGuard2 helper in SpreadCycle.

`TMC2240_RREF` describes the module's IREF resistor, not an external sense
resistor. Its default is 12000 ohms, with a supported software range of
12000-60000 ohms; match the fitted resistor. `AXISn_DRIVER_RSENSE` does not
set TMC2240 current. For other applicable TMC drivers, RSENSE must match their
current-sense hardware. Internal interpolation does not change the external
step scale.

## Fault and diagnostic connections

For a physical fault input, select the appropriate HIGH/LOW active level in
`AXISn_DRIVER_STATUS`. Supported TMC register monitoring uses ON instead.
A DIAG output configured for stall pulses is not automatically a general
fault output or home switch; its signal function must match the consumer.
Use [Sense setup](../../../../../docs/setup/inputs.md) for physical home/limit wiring and
[StallGuard setup](../../../../../docs/setup/stallguard.md) for supported load-based detection.

## Sources

- [Pin defaults](../../../../pinmaps/Pins.defaults.h) and the selected board pinmap
- [Native driver interface and references](../../../tmc/README.md)
- [SPI/UART transports](../../../tmc/Transport.cpp)
- [UART and bus configuration](../../../tmc/Config.cpp)
- [Motor integration](tmc/TmcStepDirNative.cpp)
- [Generic mode/decay pins](generic/Generic.cpp)
- [TMC2240](../../../tmc/drivers/tmc2240/Tmc2240.cpp)

## Continue

With the interface and fault wiring checked, configure current, scale, and
short test moves in [mount setup](../../../../../docs/setup/mount.md) or [servo setup](../../../../../docs/setup/servo.md).

[Documentation home](../../../../../docs/README.md)
