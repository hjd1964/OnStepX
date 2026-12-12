# Step/dir motors

[StepDirMotor](StepDir.h) implements the common motor interface with timer
callbacks; [StepDirPioMotor](StepDirPio.h) supplies finite, edge-counted PIO
motion on Arduino-Pico RP2040/RP2350. Axis owns coordinates and motion policy;
these classes own pulse generation, direction, backlash stepping, and driver
operations. Check motor/driver initialization before enabling motion.

## Timer motor

SQUARE alternates active/inactive callbacks, so each physical STEP needs two
callbacks. PULSE emits its active pulse in the callback; DEDGE requires a
compatible configured driver. Active microstep ratios change coordinate steps
per physical pulse. Axes 1/2 request hardware timers; auxiliary axes use the
cooperative path. A failed timer request changes achievable latency and rate.

HAL waveform allowances and application goto ceilings are documented in
[Platform timing](../../../../../docs/reference/platform-limits.md#timer-driven-stepdir-performance).
Scheduler resolution is defined by [OnTask](../../../tasks/README.md).
Driver timing requirements come from [StepDirDriver.cpp](StepDirDriver.cpp).
Use the selected driver's required active/inactive widths, rather than treating
callback frequency as a complete electrical timing specification.

## Driver configuration and failures

[StepDirDriver](StepDirDriver.h) defines microstep/current/decay/status operations.
Generic mode-pin drivers and [native TMC adapters](tmc/TmcStepDirNative.h) use
the same motor interface. [TMC](../../../tmc/README.md) owns register transport
and write-failure behavior; [StallGuard](tmc/STALLGUARD.md) owns learned load
monitoring. Wiring and current-unit selection are in the
[OnStepX driver guide](../../../../../docs/setup/driver-wiring.md).

## RP2040 / RP2350 PIO step/dir

The [PIO setup guide](../../../../HAL/CONFIGURATION.md#enable-rp2040--rp2350-pio-stepping)
owns backend selection and installation checks. `StepDirPioMotor` uses its own
pulse engine rather than the timer motor callbacks.

PIO supports SQUARE and PULSE. Both edges run in PIO, so SQUARE does not double
CPU interrupts. SQUARE produces approximately equal active/inactive times;
PULSE uses a fixed active width bounded by the driver minimum. Both modes
enforce minimum active and inactive widths, including auxiliary drivers
requiring pulses longer than 2 us. DEDGE is not supported by this backend.

### Capacity and timing

| Platform | Maximum local PIO step/dir motors | State machines used at capacity | Pulse-engine timebase |
| --- | ---: | ---: | --- |
| RP2040 | 4 | 8 across 2 PIO blocks | Approximately 8 MHz / 125 ns |
| RP2350 | 6 | 12 across 3 PIO blocks | Approximately 8 MHz / 125 ns |

`STEP_DIR_PIO` selects PIO for all configured local step/dir motors: mount,
rotator, and focusers. Any combination of axis numbers 1 through 9 is allowed;
configurations exceeding the chip's capacity are rejected at compile time.
STEP must be a native, valid GPIO below 32. Controller pins and drivers are
otherwise configured normally.

Each motor claims two state machines on one block: a finite pulse generator
and an independent emitted-edge counter running at the system clock. The
programs share 24 instruction words per used block. IRQ0 uses a shared handler;
blocks with an exclusive IRQ0 owner are skipped. RP2350B blocks whose GPIO
base excludes STEP are also skipped, preserving other libraries' mappings.
No DMA channel is claimed. Other PIO users can reduce capacity; unavailable
resources or state-machine initialization errors cause initialization to fail,
release claimed resources, and leave STEP inactive.

The pulse divider targets 8 MHz on either chip. The code uses the quantized
divider when calculating pulse widths and rate limits. Each active/inactive
minimum is rounded up to a whole pulse-engine tick, with a floor of four ticks
(about 0.5 us). The period limit also includes nine block-header ticks and is
rounded upward to OnTask's 1/16 us units.

At exactly 8 MHz, the calculated limits are:

| Driver timing requirement | Minimum width ticks | Clamped period (us/STEP) | Physical STEP/s per motor |
| --- | ---: | ---: | ---: |
| TMC2209, 103 ns | 4 | 2.125 | About 470,588 |
| A4988, 1 us | 8 | 3.125 | 320,000 |
| DRV8825, 2 us | 16 | 5.125 | About 195,122 |
| RAPS128, 7 us | 56 | 15.125 | About 66,116 |

These are calculated engine limits for either waveform, not hardware benchmark
results. Pulse blocks cover approximately 1 ms at high rates, giving roughly
1,000 refill interrupts/s per active motor rather than an interrupt per edge.
Actual aggregate throughput with four or six motors still needs measurement.
Reported rates include the active microstep ratio: for example, 470,588
physical STEP/s at ratio four represents about 1.88 million tracking steps/s.

PIO goto limits use each motor's calculated capacity. The slower mount axis
sets the common angular ceiling, including gearing and the axis2 slew-rate
percentage. Tracking uses OnTask PPS correction and carries block rounding
remainders to preserve average rate. PPS correction does not remove the
individual edge timebase's quantization.

### Motion state and fault handling

Position counts emitted edges; queued edges reserve the remaining target
distance. Coordinate, direction, and microstep changes stop and drain pending
motion first. Rate changes preserve phase bounded to one period. Stopping
during an active pulse holds it for at least the driver's pulse width before
forcing inactive.

Service/refill checks latch a driver fault and stop motion when the controller
heartbeat is older than 100 ms or an edge-count discrepancy is detected. This
is checked when service/refill runs, not an independent 100 ms hardware cutoff
during a long low-rate delay. Faults clear backlash motion and logically disable
the motor so Axis can finish aborting. The fault handler retains holding
current; explicitly disable to release it. Reboot after diagnosing a latched
fault. All motor API calls must stay on the initialization core.

## Performance verification

PIO has host simulation checks for both waveform modes, four/six concurrent
motors, edge accounting, timing transitions, fault handling, resource rollback,
and goto limits. Cross checks cover RP2040 and RP2350 Arm/RISC-V, GPIO-base
support, sparse/auxiliary axes, capacity rejection, and PIO OFF:

```text
python tools/check_step_dir_pio.py --native --unchanged
python tools/check_step_dir_pio.py --syntax --unchanged
```

Cross checks require the cached Arduino-Pico toolchain/build arguments under
`build/rp2350-check`. Simulation and compilation do not establish sustained
physical performance; PIO still needs bench verification.
