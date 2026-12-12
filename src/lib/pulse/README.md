# Continuous PIO STEP output

[onstep::PioPulse](PioPulse.h) generates a continuous positive pulse rate on
Arduino-Pico RP2040/RP2350 builds, excluding Mbed. It supplies rate only: the
servo consumer owns position, encoder feedback, DIR, and driver configuration.
Finite target motion uses a separate [StepDirPioMotor](../axis/motor/stepDir/README.md#rp2040--rp2350-pio-stepdir).

`begin(pin)` claims a valid native GPIO, one PIO state machine, and a shared
four-instruction program. Repeated begin succeeds only for the same pin;
duplicate pins and unavailable resources fail. SDK arbitration respects other
PIO users and compatible RP2350B GPIO windows. `end()` releases the state
machine/program reference and restores STEP as a LOW SIO output. Instances
cannot be copied; destruction calls `end()`.

`setFrequency()` accepts pulses/second and returns the achieved quantized rate.
Nonpositive or nonfinite input stops output. The nominal timebase is 8 MHz,
with the actual divider used for calculations; the 7..UINT32_MAX tick period
gives approximately 1.14 MHz down to 0.0019 Hz. HIGH width is about 0.5 us.
Rates outside that range clamp, so callers must use the returned result.

Rate changes preserve fractional progress through the LOW phase; frequent
servo updates do not restart an entire slow period. Stop/rate changes complete
an active pulse before forcing LOW and enforce a LOW interval before restarting.
These operations briefly mask interrupts and wait about 1 us. Keep calls on
the owning control core; this class does not supply cross-core synchronization
or a controller-heartbeat cutoff.

[PioPulse.cpp](PioPulse.cpp) and [PIO instructions](PioPulse.pio.h) are exercised
by [check_servo_pio.py](../../../tests/check_servo_pio.py). Simulation checks
rate changes, stopping, pulse timing, and resource failures; verify physical
STEP/DIR timing with the actual driver as well.
