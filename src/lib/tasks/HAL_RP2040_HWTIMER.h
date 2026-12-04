//--------------------------------------------------------------------------------------------------
// RP2040 hardware timers (Earle Philhower Arduino-Pico / Pico SDK)
//
// Claim only unused alarms on the shared timer. The core normally owns one, leaving three.
// Each alarm has its own IRQ. Do not change the timer's clock source or free-running counter.
// Initialize, update and release these timers on the same core that runs OnTask.
// SDK timer/IRQ support is bundled with the core:
// https://github.com/earlephilhower/arduino-pico/tree/master/pico-sdk/src/rp2_common/hardware_timer

#include <hardware/timer.h>
#include <hardware/irq.h>
#include <hardware/sync.h>

#define TIMER_RATE_MHZ 1L
#define TIMER_RATE_16MHZ_TICKS 16L

#if defined(TASKS_HWTIMER1_ENABLE) || defined(TASKS_HWTIMER2_ENABLE) || defined(TASKS_HWTIMER3_ENABLE) || defined(TASKS_HWTIMER4_ENABLE)
  struct Rp2040TaskTimer {
    volatile uint32_t period = 0;  // OnTask units: 1/16 us; zero disables callbacks
    uint32_t deadline = 0;
    uint32_t revision = 0;        // explicit rearm during a callback replaces its next deadline
    uint8_t fraction = 0;
    int8_t alarm = -1;
  };
  static Rp2040TaskTimer rp2040TaskTimers[4];

  void HAL_HWTIMER_PREPARE_PERIOD(uint8_t num, unsigned long period) {
    if (num < 1 || num > 4) return;
    // Match the other timer backends' range (about 134 seconds).
    if (period > 2144000000UL) period = 0;
    if (period != 0 && period < 16) period = 16;
    uint32_t saved = save_and_disable_interrupts();
    rp2040TaskTimers[num - 1].period = period;
    restore_interrupts(saved);
  }

  static void rp2040TimerArm(Rp2040TaskTimer &timer, bool restart) {
    uint32_t saved = save_and_disable_interrupts();
    if (timer.alarm >= 0) {
      uint32_t now = time_us_32();
      if (restart) {
        timer.revision++;
        // Discard any pending event from the old period before replacing its deadline.
        uint32_t mask = 1u << timer.alarm;
        timer_hw->armed = mask;
        timer_hw->intr = mask;
        hw_clear_bits(&timer_hw->intf, mask);
        irq_clear((TIMER_IRQ_0 + timer.alarm));
        timer.deadline = now;
        timer.fraction = 0;
      }
      uint32_t period = timer.period;
      // Keep a stopped task ticking at 1ms so it can adopt a new period.
      uint32_t interval = period ? period >> 4 : 1000;
      timer.fraction += period & 15;
      interval += timer.fraction >> 4;
      timer.fraction &= 15;
      timer.deadline += interval;
      // Preserve cadence when on time; skip missed pulses instead of issuing a burst.
      if ((int32_t)(timer.deadline - now) <= 0) timer.deadline = now + interval;
      timer_hw->alarm[timer.alarm] = timer.deadline;
      // A target can pass while programming it. Force an IRQ instead of waiting for a 32-bit wrap.
      if ((int32_t)(timer.deadline - time_us_32()) <= 0) {
        hw_set_bits(&timer_hw->intf, 1u << timer.alarm);
      }
    }
    restore_interrupts(saved);
  }

  static bool rp2040TimerInit(uint8_t num, uint8_t priority, irq_handler_t wrapper) {
    Rp2040TaskTimer &timer = rp2040TaskTimers[num - 1];
    if (timer.alarm >= 0) return false;
    int alarm = hardware_alarm_claim_unused(false);
    if (alarm < 0) return false;  // Leave alarms reserved by other libraries alone.
    uint32_t saved = save_and_disable_interrupts();
    timer.alarm = (int8_t)alarm;
    uint32_t mask = 1u << alarm;
    uint irq = (TIMER_IRQ_0 + alarm);
    hw_clear_bits(&timer_hw->inte, mask);
    timer_hw->armed = mask;
    timer_hw->intr = mask;
    hw_clear_bits(&timer_hw->intf, mask);
    irq_clear(irq);
    irq_set_exclusive_handler(irq, wrapper);
    irq_set_priority(irq, priority);
    hw_set_bits(&timer_hw->inte, mask);
    rp2040TimerArm(timer, true);
    irq_set_enabled(irq, true);
    restore_interrupts(saved);
    return true;
  }

  static void rp2040TimerDone(uint8_t num, irq_handler_t wrapper) {
    Rp2040TaskTimer &timer = rp2040TaskTimers[num - 1];
    uint32_t saved = save_and_disable_interrupts();
    if (timer.alarm >= 0) {
      uint alarm = timer.alarm;
      uint32_t mask = 1u << alarm;
      uint irq = (TIMER_IRQ_0 + alarm);
      irq_set_enabled(irq, false);
      hw_clear_bits(&timer_hw->inte, mask);
      timer_hw->armed = mask;
      timer_hw->intr = mask;
      hw_clear_bits(&timer_hw->intf, mask);
      irq_clear(irq);
      irq_remove_handler(irq, wrapper);
      timer.alarm = -1;
      hardware_alarm_unclaim(alarm);
    }
    restore_interrupts(saved);
  }

  static void rp2040TimerRun(uint8_t num, void (*callback)()) {
    Rp2040TaskTimer &timer = rp2040TaskTimers[num - 1];
    if (timer.alarm < 0) return;
    uint32_t mask = 1u << timer.alarm;
    timer_hw->intr = mask;
    hw_clear_bits(&timer_hw->intf, mask);
    uint32_t revision = timer.revision;
    if (timer.period && callback) callback();
    // A callback can stop/remove the task or explicitly restart it at a new rate.
    if (timer.revision == revision) rp2040TimerArm(timer, false);
  }
