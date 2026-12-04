// -----------------------------------------------------------------------------------
// Finite PIO STEP blocks with an independent hardware emitted-edge counter.
#include "StepDirPio.h"

#if defined(STEP_DIR_MOTOR_PRESENT) && STEP_DIR_PIO == ON

#include "StepDirPio.pio.h"
#include "../../../tasks/OnTask.h"
#include <hardware/clocks.h>
#include <hardware/gpio.h>
#include <hardware/irq.h>
#include <hardware/sync.h>
#include <pico/platform.h>
#include <pico/time.h>

extern volatile unsigned long _task_ppsAverageSubMicros;

namespace {
  struct PioPrograms {
    uint users = 0;
    uint pulseOffset = 0, countOffset = 0;
  } programs[NUM_PIOS];
  StepDirPioMotor *instances[NUM_PIOS][4] = {};
  // Axis numbers are 1..9; available PIO resources bound the active motor count.
  StepDirPioMotor *axes[9] = {};
  template<uint index> void serviceAxis() { if (axes[index]) axes[index]->service(); }
  void (*const serviceCallbacks[9])() = {
    serviceAxis<0>, serviceAxis<1>, serviceAxis<2>, serviceAxis<3>, serviceAxis<4>,
    serviceAxis<5>, serviceAxis<6>, serviceAxis<7>, serviceAxis<8>
  };
  const char *const serviceNames[9] = {
    "PioMot1", "PioMot2", "PioMot3", "PioMot4", "PioMot5",
    "PioMot6", "PioMot7", "PioMot8", "PioMot9"
  };
  constexpr uint32_t headerTicks = 9;
  constexpr double frameSeconds = 0.001;
}

StepDirPioMotor::StepDirPioMotor(uint8_t number, int8_t reverse, const StepDirPins *pins, StepDirDriver *driver)
  : Motor(number, reverse), driver(driver), Pins(pins) {
  strcpy(axisPrefix, " Axis_Pio, ");
  axisPrefix[5] = '0' + number;
  driverType = STEP_DIR;
}

bool StepDirPioMotor::claimResources() {
  for (uint block = 0; block < NUM_PIOS; block++) {
    PIO candidate = pio_get_instance(block);
    // RP2350B blocks may already address GPIO 16..47 for another library.
    // Keep that mapping and only claim a block that can address this STEP pin.
    const uint gpioBase = pio_get_gpio_base(candidate);
    if ((uint)Pins->step < gpioBase || (uint)Pins->step >= gpioBase + 32) continue;
    if (!programs[block].users && irq_get_exclusive_handler(pio_get_irq_num(candidate, 0))) continue;
    int pulse = pio_claim_unused_sm(candidate, false);
    if (pulse < 0) continue;
    int counter = pio_claim_unused_sm(candidate, false);
    if (counter < 0) { pio_sm_unclaim(candidate, pulse); continue; }
    PioPrograms &shared = programs[block];
    if (shared.users == 0) {
      if (!pio_can_add_program(candidate, &onstep_step_dir_program)) {
        pio_sm_unclaim(candidate, pulse); pio_sm_unclaim(candidate, counter); continue;
      }
      shared.pulseOffset = pio_add_program(candidate, &onstep_step_dir_program);
      if (!pio_can_add_program(candidate, &onstep_step_count_program)) {
        pio_remove_program(candidate, &onstep_step_dir_program, shared.pulseOffset);
        pio_sm_unclaim(candidate, pulse); pio_sm_unclaim(candidate, counter); continue;
      }
      shared.countOffset = pio_add_program(candidate, &onstep_step_count_program);
      irq_add_shared_handler(pio_get_irq_num(candidate, 0), irqHandler, PICO_SHARED_IRQ_HANDLER_DEFAULT_ORDER_PRIORITY);
    }
    shared.users++;
    pio = candidate; pulseSm = pulse; countSm = counter;
    pulseOffset = shared.pulseOffset; countOffset = shared.countOffset;
    return true;
  }
  return false;
}

