// -----------------------------------------------------------------------------------
// kalman filter

#include "Kalman.h"

#if AXIS1_SERVO_FLTR == KALMAN || AXIS2_SERVO_FLTR == KALMAN || AXIS3_SERVO_FLTR == KALMAN || \
    AXIS4_SERVO_FLTR == KALMAN || AXIS5_SERVO_FLTR == KALMAN || AXIS6_SERVO_FLTR == KALMAN || \
    AXIS7_SERVO_FLTR == KALMAN || AXIS8_SERVO_FLTR == KALMAN || AXIS9_SERVO_FLTR == KALMAN

KalmanFilter::KalmanFilter(float measurementUncertainty, float variance) {
  this->measurementUncertainty = measurementUncertainty;
  this->variance = variance;
  kalmanFilter = new SimpleKalmanFilter(measurementUncertainty, measurementUncertainty, variance);
}

void KalmanFilter::reset() {
  initialized = false;
  if (kalmanFilter != nullptr) {
    *kalmanFilter = SimpleKalmanFilter(measurementUncertainty, measurementUncertainty, variance);
  }
}

long KalmanFilter::update(long encoderCounts, long motorCounts, bool isTracking) {
  UNUSED(isTracking);

  // Filtering is optional: an unavailable backend must preserve raw feedback.
  if (kalmanFilter == nullptr) return encoderCounts;

  const long long delta = (long long)encoderCounts - motorCounts;

  if (!initialized) {
    initialDelta = delta;
    result = delta;
    initialized = true;
  } else {
    // The library starts at zero: filter changes relative to the first offset.
    const double correction = kalmanFilter->updateEstimate(delta - initialDelta);
    // Round the fractional estimate; truncation can hide a steady one-count change.
    result = initialDelta + (long long)(correction + (correction < 0 ? -0.5 : 0.5));
  }

  return result + motorCounts;
}

#endif
