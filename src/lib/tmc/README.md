# Native TMC drivers

The motor-facing virtual interface is in [Driver.h](Driver.h).
[Transport.h](Transport.h) provides register framing without chip register bits.
Each directory under [drivers](drivers) contains an independent chip class
with its own register shadows, current conversion, and status decoding.

Supported SPI chips are TMC2130, TMC2160, TMC2660, TMC5160, TMC5161, and
TMC2240. Supported UART chips are TMC2208, TMC2225, TMC2209, and TMC2226.
The OnStepX step/dir adapters retain the existing SG/non-SG parameter sets and
share motor operations through virtual base methods. TMC2130/TMC5160 DC servo
and TMC2209/TMC5160 stepper-servo modes use the same chip backends.
PIO servo modes use these same chip backends; their STEP source, configuration,
and resource/timing behavior are documented in
[TMC PIO servo modes](../axis/motor/servo/README.md#tmc-pio-servo-modes).
The continuous generator itself is documented in [Pulse](../pulse/README.md).

Hardware/software SPI and UART configuration is described in
[Stepper driver wiring](../axis/motor/stepDir/WIRING.md#native-tmc-implementation).
Both transports support explicit write-only operation. A failed return path
on a bidirectional link is a communication error. The existing StallGuard
algorithm and zero/all-one filtering are preserved. TMC2240 uses StallGuard2
in SpreadCycle with bidirectional SPI; its separate StealthChop StallGuard4
path is not exposed by the helper.

UART register reads make one attempt, checking the register and CRC on the
reply. A failed transaction reports a communication error without retrying;
successful replies leave 32 bit times for the node to release the shared wire.
Before sending a request, old receive data is discarded with a 1024-byte limit.
This bounds continuous noise without treating interrupt delays during cleanup
as a communication failure.
Writes retain the modified legacy driver's 16-bit-time inter-command pause,
including on write-only links; reads retain its 32-bit-time pause.

ESP32 hardware UART uses a four-byte RX FIFO threshold and a one-symbol idle
timeout for short request/reply packets. In debug builds, a failed step/dir
UART status poll logs the node, register, final transport result, attempt count,
received/discarded byte counts, CRC failures, elapsed microseconds, and trailing
received bytes. A valid reply followed by a status failure exposes the returned
identity word as well, so it can be distinguished from a missing/damaged reply.

`Driver::hasWriteError()` latches a failure reported by the transport, including
failures from the void configuration methods. Initialization and enable reject
an incomplete setup, status keeps the communication error visible, and further
chopper writes request disabled outputs. A successful later write cannot prove
that the complete configuration is correct; `begin()` clears the latch and the
caller must configure the driver again before enabling it. The OnStepX adapters
perform that configuration when reinitialized. Write-only links still cannot
confirm physical delivery or detect a missing driver.

## Configuration compatibility

- `DRIVER_TMC_STEPPER` no longer selects an external dependency.
- `DRIVER_TMC_STEPPER_HW_SPI` aliases `DRIVER_TMC_HW_SPI`.
- `DRIVER_TMC_SPI_BUS(axis)` returns a configured `SPIClass*`, or
  `nullptr` for software SPI on that axis.
- `DRIVER_TMC_SPI_FREQUENCY` defaults to 2 MHz for hardware SPI.
- `DRIVER_TMC_SPI_WRITE_ONLY ON` disables SPI readback globally;
  an individual socket can instead assign M3 to OFF.
- `DRIVER_TMC_UART_WRITE_ONLY ON` forces UART write-only operation.
- Existing serial-port, address-map, RX-disable, inversion, sense-resistor,
  current-limit, AUTOGRAD, and StallGuard settings remain available.
- TMC2208/TMC2225 use UART address zero. TMC2660 has SpreadCycle and a
  single run-current register. TMC2240 uses its IREF resistor.

Calls belong to the motor-control context; a bus should not simultaneously
be driven from another core or interrupt handler.

## Verification

`python tests/check_tmc_native.py` runs the transport/register regressions
using the local minimal MSVC installation. The harness does not require the
C++ standard library. It covers hardware/software SPI framing, UART CRC,
echo handling, timeouts, write-only operation, current conversion, power-off
state retention, and per-chip status decoding. UART receive checks cover delayed
and truncated packets, slow cleanup of buffered echoes on shared nodes,
the receive cleanup byte limit, continuous noise before and after a request, timer
rollover, and recovery after a rejected CRC. Startup checks cover a failed
write at each initialization step, successful retries, and clearing retained
UART velocity commands before returning control to the STEP input.
Direct-current mode and signed-velocity checks inject failures between coupled
writes, check that later writes cannot commit a rejected mode or direction,
and verify successful retries on TMC2130/TMC5160/TMC5161 as applicable.
It checks that raw zero and
all-one SG samples remain available for the existing filter to reject.
The actual step/dir current/decay and enable method bodies are also exercised
with all ten chip backends to verify that power cycling preserves tracking or
slewing settings, including when the mode is selected before waking the motor.
Failed configuration and enable writes are checked across all chip backends;
the production step/dir and servo helpers must preserve the error until
reinitialization and reject power-up even if later writes or reads succeed.

`python tests/check_tmc_native_syntax.py` checks integration against an
Arduino compilation database; use `--compile-commands path/to/compile_commands.json`
to select the board toolchain. It creates isolated configuration copies under
`build/native-tmc-check` and covers every chip, bus options, all four TMC servo
modes, and accessory-axis factories. Use `--profile name` for a focused check.
Software checks do not establish electrical
operation or current/decay tuning on physical modules.

`python tests/check_servo_pio.py` runs the actual PIO pulse-engine C++ and
assembled instructions in a host simulator, including very slow tracking with
frequent rate changes, stop/restart, pulse widths and resource exhaustion.
The `servo_pio*` syntax profiles cover both new models and accessory factories.

## Register and protocol references

- [Analog Devices TMC2130](https://www.analog.com/en/products/tmc2130.html)
- [Analog Devices TMC2160](https://www.analog.com/en/products/tmc2160.html)
- [Analog Devices TMC2660](https://www.analog.com/en/products/tmc2660.html)
- [Analog Devices TMC5160](https://www.analog.com/en/products/tmc5160.html)
- [Analog Devices TMC5161](https://www.analog.com/en/products/tmc5161.html)
- [Analog Devices TMC2208](https://www.analog.com/en/products/tmc2208.html)
- [Analog Devices TMC2225](https://www.analog.com/en/products/tmc2225.html)
- [Analog Devices TMC2209](https://www.analog.com/en/products/tmc2209.html)
- [Analog Devices TMC2226](https://www.analog.com/en/products/tmc2226.html)
- [Analog Devices TMC2240](https://www.analog.com/en/products/tmc2240.html)
- [Analog Devices TMC2209 UART protocol](https://github.com/analogdevicesinc/TMC-API/tree/master/tmc/ic/TMC2209)
