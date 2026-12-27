// -----------------------------------------------------------------------------------
// axis servo motor

#include "Servo.h"

#ifdef SERVO_MOTOR_PRESENT

#include <stdlib.h>

#include "../../../tasks/OnTask.h"
#include "../Motor.h"

static ServoMotor *servoMotorInstance[9];
IRAM_ATTR void moveServoMotorAxis1() { servoMotorInstance[0]->move(); }
IRAM_ATTR void moveServoMotorAxis2() { servoMotorInstance[1]->move(); }
IRAM_ATTR void moveServoMotorAxis3() { servoMotorInstance[2]->move(); }
IRAM_ATTR void moveServoMotorAxis4() { servoMotorInstance[3]->move(); }
IRAM_ATTR void moveServoMotorAxis5() { servoMotorInstance[4]->move(); }
IRAM_ATTR void moveServoMotorAxis6() { servoMotorInstance[5]->move(); }
IRAM_ATTR void moveServoMotorAxis7() { servoMotorInstance[6]->move(); }
IRAM_ATTR void moveServoMotorAxis8() { servoMotorInstance[7]->move(); }
IRAM_ATTR void moveServoMotorAxis9() { servoMotorInstance[8]->move(); }

// constructor
ServoMotor::ServoMotor(uint8_t axisNumber, int8_t reverse,
                       ServoDriver *Driver, Filter *filter,
                       Encoder *encoder, uint32_t encoderOrigin, bool encoderReverse,
                       Feedback *feedback, ServoControl *control,
                       bool useFastHardwareTimers)
                       :Motor(axisNumber, reverse) {
  if (axisNumber < 1 || axisNumber > 9) return;

  driverType = SERVO;

  strcpy(axisPrefix, " Axis_Servo, ");
  axisPrefix[5] = '0' + axisNumber;

  this->filter = filter;
  this->encoder = encoder;
  this->feedback = feedback;
  this->control = control;

  if (axisNumber > 2) useFastHardwareTimers = false;
  this->useFastHardwareTimers = useFastHardwareTimers;

  this->driver = Driver;

  this->encoderOrigin = encoderOrigin;
  this->encoderReverse = encoderReverse;
  this->encoderReverseDefault = encoderReverse;

  // attach the function pointers to the callbacks
  servoMotorInstance[axisNumber - 1] = this;
  switch (axisNumber) {
    case 1: callback = moveServoMotorAxis1; break;
    case 2: callback = moveServoMotorAxis2; break;
    case 3: callback = moveServoMotorAxis3; break;
    case 4: callback = moveServoMotorAxis4; break;
    case 5: callback = moveServoMotorAxis5; break;
    case 6: callback = moveServoMotorAxis6; break;
    case 7: callback = moveServoMotorAxis7; break;
    case 8: callback = moveServoMotorAxis8; break;
    case 9: callback = moveServoMotorAxis9; break;
  }
}