#else
  void HAL_HWTIMER_PREPARE_PERIOD(uint8_t num, unsigned long period) { (void)(num); (void)(period); }
#endif

#ifdef TASKS_HWTIMER1_ENABLE
  void (*HAL_HWTIMER1_FUN)() = NULL;
  void HAL_HWTIMER1_WRAPPER();
  bool HAL_HWTIMER1_INIT(uint8_t priority) { return rp2040TimerInit(1, priority, HAL_HWTIMER1_WRAPPER); }
  void HAL_HWTIMER1_DONE() { rp2040TimerDone(1, HAL_HWTIMER1_WRAPPER); HAL_HWTIMER1_FUN = NULL; }
  #define HAL_HWTIMER1_SET_PERIOD() rp2040TimerArm(rp2040TaskTimers[0], true)
  void HAL_HWTIMER1_WRAPPER() {
    TASKS_HWTIMER1_PROFILER_PREFIX;
    rp2040TimerRun(1, HAL_HWTIMER1_FUN);
    TASKS_HWTIMER1_PROFILER_SUFFIX;
  }
#endif

#ifdef TASKS_HWTIMER2_ENABLE
  void (*HAL_HWTIMER2_FUN)() = NULL;
  void HAL_HWTIMER2_WRAPPER();
  bool HAL_HWTIMER2_INIT(uint8_t priority) { return rp2040TimerInit(2, priority, HAL_HWTIMER2_WRAPPER); }
  void HAL_HWTIMER2_DONE() { rp2040TimerDone(2, HAL_HWTIMER2_WRAPPER); HAL_HWTIMER2_FUN = NULL; }
  #define HAL_HWTIMER2_SET_PERIOD() rp2040TimerArm(rp2040TaskTimers[1], true)
  void HAL_HWTIMER2_WRAPPER() {
    TASKS_HWTIMER2_PROFILER_PREFIX;
    rp2040TimerRun(2, HAL_HWTIMER2_FUN);
    TASKS_HWTIMER2_PROFILER_SUFFIX;
  }
#endif

#ifdef TASKS_HWTIMER3_ENABLE
  void (*HAL_HWTIMER3_FUN)() = NULL;
  void HAL_HWTIMER3_WRAPPER();
  bool HAL_HWTIMER3_INIT(uint8_t priority) { return rp2040TimerInit(3, priority, HAL_HWTIMER3_WRAPPER); }
  void HAL_HWTIMER3_DONE() { rp2040TimerDone(3, HAL_HWTIMER3_WRAPPER); HAL_HWTIMER3_FUN = NULL; }
  #define HAL_HWTIMER3_SET_PERIOD() rp2040TimerArm(rp2040TaskTimers[2], true)
  void HAL_HWTIMER3_WRAPPER() {
    TASKS_HWTIMER3_PROFILER_PREFIX;
    rp2040TimerRun(3, HAL_HWTIMER3_FUN);
    TASKS_HWTIMER3_PROFILER_SUFFIX;
  }
#endif

#ifdef TASKS_HWTIMER4_ENABLE
  void (*HAL_HWTIMER4_FUN)() = NULL;
  void HAL_HWTIMER4_WRAPPER();
  bool HAL_HWTIMER4_INIT(uint8_t priority) { return rp2040TimerInit(4, priority, HAL_HWTIMER4_WRAPPER); }
  void HAL_HWTIMER4_DONE() { rp2040TimerDone(4, HAL_HWTIMER4_WRAPPER); HAL_HWTIMER4_FUN = NULL; }
  #define HAL_HWTIMER4_SET_PERIOD() rp2040TimerArm(rp2040TaskTimers[3], true)
  void HAL_HWTIMER4_WRAPPER() {
    TASKS_HWTIMER4_PROFILER_PREFIX;
    rp2040TimerRun(4, HAL_HWTIMER4_FUN);
    TASKS_HWTIMER4_PROFILER_SUFFIX;
  }
#endif
