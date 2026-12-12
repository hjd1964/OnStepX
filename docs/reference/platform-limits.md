# Platform Timing and Motion Limits

Use [Platform setup](../setup/platform.md) for choosing/enabling the backend
and testing the installed controller. The table here describes configured HAL
limits; timer and pulse-engine internals are linked to their library references.

## Hardware timers and resolution

Timer timebases, backend capacity, IRQ behavior, and resource conflicts are
maintained in [OnTask hardware backends](../../src/lib/tasks/BACKENDS.md).

OnStepX configures 60 software task slots. It enables three logical hardware
timer channels by default, or four on ESP32 and non-Mbed RP2350. The sidereal clock normally requests the first
channel. Backend capacity is therefore different from available motor channels.
The existing `StepDirMotor` requests hardware timers for axes 1 and 2; axes 3
through 9 use software motor callbacks. PIO motor capacity is separate from
these timer channels.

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
[servo control reference](../../src/lib/axis/motor/servo/README.md) for feedback, encoder, and PWM requirements.

## RP2040 / RP2350 PIO step/dir

The [step/dir library reference](../../src/lib/axis/motor/stepDir/README.md#rp2040--rp2350-pio-stepdir)
owns PIO resource claims, pulse calculations, edge accounting, fault behavior,
and verification commands. Use the [PIO setup guide](../../src/HAL/CONFIGURATION.md#enable-rp2040--rp2350-pio-stepping)
for backend selection and installation checks. This finite-motion backend is
separate from the [continuous servo pulse source](../../src/lib/pulse/README.md).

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