bool ServoMotor::init() {
  if (ready) return true;
  if (!Motor::init()) return false;

  if (encoder->supportsTimeAlignedMotorSteps()) { encoder->setMotorStepsPtr(&motorSteps); }

  if (!encoder->init()) { DF("ERR:"); D(axisPrefix); DLF("no encoder!"); return false; }

  #ifdef CALIBRATE_SERVO_DC
    if (axisNumber == CALIBRATE_SERVO_AXIS && !encoder->isVirtual) {
      // Keep a successful allocation if a later initialization stage needs a retry.
      if (calibrateVelocity == nullptr) calibrateVelocity = new ServoCalibrateTrackingVelocity(axisNumber);
      if (calibrateVelocity == nullptr) {
        DF("ERR:"); D(axisPrefix); DLF("couldn't allocate servo calibration!");
        return false;
      }
      driver->setBypassAccelOnTracking(true);
      slewing = false;
    }
  #endif

  encoder->restoreOriginNative(encoderOrigin);

  if (!driver->init(normalizedReverse)) { DF("ERR:"); D(axisPrefix); DLF("no motor driver!"); return false; }

  driver->enable(false);

  // get the feedback control loop ready
  feedback->init(axisNumber, control);
  if (!feedback->ready) { DF("ERR:"); D(axisPrefix); DLF("no feedback controller!"); return false; }
  feedback->reset();
  trackingFrequency = (AXIS1_COUNTS_PER_DEGREE/240.0F)*SIDEREAL_RATIO_F;

  // start the motion timer
  VF("MSG:"); V(axisPrefix); VF("start task to synthesize motion... ");
  char timerName[] = "Ax_Svo";
  timerName[2] = '0' + axisNumber;
  taskHandle = tasks.add(0, 0, true, 0, callback, timerName);
  if (taskHandle) {
    VF("success");
    if (useFastHardwareTimers) {
      if (!tasks.requestHardwareTimer(taskHandle, 0)) {
        VLF(" (no hardware timer!)");
        DF("WRN:"); D(axisPrefix); DLF("no hardware timer; using software");
      } else {
        maxFrequency = (1000000.0F/HAL_MAXRATE_LOWER_LIMIT)/2.0F;
        VLF("");
      };
    } else { VLF(""); }
  } else {
    VLF("FAILED!");
    DF("ERR:"); D(axisPrefix); DLF("servo task allocation failed");
    return false;
  }

  ready = true;
  return true;
}

void ServoMotor::setReverse(bool state) {
  if (!ready || reversed == state) return;

  Motor::setReverse(state);
  encoderReverse = encoderReverseDefault != state;
  // PID input/output stay in the same axis frame. Reverse the combined motor
  // command at the driver boundary, including its feed-forward component.
  feedback->setControlDirection(OFF);
  controlResetPending = true;
}

void ServoMotor::enable(bool state) {
  if (!ready || state == enabled) return;

  // Safety history belongs to one continuous enabled run.
  wasAbove33 = false;
  wasBelow33 = false;
  movingAwaySeconds = 0;

  if (state) {
    driver->enable(true);         // power up first
    feedback->reset();            // clean start (PID state)
    safetyShutdown = false;

    stopSyntheticMotion();        // stop ISR/task
    resetToTrackingBaseline();    // clear motion state, preserving backlash position
    enabled = true;
  } else {
    enabled = false;              // close window
    stopSyntheticMotion();        // stop ISR/task
    resetToTrackingBaseline();    // clear motion state, preserving backlash position

    feedback->reset();            // clear PID state
    driver->enable(false);        // then power down
  }

  #ifdef CALIBRATE_SERVO_DC
    if (enabled && calibrateVelocity != nullptr) {
      calibrateVelocity->start(trackingFrequency, getInstrumentCoordinateSteps());
    }
  #endif
}

DriverStatus ServoMotor::getDriverStatus() {
  if (!ready) return errorStatus;

  DriverStatus driverStatus;
  if (ready) { driver->updateStatus(); driverStatus = driver->getStatus(); } else driverStatus.fault = true;
  if (encoder->errorThresholdExceeded()) driverStatus.fault = true;
  if (safetyShutdown) driverStatus.fault = true;
  return driverStatus;
}

// resets motor and target angular position in steps, also zeros backlash and index
void ServoMotor::resetPositionSteps(long value) {
  if (!ready) return;

  Motor::resetPositionSteps(value);
  if (!encoder->isAbsolute()) {
    encoder->write(encoderReverse ? -value : value);
    // A coordinate rewrite must not appear as motion in the fallback estimator.
    velocitySampleValid = false;
  } else {
    VF("MSG:"); V(axisPrefix); VL("absolute encoder ignored reset position");
  }
  controlResetPending = true;
}

// get instrument coordinate, in steps
long ServoMotor::getInstrumentCoordinateSteps() {
  if (!ready) return 0;

  const int32_t position = encoderRead();
  if (position == ENCODER_POSITION_INVALID) return ENCODER_POSITION_INVALID;
  const int64_t value = (int64_t)position + indexSteps;
  return value <= INT32_MIN || value > INT32_MAX ? ENCODER_POSITION_INVALID : (int32_t)value;
}

