// -----------------------------------------------------------------------------------
// rolling average filter

#include "Rolling.h"

#if AXIS1_SERVO_FLTR == ROLLING || AXIS2_SERVO_FLTR == ROLLING || AXIS3_SERVO_FLTR == ROLLING || \
    AXIS4_SERVO_FLTR == ROLLING || AXIS5_SERVO_FLTR == ROLLING || AXIS6_SERVO_FLTR == ROLLING || \
    AXIS7_SERVO_FLTR == ROLLING || AXIS8_SERVO_FLTR == ROLLING || AXIS9_SERVO_FLTR == ROLLING

RollingFilter::RollingFilter(int size) {
  this->size = size > 0 ? size : 1;
}

long RollingFilter::update(long encoderCounts, long motorCounts, bool isTracking) {
  UNUSED(isTracking);

  const long long delta = (long long)encoderCounts - motorCounts;

  if (!initialized) {
     result = delta;
     initialized = true;
  }

  // Keep the fractional state so a persistent sub-window change is not lost.
  // Split whole and fractional counts to retain precision at large DC offsets.
  const long long distance = delta - result;
  result += distance/size;
  fraction += ((float)(distance % size) - fraction)/size;
  if (fraction >= 0.5F) { result++; fraction -= 1.0F; } else
  if (fraction <= -0.5F) { result--; fraction += 1.0F; }
  return result + motorCounts;
}

#endif
