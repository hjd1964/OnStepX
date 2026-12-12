# OnTask hardware timer backends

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

For task priorities, allocation, period semantics, and software fallback, see
the [OnTask contracts](README.md).

### Resource and core considerations

- AVR and STM32 timer assignments can conflict with PWM and other libraries.
  The STM32 assignments vary by part; check
  [the backend](HAL_STM32_HWTIMER.h) before sharing timers.
  STM32F401/F411 uses TIM3, TIM9, TIM4, and TIM5 for channels 1 through 4.
  TIM11 is reserved for the core's SoftwareSerial/Servo timer objects; merely
  linking SoftwareSerial constructs its timer and can replace OnTask's IRQ owner.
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

### STM32 library and PWM conflicts

The following reservations were checked against STM32duino 2.12.0. They depend
on the selected core board variant as well as the MCU. The STM32 HAL keeps
SoftwareSerial linked, including its global `HardwareTimer` object, even when
no software serial port is opened. The Arduino Servo library also constructs a
global timer when linked by the `COVER_SWITCH` feature. Two objects for the same
timer can replace each other's IRQ owner before startup completes.

For cover servos combined with SoftwareSerial users such as GPS or TMC UART,
check the core variant's `TIMER_SERVO` and `TIMER_SERIAL` assignments:

| Core variant/family | SoftwareSerial timer | Arduino Servo timer | Limitation |
| --- | --- | --- | --- |
| F401/F411 Blackpill and generic variants | TIM11 | TIM11 | Cover Servo and SoftwareSerial share a timer. |
| Generic F303/F407/F446 variants | TIM7 | TIM7 | Cover Servo and SoftwareSerial share a timer. |
| H723/H743/H750 generic and reviewed WeAct variants | TIM7 | TIM7 | Cover Servo and SoftwareSerial share a timer. |
| FYSETC S6 F446 variant | TIM7 | TIM2 | Separate reservations avoid this library conflict. |

Use separate timer reservations when combining these libraries. Any override
must apply to the library compilation too, through the core variant or build
flags; a sketch-only definition does not change a separately compiled library.
Moving GPS to a hardware UART alone does not remove SoftwareSerial's global
timer object while the HAL still links that library. OnStepX's DC/stepper servo
motor drivers are separate from the Arduino Servo library used for covers.

The deprecated FYSETC S6/S6 v2 retains OnTask channel 1 on TIM1. With the core's
FYSETC S6 PWM map, AUX1/FAN0 (PB0), AUX2/FAN1 (PB1), and AUX6/HEATER2 (PB15)
also use TIM1. Calling `analogWrite()` on these pins reconfigures the shared
timer period and can disrupt motor timing. Avoid hardware PWM on these outputs
while OnTask uses TIM1. Ordinary digital on/off switching does not claim the PWM
timer. This existing limitation is documented without changing the assignment.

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
