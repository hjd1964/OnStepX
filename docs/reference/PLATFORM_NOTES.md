# Platform Timing and PIO Internals

Use [Platform setup](../PLATFORM_NOTES.md) for choosing/enabling the backend
and testing the installed controller. Tables here describe source-level
timebases and configured limits, not measured throughput guarantees.

## Hardware timers and resolution

OnTask expresses periods in units of 1/16 us (62.5 ns). That is the period
representation, not a promise of 62.5 ns hardware resolution. The table gives
the backend's timer timebase or interface. Interrupt latency, time spent with
interrupts disabled, and callback execution add timing error beyond that grid.
Long periods can also be quantized by software prescaling.

| Platform recognized by the HAL | OnTask hardware timer backend | Backend capacity | Timer resolution / interface |
| --- | --- | --- | --- |
| AVR ATmega328P | Timer1, 2 MHz at the assumed 16 MHz CPU clock | 1 | 0.5 us |
| AVR ATmega1280 / ATmega2560 | Timer1, Timer3, Timer4, Timer5 at 2 MHz | 4 | 0.5 us |
| Teensy 3.0, 3.1/3.2, 3.5, 3.6 | Teensyduino `IntervalTimer` | Up to 4 | Fractional us; physical resolution depends on the processor, bus clock, and core |
| Teensy 4.0, 4.1, MicroMod | Teensyduino `IntervalTimer` | Up to 4 | Fractional us; physical resolution depends on the clock and core |
| STM32F103xB, F303xC, F401xC, F411xE, F407xx, F446xx | STM32duino `HardwareTimer`, nominal 4 MHz | 4 | 0.25 us |
| STM32H723xx, H743xx, H750xx | STM32duino `HardwareTimer`, nominal 4 MHz | 4 | 0.25 us |
| ESP32 with Arduino-ESP32 2.x or 3.x API | Arduino hardware timers, requested 16 MHz | Up to 4; chip/core dependent | Nominal 0.0625 us |
| Arduino UNO R4 WiFi (RA4M1) | Renesas `FspTimer` GPT, 3 MHz | Up to 4 | About 0.333 us |
| RP2040, Arduino-Pico | SDK hardware alarms on the system timer | Up to 4; normally 3 free | 1 us, with fractional us carried between intervals |
| RP2350, Arduino-Pico, Arm or RISC-V | SDK hardware alarms on TIMER1 | 4 | 1 us, with fractional us carried between intervals |
| Arduino M0 / SAMD | No dedicated backend selected | 0 | Cooperative software scheduling |
| ESP8266 | No dedicated backend selected | 0 | Cooperative software scheduling |
| RP2040 / RP2350 with `__MBED__` | No dedicated backend selected | 0 | Cooperative software scheduling; PIO motor backend unavailable |

The timer selector additionally recognizes ATmega168, but the platform HAL
selector does not list it separately. Similarly, the Renesas timer backend
recognizes UNO R4 builds generally, while the explicit platform HAL selection
is for UNO R4 WiFi. Timer backend code alone does not establish full board support.
Unlisted STM32 parts and unknown targets do not automatically inherit a working
hardware timer backend.

OnStepX enables three logical hardware timer channels by default, or four on
ESP32 and non-Mbed RP2350. The sidereal clock normally requests the first
channel. Backend capacity is therefore different from available motor channels.
The existing `StepDirMotor` requests hardware timers for axes 1 and 2; axes 3
through 9 use software motor callbacks. PIO motor capacity is separate from
these timer channels.

For task priorities, allocation, period semantics, and software fallback, see
the [OnTask contracts](ONTASK.md).

### Resource and core considerations

- AVR and STM32 timer assignments can conflict with PWM and other libraries.
  The STM32 assignments vary by part; check
  [the backend](../../src/lib/tasks/HAL_STM32_HWTIMER.h) before sharing timers.
- Teensy uses `IntervalTimer` resources; other users of that API can exhaust
  them. ESP32 timer availability depends on the chip and other timer users.
- The UNO R4 backend tries free GPT channels first, then PWM-reserved channels.
  Taking a PWM channel removes `analogWrite()` on pins sharing that channel.
- Arduino-Pico normally reserves one RP2040 alarm, leaving three for OnTask.
  RP2350 uses TIMER1, leaving the core's default TIMER0 alone. Both backends
  respect SDK alarm claims and release alarms when tasks are removed.
- RP timer tasks must be initialized, updated, and removed on the OnTask core.
  Fractional deadline accumulation preserves average cadence; late events are
  skipped without a burst of catch-up callbacks. Flash operations and interrupt
  masking can still delay callbacks.

### Backend callback behavior

The shared scheduler contract leaves interrupt priority and interval extension
to each backend:

| Backend | Implementation details |
| --- | --- |
| AVR | Direct 16-bit timer configuration and software prescaling; ignores the interrupt-priority argument. Mega channels map to Timer1/3/4/5. |
| Teensy | Passes priority through `IntervalTimer`; software prescaling extends longer intervals. |
| STM32 | Part-specific `HardwareTimer` assignments and software prescaling; inspect the selected timer before sharing it with PWM or another library. |
| ESP32 | Core 2.x numbered-timer API or 3.x frequency-allocation API; timer callbacks/shared updates use a critical section. The OnTask interrupt-priority argument is not applied. |
| UNO R4 | `FspTimer` GPT allocation, assuming a 48 MHz source divided to 3 MHz; interrupt priority maps to `8 + hwPriority`. |
| RP2040/RP2350 | SDK alarm claims are released on task removal. Deadlines accumulate fractional microseconds; late events skip missed intervals. A stopped task retains a 1 ms alarm to detect a new period. Task access stays on the OnTask core. |