void StepDirPioMotor::releaseResources() {
  if (!pio) return;
  const uint block = pio_get_index(pio);
  pio_set_irq0_source_enabled(pio, (pio_interrupt_source_t)(pis_interrupt0 + pulseSm), false);
  pio_sm_set_enabled(pio, pulseSm, false);
  pio_sm_set_enabled(pio, countSm, false);
  pio_interrupt_clear(pio, pulseSm);
  instances[block][pulseSm] = nullptr;
  pio_sm_unclaim(pio, pulseSm); pio_sm_unclaim(pio, countSm);
  PioPrograms &shared = programs[block];
  if (--shared.users == 0) {
    pio_remove_program(pio, &onstep_step_dir_program, shared.pulseOffset);
    pio_remove_program(pio, &onstep_step_count_program, shared.countOffset);
    irq_remove_handler(pio_get_irq_num(pio, 0), irqHandler);
  }
  gpio_set_outover(Pins->step, Pins->stepState ? GPIO_OVERRIDE_LOW : GPIO_OVERRIDE_HIGH);
  gpio_set_function(Pins->step, GPIO_FUNC_SIO);
  gpio_put(Pins->step, !Pins->stepState);
  gpio_set_inover(Pins->step, GPIO_OVERRIDE_NORMAL);
  gpio_set_outover(Pins->step, GPIO_OVERRIDE_NORMAL);
  pio = nullptr; pulseSm = countSm = -1;
}

bool StepDirPioMotor::init() {
  if (ready) return true;
  if (!Motor::init()) return false;
  // PIO requires a native STEP GPIO. Nonconsecutive axis numbers are supported.
  if (axisNumber < 1 || axisNumber > 9 || axes[axisNumber - 1] ||
      Pins->step < 0 || Pins->step >= 32 || (uint)Pins->step >= NUM_BANK0_GPIOS || Pins->dir == OFF || Pins->dir == Pins->step) {
    DLF("ERR: PIO, invalid axis or STEP/DIR pins"); return false;
  }
  initCore = get_core_num();
  for (auto other : axes) {
    if (!other) continue;
    if (other->initCore != initCore) { DLF("ERR: PIO, motors require the same core"); return false; }
    if (other->Pins->step == Pins->step) { DLF("ERR: PIO, STEP pin already in use"); return false; }
  }
  pinModeEx2(Pins->dir, OUTPUT, normalizedReverse ? HIGH : LOW);
  pinModeEx2(Pins->step, OUTPUT, !Pins->stepState);
  if (Pins->enable != OFF && Pins->enable != SHARED) pinModeEx2(Pins->enable, OUTPUT, !Pins->enabledState);
  if (!driver->init()) return false;
  if (!claimResources()) { DLF("ERR: PIO, no free state machines or instruction memory"); return false; }

  // Force inactive while handing the pin from SIO to PIO. Normalize active-low
  // STEP at the GPIO overrides so both PIO programs always see logical active=1.
  gpio_set_outover(Pins->step, Pins->stepState ? GPIO_OVERRIDE_LOW : GPIO_OVERRIDE_HIGH);
  pio_gpio_init(pio, Pins->step);
  gpio_set_input_enabled(Pins->step, true);
  gpio_set_inover(Pins->step, Pins->stepState ? GPIO_OVERRIDE_NORMAL : GPIO_OVERRIDE_INVERT);
  pio_sm_config pulseConfig = onstep_step_dir_program_get_default_config(pulseOffset);
  sm_config_set_set_pins(&pulseConfig, Pins->step, 1);
  const float divider = (float)clock_get_hz(clk_sys)/8000000.0F;
  sm_config_set_clkdiv(&pulseConfig, divider);
  // Use the quantized hardware divider when calculating physical pulse timing.
  pioHz = (double)clock_get_hz(clk_sys)*256.0/lroundf(divider*256.0F);
  highTicks = (uint32_t)ceil(driver->getPulseWidth()*pioHz/1000000000.0);
  if (highTicks < 4) highTicks = 4;
  if (pio_sm_init(pio, pulseSm, pulseOffset, &pulseConfig) != 0) {
    DLF("ERR: PIO, pulse state machine initialization failed");
    releaseResources(); return false;
  }
  pio_sm_set_consecutive_pindirs(pio, pulseSm, Pins->step, 1, true);
  pio_sm_exec(pio, pulseSm, pio_encode_set(pio_pins, 0));
  gpio_set_outover(Pins->step, Pins->stepState ? GPIO_OVERRIDE_NORMAL : GPIO_OVERRIDE_INVERT);

  pio_sm_config countConfig = onstep_step_count_program_get_default_config(countOffset);
  sm_config_set_jmp_pin(&countConfig, Pins->step);
  if (pio_sm_init(pio, countSm, countOffset, &countConfig) != 0) {
    DLF("ERR: PIO, counter state machine initialization failed");
    releaseResources(); return false;
  }
  pio_sm_exec(pio, countSm, pio_encode_set(pio_x, 0));
  pio_sm_set_enabled(pio, countSm, true);

  axes[axisNumber - 1] = this;
  taskHandle = tasks.add(1, 0, true, 0, serviceCallbacks[axisNumber - 1], serviceNames[axisNumber - 1]);
  if (!taskHandle) { axes[axisNumber - 1] = nullptr; releaseResources(); return false; }
  instances[pio_get_index(pio)][pulseSm] = this;
  pio_interrupt_clear(pio, pulseSm);
  pio_set_irq0_source_enabled(pio, (pio_interrupt_source_t)(pis_interrupt0 + pulseSm), true);
  irq_set_enabled(pio_get_irq_num(pio, 0), true);
  ready = true;
  return true;
}

