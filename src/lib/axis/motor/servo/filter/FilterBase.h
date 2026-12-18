// -----------------------------------------------------------------------------------
// servo filter
#pragma once

#include "../../../../../Common.h"

#ifndef AXIS1_SERVO_FLTR
  #define AXIS1_SERVO_FLTR OFF
#endif
#ifndef AXIS2_SERVO_FLTR
  #define AXIS2_SERVO_FLTR OFF
#endif
#ifndef AXIS3_SERVO_FLTR
  #define AXIS3_SERVO_FLTR OFF
#endif
#ifndef AXIS4_SERVO_FLTR
  #define AXIS4_SERVO_FLTR OFF
#endif
#ifndef AXIS5_SERVO_FLTR
  #define AXIS5_SERVO_FLTR OFF
#endif
#ifndef AXIS6_SERVO_FLTR
  #define AXIS6_SERVO_FLTR OFF
#endif
#ifndef AXIS7_SERVO_FLTR
  #define AXIS7_SERVO_FLTR OFF
#endif
#ifndef AXIS8_SERVO_FLTR
  #define AXIS8_SERVO_FLTR OFF
#endif
#ifndef AXIS9_SERVO_FLTR
  #define AXIS9_SERVO_FLTR OFF
#endif

// Optional per-axis tuning. A window of one avoids adding smoothing lag until tuned.
#ifndef AXIS1_SERVO_FLTR_WSIZE
  #define AXIS1_SERVO_FLTR_WSIZE 1
#endif
#ifndef AXIS1_SERVO_FLTR_MEAS_U
  #define AXIS1_SERVO_FLTR_MEAS_U 2.0F
#endif
#ifndef AXIS1_SERVO_FLTR_VARIANCE
  #define AXIS1_SERVO_FLTR_VARIANCE 0.01F
#endif
#ifndef AXIS2_SERVO_FLTR_WSIZE
  #define AXIS2_SERVO_FLTR_WSIZE 1
#endif
#ifndef AXIS2_SERVO_FLTR_MEAS_U
  #define AXIS2_SERVO_FLTR_MEAS_U 2.0F
#endif
#ifndef AXIS2_SERVO_FLTR_VARIANCE
  #define AXIS2_SERVO_FLTR_VARIANCE 0.01F
#endif
#ifndef AXIS3_SERVO_FLTR_WSIZE
  #define AXIS3_SERVO_FLTR_WSIZE 1
#endif
#ifndef AXIS3_SERVO_FLTR_MEAS_U
  #define AXIS3_SERVO_FLTR_MEAS_U 2.0F
#endif
#ifndef AXIS3_SERVO_FLTR_VARIANCE
  #define AXIS3_SERVO_FLTR_VARIANCE 0.01F
#endif
#ifndef AXIS4_SERVO_FLTR_WSIZE
  #define AXIS4_SERVO_FLTR_WSIZE 1
#endif
#ifndef AXIS4_SERVO_FLTR_MEAS_U
  #define AXIS4_SERVO_FLTR_MEAS_U 2.0F
#endif
#ifndef AXIS4_SERVO_FLTR_VARIANCE
  #define AXIS4_SERVO_FLTR_VARIANCE 0.01F
#endif
#ifndef AXIS5_SERVO_FLTR_WSIZE
  #define AXIS5_SERVO_FLTR_WSIZE 1
#endif
#ifndef AXIS5_SERVO_FLTR_MEAS_U
  #define AXIS5_SERVO_FLTR_MEAS_U 2.0F
#endif
#ifndef AXIS5_SERVO_FLTR_VARIANCE
  #define AXIS5_SERVO_FLTR_VARIANCE 0.01F
#endif
#ifndef AXIS6_SERVO_FLTR_WSIZE
  #define AXIS6_SERVO_FLTR_WSIZE 1
#endif
#ifndef AXIS6_SERVO_FLTR_MEAS_U
  #define AXIS6_SERVO_FLTR_MEAS_U 2.0F
#endif
#ifndef AXIS6_SERVO_FLTR_VARIANCE
  #define AXIS6_SERVO_FLTR_VARIANCE 0.01F
#endif
#ifndef AXIS7_SERVO_FLTR_WSIZE
  #define AXIS7_SERVO_FLTR_WSIZE 1
#endif
#ifndef AXIS7_SERVO_FLTR_MEAS_U
  #define AXIS7_SERVO_FLTR_MEAS_U 2.0F
#endif
#ifndef AXIS7_SERVO_FLTR_VARIANCE
  #define AXIS7_SERVO_FLTR_VARIANCE 0.01F
#endif
#ifndef AXIS8_SERVO_FLTR_WSIZE
  #define AXIS8_SERVO_FLTR_WSIZE 1
#endif
#ifndef AXIS8_SERVO_FLTR_MEAS_U
  #define AXIS8_SERVO_FLTR_MEAS_U 2.0F
#endif
#ifndef AXIS8_SERVO_FLTR_VARIANCE
  #define AXIS8_SERVO_FLTR_VARIANCE 0.01F
#endif
#ifndef AXIS9_SERVO_FLTR_WSIZE
  #define AXIS9_SERVO_FLTR_WSIZE 1
#endif
#ifndef AXIS9_SERVO_FLTR_MEAS_U
  #define AXIS9_SERVO_FLTR_MEAS_U 2.0F
#endif
#ifndef AXIS9_SERVO_FLTR_VARIANCE
  #define AXIS9_SERVO_FLTR_VARIANCE 0.01F
#endif

class Filter {
  public:
    // Discard history when the feedback coordinate frame changes.
    virtual void reset() {}
    virtual long update(long encoderCounts, long motorCounts, bool isTracking) { UNUSED(motorCounts); UNUSED(isTracking); return encoderCounts; }

  private:
    bool initialized = false;
};