Arduino-Pico identifies both RP families with `ARDUINO_ARCH_RP2040`; the HAL
checks `PICO_RP2350` first to select Pico 2. RP2350 reset uses the SDK watchdog
on Arm and RISC-V. Neither alarm backend changes PWM or the free-running clock.

## Timer-driven step/dir performance

`HAL_MAXRATE_LOWER_LIMIT` is the platform's SQUARE-mode goto reference period
in us per physical STEP, before microstep-mode scaling. The reciprocal below
is a configuration reference, **not a measured sustained step rate**. It does
not establish an independent per-axis throughput guarantee under full load.

| Platform / condition | SQUARE reference (us/step) | Reciprocal (kstep/s) |
| --- | ---: | ---: |
| ATmega328P / ATmega1280 / ATmega2560 | 76.8 | 13.0 |
| Arduino M0 / SAMD | 40 | 25.0 |
| ESP8266 | 60 | 16.7 |
| UNO R4 WiFi | 60 | 16.7 |
| ESP32, `CAN_PLUS == OFF` | 40 | 25.0 |
| ESP32, `CAN_PLUS != OFF` | 60 | 16.7 |
| STM32F103 | 34 | 29.4 |
| STM32F303 | 20 | 50.0 |
| STM32F401 / F411 | 20 | 50.0 |
| STM32F407 / F446 | 14 | 71.4 |
| STM32H723 / H743 / H750 | 1.5 | 666.7 |
| Teensy 3.0 / 3.1 / 3.2 HAL, CPU below 72 MHz | 28 | 35.7 |
| Same HAL, CPU 72 to below 96 MHz | 14 | 71.4 |
| Same HAL, CPU 96 to below 120 MHz | 12 | 83.3 |
| Same HAL, CPU at least 120 MHz | 10 | 100.0 |
| Teensy 3.5 | 12 | 83.3 |
| Teensy 3.6, CPU below 180 MHz | 4.8 | 208.3 |
| Teensy 3.6, CPU 180 to below 240 MHz | 2.6 | 384.6 |
| Teensy 3.6, CPU at least 240 MHz | 2 | 500.0 |
| Teensy 4.0 / 4.1 / MicroMod | 1.5 | 666.7 |
| RP2040 / RP2350, existing timer motor backend | 76.8 | 13.0 |

The CPU bands describe the HAL's conditional constants, not a recommendation
to overclock a board. Several STM32 constants explicitly assume Fastest (`-O3`)
optimization. The RP timer constants remain conservative pending physical
measurements; PIO uses a separate limit described below.

For the existing timer motor backend:

- SQUARE needs two motor callbacks per STEP. Hardware timer backends clamp
  nonzero callback periods below 1 us to 1 us. That gives an ideal upper bound
  of 500 k physical STEP/s in SQUARE with a microstep ratio of 1, even where
  the reference table's reciprocal is higher. CPU load can lower it further.
- The goto limiter divides the reference period by 1.6 for PULSE or DEDGE.
  For example, 40 us becomes 25 us, a 40 kstep/s reference. This changes the
  requested limit, not the processor's measured capacity. DEDGE also requires
  an appropriately configured driver.
- PULSE width depends on the ISR path and GPIO implementation. Driver
  initialization checks its timing requirement against `HAL_PULSE_WIDTH`
  for axes 1/2, or the 2 us allowance for auxiliary axes. Several HAL widths
  are estimates. Teensy 4.x and STM32H7 set `HAL_PULSE_WIDTH` to zero, which
  rejects known driver pulse requirements on axes 1/2 in PULSE mode; use SQUARE.
- Larger slew microsteps reduce physical STEP demand. A ratio of four means
  each pulse advances four tracking-coordinate steps; it does not multiply
  the physical pulse rate. Goto limits account for the configured ratios.

Timer resolution, STEP width, maximum callback rate, and angular slew speed
are different quantities. Convert a physical pulse rate to angular speed
using the motor's active microstep setting and the mount's reduction ratio.
For servo motors, scheduler timing is only part of performance; see the
[servo control reference](SERVO_CONTROL.md) for feedback, encoder, and PWM requirements.

## RP2040 / RP2350 PIO step/dir

The [PIO setup guide](../PLATFORM_NOTES.md#enable-rp2040--rp2350-pio-stepping)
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

## Sources

- [Platform HAL selector](../../src/HAL/HAL.h) and the platform headers it includes
  define processor selection, goto reference periods, and pulse-width allowances.
- [Timer backend selector](../../src/lib/tasks/HAL_HWTIMERS.h) and
  [OnStepX constants](../../src/Constants.h) define timer support and enabled channels.
- [Timer step/dir motor](../../src/lib/axis/motor/stepDir/StepDir.cpp),
  [PIO motor](../../src/lib/axis/motor/stepDir/StepDirPio.cpp), and
  [driver timing table](../../src/lib/axis/motor/stepDir/StepDirDriver.cpp)
  define waveform generation and timing requirements.
- [Goto rate limiting](../../src/telescope/mount/goto/Goto.cpp) applies the platform
  references or motor-specific capacities.
