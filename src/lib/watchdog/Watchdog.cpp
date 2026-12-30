// -----------------------------------------------------------------------------------------------------------------------------
// General purpose "virtual" watchdog
#include "Watchdog.h"

#if defined(WATCHDOG) && WATCHDOG != OFF || true

#ifndef __AVR_ATmega2560__
  #include "../tasks/OnTask.h"
  void watchdogWrapper() { watchdog.poll(); }
#else
  void (*mega2560restart) (void) = 0;
  #include <avr/wdt.h>
#endif

void Watchdog::enable(int seconds) {
  #ifndef __AVR_ATmega2560__
    if (seconds <= 0 || (uint32_t)seconds > UINT32_MAX / 10UL) return;

    if (!monitorHandle) {
      VF("MSG: Watchdog, start monitor task (100ms rate priority 0)... ");
      monitorHandle = tasks.add(100, 0, true, 0, watchdogWrapper, "wdog");

      if (monitorHandle) {
        VLF("success"); 
        if (!tasks.requestHardwareTimer(monitorHandle, 0)) { DLF("WRN: Watchdog, hardware timer unavailable; using software"); }
      } else {
        VLF("FAILED!"); DLF("ERR: Watchdog, monitor task failed");
        return;
      }
    }
    // Re-arm atomically against the monitor ISR, including after disable().
    noInterrupts();
    timeoutTicks = (uint32_t)seconds * 10UL;
    count = 0;
    enabled = true;
    interrupts();
  #else
    if (seconds == 1) wdt_enable(WDTO_1S); else
    if (seconds == 2) wdt_enable(WDTO_2S); else
    if (seconds == 4) wdt_enable(WDTO_4S); else
    if (seconds == 8) wdt_enable(WDTO_8S); else return;
    enabled = true;
  #endif
}

void Watchdog::disable() {
  #ifndef __AVR_ATmega2560__
    enabled = false;
  #else
    wdt_disable();
  #endif
}

void Watchdog::reset() {
  #ifndef __AVR_ATmega2560__
    noInterrupts();
    count = 0;
    interrupts();
  #else
    wdt_reset();
  #endif
}

void Watchdog::poll() {
  #ifndef __AVR_ATmega2560__
    if (!enabled) return;
    if (++count >= timeoutTicks) { HAL_RESET(); }
  #endif
}

Watchdog watchdog;

#endif