void StepDirPioMotor::synchronizePosition() {
  if (!pio || refreshing) return;
  uint32_t saved = save_and_disable_interrupts();
  refreshing = true;
  // The counter publishes continuously without stalling. Discard the FIFO's
  // existing entries and take one fresh sample; the counter never stops sampling.
  uint samples = pio_sm_get_rx_fifo_level(pio, countSm) + 1;
  uint32_t counter = lastCounter;
  while (samples--) counter = pio_sm_get_blocking(pio, countSm);
  const uint32_t pulses = lastCounter - counter;  // unsigned wrap is intentional
  lastCounter = counter;
  if (pulses > pendingPulses) {
    // An unexpected edge must not silently become an invented position.
    latchFault();
  } else if (pulses) {
    pendingPulses -= pulses;
    const long movement = (long)pulses*pulseSize;
    const int electricalDirection = (pulseDirection < 0) != (reversed != normalizedReverse) ? -1 : 1;
    electricalSteps += (uint32_t)(electricalDirection*movement);
    if (backlashSegment) {
      backlashSteps = (uint16_t)((long)backlashSteps + pulseDirection*movement);
      inBacklash = pulseDirection > 0 ? backlashSteps < backlashAmountSteps : backlashSteps > 0;
    } else {
      motorSteps += pulseDirection*movement;
      if (sync) targetSteps += pulseDirection*movement;
    }
    nextPulseSubMicros += (uint64_t)pulses*periodSubMicros;
  }
  refreshing = false;
  restore_interrupts(saved);
}

void StepDirPioMotor::stopGenerator() {
  if (!pio) return;
  uint32_t saved = save_and_disable_interrupts();
  const uint32_t pulseGuardUs = (uint32_t)ceil(highTicks*1000000.0/pioHz);
  // Halt first: waiting for LOW before disabling would race the next active edge.
  // If halted HIGH, hold it for a full pulse width before forcing inactive.
  pio_sm_set_enabled(pio, pulseSm, false);
  if (gpio_get(Pins->step)) busy_wait_us_32(pulseGuardUs);
  pio_sm_exec(pio, pulseSm, pio_encode_set(pio_pins, 0));
  pio_sm_clear_fifos(pio, pulseSm);
  pio_sm_restart(pio, pulseSm);
  pio_sm_exec(pio, pulseSm, pio_encode_jmp(pulseOffset));
  pio_interrupt_clear(pio, pulseSm);
  // Preserve minimum inactive time before any restart, and let the independent
  // edge counter observe the final edge.
  busy_wait_us_32(pulseGuardUs);
  synchronizePosition();
  pendingPulses = 0; queuedPulses = 0;
  // Queued timing corrections describe discarded work, not the next segment.
  frameError = 0;
  running = false;
  restore_interrupts(saved);
}

void StepDirPioMotor::latchFault() {
  faulted = true;
  enabled = false;
  requestedFrequency = 0;
  stopGenerator();
  // Publish a stopped motion state after the final edges have been accounted.
  // Otherwise Axis can stay in its backlash branch and never finish fault abort.
  inBacklash = false;
  step = 0;
  periodSubMicros = 0;
  // Hardware ENABLE is left holding: UART/SPI writes do not belong in a PIO IRQ.
  // An explicit enable(false) still drains and releases it through the normal API.
}

void StepDirPioMotor::beginCoordinateChange() {
  if (changeDepth++ == 0) stopGenerator();
}

void StepDirPioMotor::endCoordinateChange() {
  if (changeDepth && --changeDepth == 0) {
    lastCommandMicros = time_us_32();
    service();
  }
}

