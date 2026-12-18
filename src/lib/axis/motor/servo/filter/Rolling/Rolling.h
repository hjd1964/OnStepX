// -----------------------------------------------------------------------------------
// rolling average filter
#pragma once

#include "../FilterBase.h"

#if AXIS1_SERVO_FLTR == ROLLING || AXIS2_SERVO_FLTR == ROLLING || AXIS3_SERVO_FLTR == ROLLING || \
    AXIS4_SERVO_FLTR == ROLLING || AXIS5_SERVO_FLTR == ROLLING || AXIS6_SERVO_FLTR == ROLLING || \
    AXIS7_SERVO_FLTR == ROLLING || AXIS8_SERVO_FLTR == ROLLING || AXIS9_SERVO_FLTR == ROLLING

class RollingFilter : public Filter {
  public:
    // Nonpositive sizes use a one-sample window (no smoothing).
    RollingFilter(int size);

    void reset() override { initialized = false; fraction = 0.0F; }
    long update(long encoderCounts, long motorCounts, bool isTracking);

  private:
    bool initialized = false;
    int size;
    long long result;
    float fraction = 0.0F;
};

#endif
