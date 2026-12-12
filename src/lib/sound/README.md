# Sound indications

[Sound](Sound.h) is available when `STATUS_BUZZER` is defined. Call `init()`
to prepare its pin, then set `enabled` before requesting `click()`, `beep()`,
or `alert()`. Their nominal durations are 50, 250, and 1000 ms respectively.

`STATUS_BUZZER ON` selects an active buzzer driven at `STATUS_BUZZER_ON_STATE`.
A priority-6 one-shot OnTask callback turns it off. A new indication replaces
the previous off task; allocation failure immediately restores inactive output.
Timely shutoff requires continued scheduler service.

A nonnegative frequency setting instead uses the core's `tone()`/`noTone()`
path for a passive transducer. Its timer/PWM resources and supported pins depend
on the core. The library does not queue sounds or synthesize arbitrary audio.

Implementation: [Sound.cpp](Sound.cpp). Check duration, polarity, and any timer
sharing on the fitted board. Application configuration and auxiliary hardware
are covered by [Auxiliary setup](../../../docs/setup/accessories.md).
