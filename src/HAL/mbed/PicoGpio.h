// Arduino-Pico's native GPIO API uses PinMode/PinStatus enums. Shared drivers
// also pass modes and output levels held in integer configuration fields.
#pragma once

#include <Arduino.h>

// Newer cores supply integer overloads in namespace arduino. Import them so
// shared drivers' explicitly qualified ::pinMode/::digitalWrite calls work too.
#ifdef __COMPAT_H__
using arduino::pinMode;
using arduino::digitalWrite;
#else
inline void pinMode(pin_size_t pin, int mode) {
  ::pinMode(pin, static_cast<PinMode>(mode));
}

inline void digitalWrite(pin_size_t pin, int value) {
  ::digitalWrite(pin, value ? HIGH : LOW);
}
#endif
