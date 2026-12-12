#include "PioPulse.h"
#if !defined(__MBED__) && (defined(ARDUINO_ARCH_RP2040) || defined(ARDUINO_ARCH_RP2350))
#include "PioPulse.pio.h"
#include <math.h>
#include <hardware/clocks.h>
#include <hardware/gpio.h>
#include <hardware/sync.h>
#include <pico/time.h>

namespace {
  struct Program { uint users = 0, offset = 0; } programs[NUM_PIOS];
  bool pins[NUM_BANK0_GPIOS] = {};
  constexpr uint32_t overhead = 7;
}

namespace onstep {
bool PioPulse::begin(int16_t stepPin) {
  if (pio) return stepPin == pin;
  if (stepPin < 0 || (uint)stepPin >= NUM_BANK0_GPIOS || pins[stepPin]) return false;
  PIO candidate = nullptr;
  int machine = -1;
  uint programOffset = 0;
  bool added = false;
  // Reuse this engine's program where there is a compatible free SM.
  for (uint block = 0; block < NUM_PIOS; block++) {
    PIO other = pio_get_instance(block);
    const uint base = pio_get_gpio_base(other);
    if (!programs[block].users || (uint)stepPin < base || (uint)stepPin >= base + 32) continue;
    machine = pio_claim_unused_sm(other, false);
    if (machine >= 0) { candidate = other; programOffset = programs[block].offset; break; }
  }
  if (machine < 0) {
    uint claimed;
    // SDK arbitration also maps an entirely unused RP2350B PIO to GPIO 16..47
    // when required, without changing a block owned by another PIO user.
    if (!pio_claim_free_sm_and_add_program_for_gpio_range(&onstep_servo_pulse_program,
          &candidate, &claimed, &programOffset, stepPin, 1, true)) return false;
    machine = claimed;
    added = true;
  }
  pio_sm_config config = onstep_servo_pulse_program_get_default_config(programOffset);
  sm_config_set_set_pins(&config, stepPin, 1);
  const float divider = (float)clock_get_hz(clk_sys)/8000000.0F;
  sm_config_set_clkdiv(&config, divider);
  if (pio_sm_init(candidate, machine, programOffset, &config) != 0) {
    if (added) pio_remove_program(candidate, &onstep_servo_pulse_program, programOffset);
    pio_sm_unclaim(candidate, machine);
    return false;
  }
  pio = candidate; sm = machine; offset = programOffset; pin = stepPin;
  Program &program = programs[pio_get_index(pio)];
  program.offset = offset; program.users++; pins[pin] = true;
  clockHz = (double)clock_get_hz(clk_sys)*256.0/lroundf(divider*256.0F);
  // Initialize the PIO latch LOW before handing over the pin, preventing an edge.
  pio_sm_exec(pio, sm, pio_encode_set(pio_pins, 0));
  pio_sm_set_consecutive_pindirs(pio, sm, pin, 1, true);
  pio_gpio_init(pio, pin);
  gpio_set_input_enabled(pin, true);
  return true;
}

void PioPulse::stop() {
  if (!pio || !period) return;
  const uint32_t saved = save_and_disable_interrupts();
  pio_sm_set_enabled(pio, sm, false);
  // Never truncate an active STEP pulse, even if halted during its delay slots.
  busy_wait_us_32(1);
  pio_sm_exec(pio, sm, pio_encode_set(pio_pins, 0));
  pio_sm_clear_fifos(pio, sm);
  pio_sm_restart(pio, sm);
  period = 0;
  restore_interrupts(saved);
}

void PioPulse::end() {
  if (!pio) return;
  stop();
  gpio_put(pin, false);
  gpio_set_dir(pin, true);
  gpio_set_function(pin, GPIO_FUNC_SIO);
  pio_sm_unclaim(pio, sm);
  Program &program = programs[pio_get_index(pio)];
  if (--program.users == 0) pio_remove_program(pio, &onstep_servo_pulse_program, offset);
  pins[pin] = false;
  pio = nullptr; sm = -1; pin = -1;
}

float PioPulse::setFrequency(float frequency) {
  if (!pio) return 0;
  if (!isfinite(frequency) || frequency <= 0) { stop(); return 0; }
  double ticks = clockHz/frequency;
  if (ticks < overhead) ticks = overhead;
  if (ticks > UINT32_MAX) ticks = UINT32_MAX;
  const uint32_t next = (uint32_t)(ticks + 0.5);
  if (next == period) return (float)(clockHz/period);

  const uint32_t saved = save_and_disable_interrupts();
  pio_sm_set_enabled(pio, sm, false);
  const uint32_t started = time_us_32();
  double remaining = next;
  if (period) {
    // Let the GPIO input synchronizer settle after halting, and complete any
    // active HIGH delay before reading phase or changing the output latch.
    busy_wait_us_32(1);
    const uint pc = pio_sm_get_pc(pio, sm) - offset;
    if (!gpio_get(pin) && pc == 1) {
      // Preserve fractional progress through the LOW countdown. Restarting a
      // full period on every servo update would starve low tracking rates.
      pio_sm_exec(pio, sm, pio_encode_mov(pio_isr, pio_y));
      pio_sm_exec(pio, sm, pio_encode_push(false, false));
      remaining = ((double)pio_sm_get(pio, sm) + 1)*next/period;
    } else if (!gpio_get(pin) && pc == 2) {
      remaining = 0; // Next instruction is the rising edge.
    } else if (!gpio_get(pin)) {
      remaining = (double)(period - 5)*next/period;
    }
  }
  pio_sm_exec(pio, sm, pio_encode_set(pio_pins, 0));
  pio_sm_clear_fifos(pio, sm);
  pio_sm_restart(pio, sm);
  pio_sm_put(pio, sm, next - overhead);
  pio_sm_exec(pio, sm, pio_encode_pull(false, true));
  pio_sm_exec(pio, sm, pio_encode_mov(pio_x, pio_osr));
  // Account for time spent changing the rate while the SM was halted.
  remaining -= (uint32_t)(time_us_32() - started)*clockHz/1000000.0;
  // At least 0.5 us LOW, also guaranteeing DIR setup after a stop/reversal.
  if (remaining < 4) remaining = 4;
  pio_sm_put(pio, sm, (uint32_t)(remaining + 0.5) - 1);
  pio_sm_exec(pio, sm, pio_encode_pull(false, true));
  pio_sm_exec(pio, sm, pio_encode_mov(pio_y, pio_osr));
  pio_sm_exec(pio, sm, pio_encode_jmp(offset + 1));
  period = next;
  pio_sm_set_enabled(pio, sm, true);
  restore_interrupts(saved);
  return (float)(clockHz/period);
}
}
#endif