void StepDirPioMotor::setHardwareEnable(bool state) {
  const bool physical = state && !driverEnableInhibited;
  if (Pins->enable != OFF && Pins->enable != SHARED) { digitalWriteEx(Pins->enable, physical ? Pins->enabledState : !Pins->enabledState); }
  else if (!driver->enable(physical)) enabled = false;
}

void StepDirPioMotor::enable(bool state) {
  // Fault handling can clear the logical state before hardware ENABLE is released.
  // Always honor an explicit disable, including its FIFO drain and hardware write.
  if (!ready || (state && state == enabled)) return;
  beginCoordinateChange();
  enabled = state && !faulted;
  requestedFrequency = 0; periodSubMicros = 0; step = 0; inBacklash = false;
  changeMicrosteps(1);
  setHardwareEnable(enabled);
  if (!enabled && driver->hasStallDetect()) driver->stallDetectReset();
  endCoordinateChange();
}

void StepDirPioMotor::setReverse(bool state) {
  if (!ready) return;
  beginCoordinateChange();
  Motor::setReverse(state);
  digitalWriteEx(Pins->dir, (pulseDirection < 0) != (reversed != normalizedReverse) ? HIGH : LOW);
  endCoordinateChange();
}

void StepDirPioMotor::setSynchronized(bool state) {
  beginCoordinateChange();
  sync = state;
  if (state) targetSteps = motorSteps;
  // A new motion mode must receive a fresh rate from Axis before emitting steps.
  requestedFrequency = 0; step = 0; inBacklash = false;
  endCoordinateChange();
}

void StepDirPioMotor::setFrequencySteps(float frequency) {
  if (!ready) return;
  lastCommandMicros = time_us_32();
  if (!isfinite(frequency)) frequency = 0;
  // Axis sends zero while backlash is being taken up. Finish that finite segment
  // at the configured backlash rate; disable/sync changes still stop it explicitly.
  if (inBacklash && frequency == 0 && requestedFrequency != 0) { service(); return; }
  if (frequency != requestedFrequency) {
    beginCoordinateChange();
    requestedFrequency = frequency;
    endCoordinateChange();
  } else service();
}

float StepDirPioMotor::getFrequencySteps() {
  const uint32_t saved = save_and_disable_interrupts();
  const bool active = ready && enabled && !faulted && running && requestedFrequency != 0;
  const uint64_t period = periodSubMicros;
  const int size = pulseSize;
  restore_interrupts(saved);
  return active && period ? (float)(16000000.0*size/period) : 0;
}

uint64_t StepDirPioMotor::minimumPeriodSubMicros() const {
  // Round upward to the time unit used by the engine so the limit never shortens
  // either driver timing minimum when the clock divider is quantized.
  return (uint64_t)ceil((2.0*highTicks + headerTicks)*16000000.0/pioHz);
}

float StepDirPioMotor::getFrequencyStepsMax() {
  if (!ready) return 0;
  int ratio = driver->modeSwitchAllowed || driver->modeSwitchFastAllowed ? driver->getMicrostepRatio() : 1;
  if (ratio < 1) ratio = 1;
  return (float)(16000000.0*ratio/minimumPeriodSubMicros());
}

void StepDirPioMotor::changeMicrosteps(int size) {
  if (size == pulseSize) return;
  changingMode = true;
  stopGenerator();
  if (size == 1) { driver->modeMicrostepTracking(); pulseSize = 1; }
  else pulseSize = driver->modeMicrostepSlewing();
  if (pulseSize < 1) { pulseSize = 1; latchFault(); }
  lastCommandMicros = time_us_32();
  changingMode = false;
}