// set instrument coordinate, in steps
void ServoMotor::setInstrumentCoordinateSteps(long value) {
  bool startupOriginState = indexSteps == 0 && motorSteps == 0 && targetSteps == 0 && backlashSteps == 0;

  noInterrupts();
  indexSteps = value - motorSteps;
  interrupts();

  if (encoder->isAbsolute() && startupOriginState) homeSet = true;
}

// distance to target in steps (+/-)
long ServoMotor::getTargetDistanceSteps() {
  if (!ready) return 0;

  long encoderCounts = encoderRead();
  if (encoderCounts == ENCODER_POSITION_INVALID) return ENCODER_POSITION_INVALID;
  noInterrupts();
  const int64_t dist = (int64_t)targetSteps - encoderCounts;
  interrupts();
  return dist <= INT32_MIN || dist > INT32_MAX ? ENCODER_POSITION_INVALID : (int32_t)dist;
}

// set frequency (+/-) in steps per second negative frequencies move reverse in direction (0 stops motion)
void ServoMotor::setFrequencySteps(float frequency) {
  if (!ready) return;

  if (!enabled) { stopSyntheticMotion(); return; }

  // negative frequency, convert to positive and reverse the direction
  int dir = 0;
  if (frequency > 0.0F) dir = 1; else if (frequency < 0.0F) { frequency = -frequency; dir = -1; }

  // if in backlash override the frequency
  if (inBacklash) frequency = backlashFrequency;

  if (frequency != currentFrequency) {
    // compensate for performace limitations by taking larger steps as needed
    if (frequency < maxFrequency) stepSize = 1; else
    if (frequency < maxFrequency*2) stepSize = 2; else
    if (frequency < maxFrequency*4) stepSize = 4; else
    if (frequency < maxFrequency*8) stepSize = 8; else
    if (frequency < maxFrequency*16) stepSize = 16; else
    if (frequency < maxFrequency*32) stepSize = 32; else
    if (frequency < maxFrequency*64) stepSize = 64; else
    if (frequency < maxFrequency*128) stepSize = 128; else stepSize = 256;

    // timer period in microseconds
    float period = (1000000.0F*stepSize)/frequency;

    // range is 0 to 134 seconds/step
    if (!isnan(period) && period <= 130000000.0F) {
      period *= 16.0F;
      lastPeriod = (unsigned long)lroundf(period);
    } else {
      lastPeriod = 0;
      frequency = 0.0F;
      dir = 0;
    }

    currentFrequency = frequency;

    // change the motor rate/direction
    noInterrupts();
    step = 0;
    interrupts();
    tasks.setPeriodSubMicros(taskHandle, lastPeriod);
  }

  noInterrupts();
  currentDirection = dir;
  step = dir * stepSize;
  absStep = inBacklash ? stepSize : abs(step);
  interrupts();
}

float ServoMotor::getFrequencySteps() {
  if (!ready) return 0;

  if (lastPeriod == 0) return 0;
  return (16000000.0F / lastPeriod) * absStep;
}

// set slewing state (hint that we are about to slew or are done slewing)
void ServoMotor::setSlewing(bool state) {
  if (!ready) return;

  slewing = state;
}

// Apply an absolute reference and verify that the encoder accepted it.
bool ServoMotor::encoderSetOrigin(int32_t origin) {
  if (!ready) return false;
  encoder->restoreOriginNative(origin);
  const uint32_t expectedOrigin = origin == ENCODER_ORIGIN_UNSET ? 0U : (uint32_t)origin;
  return encoder->origin == expectedOrigin;
}

