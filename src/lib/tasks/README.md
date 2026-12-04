# OnTask hardware timers on Pico

With Earle Philhower's Arduino-Pico core, RP2040 uses free hardware alarms on
its single timer. The core normally reserves one of the four alarms, leaving
three for OnTask. Other libraries can reduce that number. RP2350 continues to
use its separate TIMER1 backend. Arduino Mbed builds use the software scheduler.

`TASKS_HWTIMERS` enables up to four logical timer channels. A repeating task at
software priority zero can request one with `tasks.requestHardwareTimer(handle)`.
The call returns false if no enabled channel or physical alarm is available;
the task then continues through the software scheduler. Removing the task
releases its alarm. No PWM peripheral or free-running timer counter is changed.

Periods use OnTask's 1/16 us units, with a 1 us minimum and the normal hardware
timer range of about 134 seconds. Fractional intervals alternate between whole
microseconds to preserve the average rate. Late callbacks skip missed pulses
instead of issuing a burst. Setting the period to zero suppresses callbacks;
an internal 1 ms alarm checks for a new period.

Initialize, change and remove hardware timer tasks on the same core that runs
OnTask. Callbacks run in interrupt context and must be short and nonblocking.
Flash erase/program and other code that masks interrupts can still delay them;
validate the required step rate under the application's normal load.

The timer and IRQ APIs are bundled with Arduino-Pico's Pico SDK:
https://github.com/earlephilhower/arduino-pico/tree/master/pico-sdk/src/rp2_common/hardware_timer