void StepDirPioMotor::service() {
  if (!ready || changeDepth || changingMode) return;
  if (get_core_num() != initCore) { latchFault(); return; }
  synchronizePosition();
  // A drained block must have no uncounted edges remaining.
  if (running && !queuedPulses && pendingPulses &&
      pio_sm_is_tx_fifo_empty(pio, pulseSm) && pio_sm_get_pc(pio, pulseSm) == pulseOffset) {
    synchronizePosition();
    if (pendingPulses) latchFault();
  }
  if (!enabled || faulted || requestedFrequency == 0) {
    if (running) stopGenerator();
    step = 0; return;
  }
  // Never perform UART/SPI driver changes from the PIO IRQ. This task runs on
  // the normal OnTask core and changes mode only after a finite segment drains.
  if (pendingPulses == 0) {
    const int direction = sync ? (requestedFrequency > 0 ? 1 : -1) : (targetSteps > motorSteps ? 1 : targetSteps < motorSteps ? -1 : 0);
    if (!direction) { if (running) stopGenerator(); step = 0; return; }
    const bool backlash = direction > 0 ? backlashSteps < backlashAmountSteps : backlashSteps > 0;
    int ratio = driver->modeSwitchAllowed || driver->modeSwitchFastAllowed ? driver->getMicrostepRatio() : 1;
    if (ratio < 1) ratio = 1;
    int wantedSize = !backlash && fabsf(requestedFrequency) > backlashFrequency*2 ? ratio : 1;
    if (wantedSize > 1 && electricalSteps % wantedSize != 0) wantedSize = 1;
    if (!sync && labs(targetSteps - motorSteps) < wantedSize) wantedSize = 1;
    if (direction != pulseDirection || backlash != backlashSegment || wantedSize != pulseSize) {
      stopGenerator();
      if (faulted) return;
      changeMicrosteps(wantedSize);
      if (faulted) return;
      pulseDirection = direction; backlashSegment = backlash;
      digitalWriteEx(Pins->dir, (direction < 0) != (reversed != normalizedReverse) ? HIGH : LOW);
      // STEP setup time after DIR; driver pulse width is a conservative minimum.
      busy_wait_us_32((uint32_t)ceil(highTicks*1000000.0/pioHz));
    }
    inBacklash = backlash;
    step = direction;
  }
  uint32_t saved = save_and_disable_interrupts();
  refill();
  restore_interrupts(saved);
}

void StepDirPioMotor::refill() {
  if (!ready || !enabled || faulted || changeDepth || changingMode || requestedFrequency == 0 || pulseDirection == 0) return;
  // A stalled main controller must not leave an IRQ continually extending motion.
  if ((uint32_t)(time_us_32() - lastCommandMicros) > 100000UL) {
    latchFault();
    return;
  }
  if (queuedPulses || !pio_sm_is_tx_fifo_empty(pio, pulseSm)) return;  // one queued header, no unbounded backlog
  synchronizePosition();
  if (faulted) return;
  const double frequency = backlashSegment ? backlashFrequency : fabsf(requestedFrequency);
  if (!(frequency > 0)) return;
  unsigned long ratioSubMicros = _task_ppsAverageSubMicros;
  const double period = 1000000.0*pulseSize/frequency*((double)ratioSubMicros/16000000.0);
  if (!isfinite(period) || period > 130000000.0) return;
  // Include the header cost in the rate limit; guarantee inactive time >= active time.
  const uint64_t newPeriod = (uint64_t)llround(fmax(period*16.0, (double)minimumPeriodSubMicros()));
  if (newPeriod != periodSubMicros && pendingPulses == 0) {
    uint64_t now = time_us_64()*16;
    uint64_t remaining = nextPulseSubMicros > now ? nextPulseSubMicros - now : 0;
    // Block rounding can put the nominal deadline more than one old period
    // ahead of the hardware. Do not magnify that error into a multi-period pause.
    if (periodSubMicros && remaining > periodSubMicros) remaining = periodSubMicros;
    if (!periodSubMicros) nextPulseSubMicros = now + newPeriod;
    else if (remaining == 0) nextPulseSubMicros = now;
    else nextPulseSubMicros = now + (uint64_t)((double)remaining*newPeriod/periodSubMicros);
  }
  periodSubMicros = newPeriod;
  uint32_t budget = UINT32_MAX;
  if (backlashSegment) budget = pulseDirection > 0 ? backlashAmountSteps - backlashSteps : backlashSteps;
  else if (!sync) {
    const long distance = targetSteps - motorSteps;
    if ((distance > 0 ? 1 : distance < 0 ? -1 : 0) != pulseDirection) return;
    budget = (uint32_t)(labs(distance)/pulseSize);
  }
  // Land on the driver's larger-microstep grid before switching to slew mode.
  const int ratio = driver->getMicrostepRatio();
  if (!backlashSegment && pulseSize == 1 && ratio > 1 &&
      (driver->modeSwitchAllowed || driver->modeSwitchFastAllowed) && frequency > backlashFrequency*2) {
    uint32_t remainder = electricalSteps % ratio;
    const int electricalDirection = (pulseDirection < 0) != (reversed != normalizedReverse) ? -1 : 1;
    uint32_t align = electricalDirection > 0 ? (ratio - remainder) % ratio : remainder;
    if (!align && pendingPulses == 0 && (sync || labs(targetSteps - motorSteps) >= ratio)) return;
    if (align && align < budget) budget = align;
  }
  if (budget <= pendingPulses) return;
  uint32_t count = (uint32_t)ceil(16000000.0/periodSubMicros*frameSeconds);
  if (count < 1) count = 1;
  if (count > budget - pendingPulses) count = budget - pendingPulses;
  // Compensate the nine extra header cycles at each block boundary. Carry the
  // rounding remainder across blocks so long-term tracking retains PPS accuracy.
  const double idealTicks = periodSubMicros*pioHz/16000000.0*count - headerTicks + frameError;
  // A short final block can inherit a negative correction from a much larger
  // block. Bound the signed result before converting it to an unsigned delay.
  const int64_t roundedTicks = llround(idealTicks/count);
  const uint64_t ticks = roundedTicks < (int64_t)2*highTicks ? (uint64_t)2*highTicks : (uint64_t)roundedTicks;
  frameError = idealTicks - (double)ticks*count;
  #if STEP_WAVE_FORM == SQUARE
    // Both edges run in PIO: approximately equal active/inactive times without
    // doubling CPU interrupts. The period clamp preserves the driver minimum.
    const uint32_t pulseHighTicks = (uint32_t)(ticks/2);
  #else
    const uint32_t pulseHighTicks = highTicks;
  #endif
  const uint32_t lowDelay = (uint32_t)(ticks - pulseHighTicks - 4);
  uint32_t lead = 0;
  if (!running) {
    uint64_t now = time_us_64()*16;
    // Resume one overdue edge promptly and rebase its phase. Do not discard a
    // whole period at a coordinate update, or replay a backlog of missed edges.
    if (nextPulseSubMicros <= now) nextPulseSubMicros = now;
    uint64_t ticksToPulse = (uint64_t)ceil((nextPulseSubMicros - now)*pioHz/16000000.0);
    if (ticksToPulse > headerTicks) lead = (uint32_t)(ticksToPulse - headerTicks);
  }
  // Reserve before writing: the PIO may start as soon as the fourth word arrives.
  pendingPulses += count;
  queuedPulses = count;
  pio_sm_put(pio, pulseSm, count - 1);
  pio_sm_put(pio, pulseSm, lead);
  pio_sm_put(pio, pulseSm, pulseHighTicks - 3);
  pio_sm_put(pio, pulseSm, lowDelay);
  if (!running) {
    running = true;
    pio_sm_set_enabled(pio, pulseSm, true);
  }
}

