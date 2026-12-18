// -----------------------------------------------------------------------------------
// axis servo motor
#pragma once
#include "../../../../Common.h"

#ifdef SERVO_MOTOR_PRESENT

#include "../../../encoder/Encoder.h"
#include "filter/Filter.h"
#include "feedback/Feedback.h"
#include "dc/calibration/TrackingVelocity.h"

#include "dc/eE/EE.h"
#include "dc/pE/PE.h"
#include "dc/tmc/tmc2130/Tmc2130.h"
#include "dc/tmc/tmc5160/Tmc5160.h"
#include "kTech/KTech.h"
#include "tmc/tmc2209/Tmc2209.h"
#include "tmc/tmc5160/Tmc5160.h"
#include "tmc/pio/TmcPio.h"
#include "tmc/tmc2240/Tmc2240.h"
#include "tmc/tmc5160/Tmc5160Pio.h"

#ifndef SERVO_SLEW_DIRECT
  #define SERVO_SLEW_DIRECT OFF
#endif

#ifndef SERVO_SLEWING_TO_TRACKING_DELAY
  #define SERVO_SLEWING_TO_TRACKING_DELAY 3000 // in milliseconds
#endif

#ifndef SERVO_SAFETY_STALL_POWER
  #define SERVO_SAFETY_STALL_POWER 33 // in percent
#endif

#ifndef SERVO_SAFETY_RUNAWAY_DEADBAND
  #define SERVO_SAFETY_RUNAWAY_DEADBAND 2 // ignore position-error growth up to this many encoder counts per check
#endif

class ServoMotor : public Motor {
  public:
    // constructor
    ServoMotor(uint8_t axisNumber, int8_t reverse, ServoDriver *Driver, Filter *filter, Encoder *encoder, uint32_t encoderOrigin, bool encoderReverse, Feedback *feedback, ServoControl *control, bool useFastHardwareTimers = true);

    // sets up the servo motor
    bool init();

    // returns the number of parameters from the motor/driver
    uint8_t getParameterCount() { return Motor::getParameterCount() + driver->getParameterCount() + feedback->getParameterCount(); }

    // returns the specified axis parameter
    AxisParameter* getParameter(uint8_t number) {
      if (number > Motor::getParameterCount() + driver->getParameterCount()) return feedback->getParameter(number - (Motor::getParameterCount() + driver->getParameterCount())); else
      if (number > Motor::getParameterCount()) return driver->getParameter(number - Motor::getParameterCount()); else
      if (number >= 1 && number <= Motor::getParameterCount()) return Motor::getParameter(number); else
      return &invalid;
    }

    // check if parameter is valid
    bool parameterIsValid(AxisParameter* parameter, bool next = false) { if (!Motor::parameterIsValid(parameter, next)) return false; else return driver->parameterIsValid(parameter, next); }
    
    // sets reversal of axis directions
    // \param state: true reverses the direction behavior specified in settings
    void setReverse(bool state) override;

    // sets motor enable on/off (if possible)
    void enable(bool value);

    // get the associated motor driver status
    DriverStatus getDriverStatus();

    // resets motor and target angular position in steps, also zeros backlash and index 
    void resetPositionSteps(long value);

    // get instrument coordinate, in steps
    long getInstrumentCoordinateSteps();

    // set instrument coordinate, in steps
    void setInstrumentCoordinateSteps(long value);

    // distance to target in steps (+/-)
    long getTargetDistanceSteps();

    // get tracking mode steps per slewing mode step
    inline int getStepsPerStepSlewing() { return 256; }

    // sets overall maximum frequency (also allows for 10% over)
    // \param frequency: rate of motion in steps (counts) per second
    void setFrequencyMax(float frequency) {
      velocityMax = frequency;
      if (velocityMax < 1.0F) velocityMax = 1.0F;
      driver->setFrequencyMax(frequency*1.1F);
      feedback->setControlRange(frequency*1.1F);
    }

    // get movement frequency in steps per second
    float getFrequencySteps();

    // set frequency (+/-) in steps per second negative frequencies move reverse in direction (0 stops motion)
    void setFrequencySteps(float frequency);

    // set slewing state (hint that we are about to slew or are done slewing)
    void setSlewing(bool state);

    // calibrate the motor driver
    void calibrateDriver() { if (ready) driver->calibrateDriver(); }

    // get encoder count
    int32_t getEncoderCount() { if (ready) return encoder->count; else return 0; }

    // set zero of absolute encoders
    uint32_t encoderZero();

    // set origin of absolute encoders; true if the reference was accepted
    bool encoderSetOrigin(int32_t origin) override;

    bool hasAbsoluteEncoder() const override { return encoder != nullptr && encoder->isAbsolute(); }

    // read encoder
    int32_t encoderRead();

    // get the motor name
    const char* name() { strcpy(nameStr, "Servo, "); strcat(nameStr, driver->name()); return nameStr; }

    // updates PID and sets servo motor power/direction
    void poll();

    // sets dir as required and moves coord toward target at setFrequencySteps() rate
    void move();
    
    // servo motor driver
    ServoDriver *driver;

    // servo encoder
    Encoder *encoder;

    float velocityPercent = 0.0F;
    long delta = 0;

  private:
    void stopSyntheticMotion();
    void resetToTrackingBaseline();

    Filter *filter;

    void (*callback)() = NULL;

    Feedback *feedback;
    ServoControl *control;
    #ifdef CALIBRATE_SERVO_DC
      ServoCalibrateTrackingVelocity *calibrateVelocity = nullptr;
    #endif

    uint8_t servoMonitorHandle = 0;
    uint8_t taskHandle = 0;

    float maxFrequency = HAL_FRACTIONAL_SEC; // fastest timer rate
    float maxFrequency2, maxFrequency4, maxFrequency8, maxFrequency16, maxFrequency32, maxFrequency64, maxFrequency128;
    bool useFastHardwareTimers = true;

    bool encoderReverse = false;
    bool encoderReverseDefault = false;
    volatile int8_t encoderDirection = 0;
    int32_t lastEnc = 0;
    uint32_t lastUs = 0;
    bool velocitySampleValid = false;
    bool controlResetPending = false;   // reseed feedback after a coordinate-frame change

    bool motorStepsInitDone = false;    // help determining when absolute position is initialized
    bool homeSet = false;               // help determining when startup home/origin was established
    uint32_t encoderOrigin = 0;         // the starting position

    int stepSize = 1;                   // step size
    volatile int  homeSteps = 1;        // step count for microstep sequence between home positions (driver indexer)
    volatile bool takeStep = false;     // should we take a step
    float trackingFrequency = 0;        // help figure out if equatorial mount is tracking
    bool slewing = false;

    float currentDirection = 0.0F;      // last direction
    float currentFrequency = 0.0F;      // last frequency set in encoder counts per second
    float lastFrequency = 0.0F;         // last frequency requested
    unsigned long lastPeriod = 0;       // last timer period (in sub-micros)
    float velocityMax = 0.0F;           // the maximum velocity allowed

    volatile int absStep = 1;           // absolute step size (unsigned)
    // servo safety checks
    unsigned long lastCheckTime = 0;    // time since the last encoder position was checked
    unsigned long startTime = 0;        // time at start of servo polling
    unsigned long lastSlewingTime = 0;  // time when last slewing
    long lastEncoderCounts = 0;         // the last encoder position for stall check
    long movingAwaySeconds = 0;         // amount of time for runaway check
    long lastDelta = 0;                 // previous position error for runaway check
    bool wasAbove33 = false;            // check for oscillation
    bool wasBelow33 = false;            // check for oscillation
    bool safetyShutdown = false;
};

#endif