// set zero/origin of absolute encoders
uint32_t ServoMotor::encoderZero() {
  if (!ready) return ENCODER_ORIGIN_UNSET;

  // The encoder calibrates from a fresh native frame, before resolution division.
  if (!encoder->zeroAtCurrentPosition()) {
    enable(false);
    safetyShutdown = true;
    driver->setMotorVelocity(0.0F, 0.0F);
    return ENCODER_ORIGIN_UNSET;
  }
  return encoder->origin;
}

int32_t ServoMotor::encoderRead() {
  int32_t encoderCounts = encoder->read();
  if (encoderCounts == ENCODER_POSITION_INVALID) return ENCODER_POSITION_INVALID;
  if (encoderReverse) encoderCounts = -encoderCounts;
  return encoderCounts;
}

// updates PID and sets servo motor power/direction
void ServoMotor::poll() {
  int32_t encoderCounts = encoder->read();
  // BiSS-C returns an invalid position when its read recovery period expires.
  if (encoderCounts == ENCODER_POSITION_INVALID) {
    if (!safetyShutdown) { DF("WRN:"); D(axisPrefix); DLF("invalid encoder position!"); }
    enable(false);
    safetyShutdown = true;
    // Keep requesting zero output if a driver-interface stop command was lost.
    driver->setMotorVelocity(0.0F, 0.0F);
    return;
  }
  if (encoderReverse) encoderCounts = -encoderCounts;

  // for absolute encoders initialize the motor position at startup
  if (encoder->isAbsolute()) {
    if (!motorStepsInitDone && homeSet) {
      noInterrupts();
      motorSteps = encoderCounts;
      targetSteps = encoderCounts;
      backlashSteps = 0;
      interrupts();
      motorStepsInitDone = true;
      controlResetPending = true;
    }
  }

  long motorCounts;
  if (encoder->hasMotorStepsAtLastRead()) {
    motorCounts = encoder->motorStepsAtLastRead();
  } else {
    noInterrupts();
    motorCounts = motorSteps;
    interrupts();
  }

  long unfilteredEncoderCounts = encoderCounts;
  UNUSED(unfilteredEncoderCounts);

  if (controlResetPending) {
    filter->reset();
    velocitySampleValid = false;
  }

  // find encoder velocity
  float encoderVelocity = encoder->readVelocityCps();
  if (encoderReverse) encoderVelocity = -encoderVelocity;
  const uint32_t nowUs = micros();
  const uint32_t dtUs = nowUs - lastUs;
  if (isnan(encoderVelocity)) {
    encoderVelocity = 0.0F;
    if (velocitySampleValid && dtUs != 0) {
      const int64_t dc = (int64_t)unfilteredEncoderCounts - (int64_t)lastEnc;
      encoderVelocity = dc*(1000000.0F/(float)dtUs);
    }
  }
  // Keep a recent fallback baseline even while native velocity is available.
  // Same-timestamp reads retain their counts for the next timed interval.
  if (!velocitySampleValid || dtUs != 0) {
    lastEnc = unfilteredEncoderCounts;
    lastUs = nowUs;
    velocitySampleValid = true;
  }

  // Eq mount tracking?
  bool isTracking = enabled && !slewing && (axisNumber == 1) &&
    (fabsf(currentFrequency - trackingFrequency) < trackingFrequency*0.1F);
  #ifdef CALIBRATE_SERVO_DC
    if (calibrateVelocity != nullptr) isTracking = false;
  #endif

  encoderCounts = filter->update(encoderCounts, motorCounts, isTracking);

  control->set = motorCounts;
  control->in = encoderCounts;
  if (controlResetPending) {
    // Seed derivative and safety history only after the new feedback is known.
    feedback->reset();
    lastEncoderCounts = encoderCounts;
    lastDelta = (long)((int64_t)motorCounts - encoderCounts);
    lastCheckTime = millis();
    movingAwaySeconds = 0;
    wasAbove33 = wasBelow33 = false;
    controlResetPending = false;
  }
  float velocity;
  if (enabled) {
    // A selected calibration axis stays outside position control, including after exit.
    #ifdef CALIBRATE_SERVO_DC
      if (calibrateVelocity != nullptr) {
        if (calibrateVelocity->experimentMode) calibrateVelocity->updateState(unfilteredEncoderCounts);
        // experimentVel is in PERCENT of max velocity, convert to cps
        velocity = calibrateVelocity->experimentMode ?
          (calibrateVelocity->experimentVelocity/100.0F)*velocityMax : 0.0F;
        control->out = 0.0F;
      } else
    #endif
    {
      feedback->poll();
      velocity = control->out + currentDirection*currentFrequency;
    }

  } else velocity = 0.0F;

  // Convert both command and measured velocity back to the driver's frame.
  const float motorVelocity = reversed ? -velocity : velocity;
  const float motorEncoderVelocity = reversed ? -encoderVelocity : encoderVelocity;

  // for virtual encoders set the velocity and direction
  if (encoder->isVirtual) {
    encoderDirection = motorVelocity < 0.0F ? -1 : 1;
    encoder->setVelocity(abs(motorVelocity));
    encoder->setDirection(&encoderDirection);
  }

//  const float vmax = velocityMax;
//  v_eff = driver->setMotorVelocity(velocity, encoderVelocity)*100.0F;
//  velocityPercent = (vmax > 0.0F) ? (v_eff/vmax)*100.0F : 0.0F;
  velocityPercent = (driver->setMotorVelocity(motorVelocity, motorEncoderVelocity)/velocityMax)*100.0F;
  if (driver->getMotorDirection() == DIR_FORWARD) control->directionHint = 1; else control->directionHint = -1;

  const unsigned long now = millis();

  if (feedback->manuallySwitchParameters) {
    if (!slewing && enabled) {
      if (now - lastSlewingTime >= SERVO_SLEWING_TO_TRACKING_DELAY) feedback->selectTrackingParameters(); else feedback->selectSlewingParameters();
    } else {
      lastSlewingTime = now;
      feedback->selectSlewingParameters();
    }
  } else {
    feedback->variableParameters(fabs(velocityPercent));
  }

  if (velocityPercent < -33) wasBelow33 = true;
  if (velocityPercent > 33) wasAbove33 = true;

  if (now - lastCheckTime >= 1000U) {
    delta = motorCounts - encoderCounts;

    #ifndef SERVO_SAFETY_DISABLE
      // if above SERVO_SAFETY_STALL_POWER (33% default) and we're not moving something is seriously wrong, so shut it down
      if (labs(encoderCounts - lastEncoderCounts) < 10 && abs(velocityPercent) >= SERVO_SAFETY_STALL_POWER) {
        DF("WRN:"); D(axisPrefix); DF("stall detected!");
        DF(" control->in = "); D(control->in); DF(", control->set = "); D(control->set);
        DF(", control->out = "); D(control->out); DF(", velocity % = "); DL(velocityPercent);
        enable(false);
        safetyShutdown = true;
      }

      // Shut down after three consecutive checks with position error growth
      // beyond the encoder-count deadband at >= 90% commanded velocity.
      const int64_t errorGrowth = llabs((int64_t)delta) - llabs((int64_t)lastDelta);
      if (errorGrowth > SERVO_SAFETY_RUNAWAY_DEADBAND && abs(velocityPercent) >= 90) {
        movingAwaySeconds++;
        if (movingAwaySeconds >= 3) {
          DF("WRN:"); D(axisPrefix); DF("runaway detected!");
          DLF(" >= 90% commanded velocity while moving away from the target!");
          enable(false);
          safetyShutdown = true;
        }
      } else movingAwaySeconds = 0;

      // if we were below -33% and above 33% power in a one second period something is seriously wrong, so shut it down
      if (wasBelow33 && wasAbove33) {
        DF("WRN:"); D(axisPrefix); DF("oscillation detected!");
        DLF(" below -33% and above 33% power in a 1 second period!");
        enable(false);
        safetyShutdown = true;
      }
    #endif

    wasAbove33 = false;
    wasBelow33 = false;
    lastEncoderCounts = encoderCounts;
    lastDelta = delta;
    lastCheckTime = now;
  }

  #if DEBUG != OFF && defined(DEBUG_AXIS) && DEBUG_AXIS != OFF
    if (axisNumber == DEBUG_AXIS) {
      static uint16_t count = 0;
      count++;
      if (count % 10 == 0) {
        char s[256];

        float spas = 0;
        if (axisNumber == 1) spas = AXIS1_COUNTS_PER_DEGREE/3600.0F; else if (axisNumber == 2) spas = AXIS2_COUNTS_PER_DEGREE/3600.0F;

//      snprintf(s, sizeof(s), "Ax%dSvo: Delta %6ld, Motor %6ld, Encoder %6ld, Ax%dSvo_Power: %6.3f%%\r\n", (int)axisNumber, (motorCounts - encoderCounts), motorCounts, (long)encoderCounts, (int)axisNumber, velocityPercent);
//      snprintf(s, sizeof(s), "Ax%dSvo: Motor %6ld, Encoder %6ld\r\n", (int)axisNumber, motorCounts, (long)encoderCounts);
//      snprintf(s, sizeof(s), "Ax%dSvo: Delta %0.2f\r\n", (int)axisNumber, (motorCounts - (long)encoderCounts)/12.9425);
//      snprintf(s, sizeof(s), "Ax%dSvo: DeltaASf: %0.2f, DeltaAS: %0.2f, Ax%dSvo_Power: %6.3f%%\r\n", (int)axisNumber, (motorCounts - encoderCounts)/spas, (motorCounts - unfilteredEncoderCounts)/spas, (int)axisNumber, velocityPercent);
        snprintf(s, sizeof(s), "%0.2f, %6.3f%%\r\n", (motorCounts - unfilteredEncoderCounts)/spas, velocityPercent);

        D(s);
        UNUSED(spas);
      }
    }
  #endif
}