void StepDirPioMotor::irqHandler() {
  for (uint block = 0; block < NUM_PIOS; block++) for (uint sm = 0; sm < 4; sm++) {
    StepDirPioMotor *motor = instances[block][sm];
    if (motor && pio_interrupt_get(motor->pio, sm)) {
      pio_interrupt_clear(motor->pio, sm);
      motor->synchronizePosition();
      // All edges of the preceding block must have been observed by now.
      if (motor->pendingPulses > motor->queuedPulses) {
        motor->latchFault();
      } else {
        motor->queuedPulses = 0;
        motor->refill();
      }
    }
  }
}

void StepDirPioMotor::poll() { lastCommandMicros = time_us_32(); service(); }

void StepDirPioMotor::setSlewing(bool state) {
  if (!ready) return;
  if (state) driver->modeDecaySlewing(); else driver->modeDecayTracking();
}

DriverStatus StepDirPioMotor::getDriverStatus() {
  if (!ready) return errorStatus;
  driver->updateStatus();
  DriverStatus status = driver->getStatus();
  status.fault |= faulted;
  return status;
}

bool StepDirPioMotor::isStalled(double position) {
  return ready && enabled && !driverEnableInhibited && driver->hasStallDetect() && driver->isStalled(step < 0 ? -getFrequencySteps() : getFrequencySteps(), position);
}

void StepDirPioMotor::calibrateDriver() {
  if (!ready || driverEnableInhibited || running) return;
  setHardwareEnable(true); driver->calibrateDriver(); setHardwareEnable(enabled);
}

const char* StepDirPioMotor::name() {
  strcpy(nameStr, "Step/Dir PIO, "); strcat(nameStr, driver->name()); return nameStr;
}

#endif
