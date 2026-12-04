#pragma once

// Initialize an output with a known level: preload the latch before changing
// direction, then reassert it for cores that ignore writes to input pins.
// Uses the existing Ex routing (native/DAC/external GPIO, OFF/SHARED ignored).
// Arguments are evaluated once. Keep ordinary pinModeEx() for input setup.
#define pinModeEx2(pin, mode, state) do {                  \
  const auto _pmex2_pin = (pin);                           \
  const int _pmex2_mode = (mode);                          \
  const int _pmex2_state = (state);                        \
  digitalWriteEx(_pmex2_pin, _pmex2_state);                \
  pinModeEx(_pmex2_pin, _pmex2_mode);                      \
  digitalWriteEx(_pmex2_pin, _pmex2_state);                \
} while (0)