void ServoMotor::stopSyntheticMotion() {
  if (lastPeriod == 0 && step == 0 && absStep == 0) return;
  currentFrequency = 0.0F;
  currentDirection = 0;
  lastPeriod = 0;

  noInterrupts();
  step = 0;
  absStep = 0;
  interrupts();
  if (taskHandle) tasks.setPeriodSubMicros(taskHandle, 0);
}

void ServoMotor::resetToTrackingBaseline() {
  noInterrupts();
  step = 0;
  absStep = 0;
  interrupts();

  currentFrequency = 0.0F;
  currentDirection = 0;
  lastPeriod = 0;

  lastEnc = 0;
  lastUs = 0;
  velocitySampleValid = false;
}

// sets dir as required and moves coord toward target at setFrequencySteps() rate
IRAM_ATTR void ServoMotor::move() {

  #if SERVO_SLEW_DIRECT == ON
    if (sync && !inBacklash) targetSteps += step;

    if (motorSteps > targetSteps) {
      motorSteps = targetSteps;
    } else

    if (motorSteps < targetSteps + backlashAmountSteps) {
      motorSteps = targetSteps + backlashAmountSteps;
    }

  #else
    if (sync && !inBacklash) targetSteps += step;

    if (motorSteps > targetSteps) {
      if (backlashSteps > 0) {
        if (backlashSteps <= absStep) backlashSteps = 0; else backlashSteps -= absStep;
        inBacklash = backlashSteps > 0;
      } else {
        motorSteps -= absStep;
        inBacklash = false;
      }
    } else

    if (motorSteps < targetSteps || inBacklash) {
      if (backlashSteps < backlashAmountSteps) {
        if (backlashAmountSteps - backlashSteps <= absStep) backlashSteps = backlashAmountSteps; else backlashSteps += absStep;
        inBacklash = backlashSteps < backlashAmountSteps;
      } else {
        motorSteps += absStep;
        inBacklash = false;
      }
    }

  #endif
}

#endif
