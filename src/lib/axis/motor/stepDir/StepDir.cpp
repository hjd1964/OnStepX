// -----------------------------------------------------------------------------------
// axis step/dir motor

#include "StepDir.h"

#ifdef STEP_DIR_MOTOR_PRESENT

#include "../../../tasks/OnTask.h"

static StepDirMotor *stepDirMotorInstance[9];

#ifndef AXIS1_STEP_PIN
  #define AXIS1_STEP_PIN stepDirMotorInstance[0]->Pins->step
#endif
IRAM_ATTR void moveStepDirMotorAxis1() { stepDirMotorInstance[0]->move(AXIS1_STEP_PIN); }
IRAM_ATTR void moveStepDirMotorFFAxis1() { stepDirMotorInstance[0]->moveFF(AXIS1_STEP_PIN); }
IRAM_ATTR void moveStepDirMotorFRAxis1() { stepDirMotorInstance[0]->moveFR(AXIS1_STEP_PIN); }

#ifndef AXIS2_STEP_PIN
  #define AXIS2_STEP_PIN stepDirMotorInstance[1]->Pins->step
#endif
IRAM_ATTR void moveStepDirMotorAxis2() { stepDirMotorInstance[1]->move(AXIS2_STEP_PIN); }
IRAM_ATTR void moveStepDirMotorFFAxis2() { stepDirMotorInstance[1]->moveFF(AXIS2_STEP_PIN); }
IRAM_ATTR void moveStepDirMotorFRAxis2() { stepDirMotorInstance[1]->moveFR(AXIS2_STEP_PIN); }

#ifndef AXIS3_STEP_PIN
  #define AXIS3_STEP_PIN stepDirMotorInstance[2]->Pins->step
#endif
IRAM_ATTR void moveStepDirMotorAxis3() { stepDirMotorInstance[2]->move(AXIS3_STEP_PIN); }
IRAM_ATTR void moveStepDirMotorFFAxis3() { stepDirMotorInstance[2]->moveFF(AXIS3_STEP_PIN); }
IRAM_ATTR void moveStepDirMotorFRAxis3() { stepDirMotorInstance[2]->moveFR(AXIS3_STEP_PIN); }

#ifndef AXIS4_STEP_PIN
  #define AXIS4_STEP_PIN stepDirMotorInstance[3]->Pins->step
#endif
void moveStepDirMotorAxis4() { stepDirMotorInstance[3]->move(AXIS4_STEP_PIN); }
void moveStepDirMotorFFAxis4() { stepDirMotorInstance[3]->moveFF(AXIS4_STEP_PIN); }
void moveStepDirMotorFRAxis4() { stepDirMotorInstance[3]->moveFR(AXIS4_STEP_PIN); }

#ifndef AXIS5_STEP_PIN
  #define AXIS5_STEP_PIN stepDirMotorInstance[4]->Pins->step
#endif
void moveStepDirMotorAxis5() { stepDirMotorInstance[4]->move(AXIS5_STEP_PIN); }
void moveStepDirMotorFFAxis5() { stepDirMotorInstance[4]->moveFF(AXIS5_STEP_PIN); }
void moveStepDirMotorFRAxis5() { stepDirMotorInstance[4]->moveFR(AXIS5_STEP_PIN); }

#ifndef AXIS6_STEP_PIN
  #define AXIS6_STEP_PIN stepDirMotorInstance[5]->Pins->step
#endif
void moveStepDirMotorAxis6() { stepDirMotorInstance[5]->move(AXIS6_STEP_PIN); }
void moveStepDirMotorFFAxis6() { stepDirMotorInstance[5]->moveFF(AXIS6_STEP_PIN); }
void moveStepDirMotorFRAxis6() { stepDirMotorInstance[5]->moveFR(AXIS6_STEP_PIN); }

#ifndef AXIS7_STEP_PIN
  #define AXIS7_STEP_PIN stepDirMotorInstance[6]->Pins->step
#endif
void moveStepDirMotorAxis7() { stepDirMotorInstance[6]->move(AXIS7_STEP_PIN); }
void moveStepDirMotorFFAxis7() { stepDirMotorInstance[6]->moveFF(AXIS7_STEP_PIN); }
void moveStepDirMotorFRAxis7() { stepDirMotorInstance[6]->moveFR(AXIS7_STEP_PIN); }

#ifndef AXIS8_STEP_PIN
  #define AXIS8_STEP_PIN stepDirMotorInstance[7]->Pins->step
#endif
void moveStepDirMotorAxis8() { stepDirMotorInstance[7]->move(AXIS8_STEP_PIN); }
void moveStepDirMotorFFAxis8() { stepDirMotorInstance[7]->moveFF(AXIS8_STEP_PIN); }
void moveStepDirMotorFRAxis8() { stepDirMotorInstance[7]->moveFR(AXIS8_STEP_PIN); }

#ifndef AXIS9_STEP_PIN
  #define AXIS9_STEP_PIN stepDirMotorInstance[8]->Pins->step
#endif
void moveStepDirMotorAxis9() { stepDirMotorInstance[8]->move(AXIS9_STEP_PIN); }
void moveStepDirMotorFFAxis9() { stepDirMotorInstance[8]->moveFF(AXIS9_STEP_PIN); }
void moveStepDirMotorFRAxis9() { stepDirMotorInstance[8]->moveFR(AXIS9_STEP_PIN); }

StepDirMotor::StepDirMotor(uint8_t axisNumber, int8_t reverse,
                           const StepDirPins *Pins, StepDirDriver *Driver, bool useFastHardwareTimers)
                           :Motor(axisNumber, reverse) {
  strcpy(axisPrefix, " Axis_StepDir, ");
  axisPrefix[5] = '0' + axisNumber;

  driverType = STEP_DIR;

  this->Pins = Pins;

  if (axisNumber > 2) useFastHardwareTimers = false;
  this->useFastHardwareTimers = useFastHardwareTimers;

  driver = Driver;
  pulseWidth = driver->getPulseWidth();

  // attach the function pointers to the callbacks
  stepDirMotorInstance[axisNumber - 1] = this;
  switch (axisNumber) {
    case 1: callback = moveStepDirMotorAxis1; callbackFF = moveStepDirMotorFFAxis1; callbackFR = moveStepDirMotorFRAxis1; break;
    case 2: callback = moveStepDirMotorAxis2; callbackFF = moveStepDirMotorFFAxis2; callbackFR = moveStepDirMotorFRAxis2; break;
    case 3: callback = moveStepDirMotorAxis3; callbackFF = moveStepDirMotorFFAxis3; callbackFR = moveStepDirMotorFRAxis3; break;
    case 4: callback = moveStepDirMotorAxis4; callbackFF = moveStepDirMotorFFAxis4; callbackFR = moveStepDirMotorFRAxis4; break;
    case 5: callback = moveStepDirMotorAxis5; callbackFF = moveStepDirMotorFFAxis5; callbackFR = moveStepDirMotorFRAxis5; break;
    case 6: callback = moveStepDirMotorAxis6; callbackFF = moveStepDirMotorFFAxis6; callbackFR = moveStepDirMotorFRAxis6; break;
    case 7: callback = moveStepDirMotorAxis7; callbackFF = moveStepDirMotorFFAxis7; callbackFR = moveStepDirMotorFRAxis7; break;
    case 8: callback = moveStepDirMotorAxis8; callbackFF = moveStepDirMotorFFAxis8; callbackFR = moveStepDirMotorFRAxis8; break;
    case 9: callback = moveStepDirMotorAxis9; callbackFF = moveStepDirMotorFFAxis9; callbackFR = moveStepDirMotorFRAxis9; break;
  }
}

bool StepDirMotor::init() {
  if (ready) return true;
  if (!Motor::init()) return false;

  #if DEBUG == VERBOSE
    VF("MSG:"); V(axisPrefix); V("pins step="); if (Pins->step == OFF) { VF("OFF"); } else { V(Pins->step); }
    VF(", dir="); if (Pins->dir == OFF) { VF("OFF"); } else { V(Pins->dir); }
    VF(", en="); if (Pins->enable == OFF) { VLF("OFF"); } else if (Pins->enable == SHARED) { VLF("SHARED"); } else { VL(Pins->enable); }
  #endif

  // this driver requires available pins to function
  if (Pins->dir == OFF || Pins->step == OFF) {
    DF("ERR:"); D(axisPrefix); DLF("step or dir pin not present!");
    return false;
  }

  // init default driver direction pin for output
  if (normalizedReverse) { dirFwd = HIGH; dirRev = LOW; } else { dirFwd = LOW; dirRev = HIGH; }
  pinModeEx2(Pins->dir, OUTPUT, dirFwd);
  direction = dirFwd;

  // init default driver step state (clear)
  #ifndef DRIVER_STEP_DEFAULTS
    stepSet = Pins->stepState;
    stepClr = !stepSet;
  #endif
  pinModeEx2(Pins->step, OUTPUT, stepClr);

  // init default driver enable pin
  if (Pins->enable != SHARED) {
    pinModeEx2(Pins->enable, OUTPUT, !Pins->enabledState);
  }

  // start the driver
  if (!driver->init()) { DF("ERR:"); D(axisPrefix); DLF("no motor driver!"); return false; }

  // start the motor timer
  VF("MSG:"); V(axisPrefix); VF("start task to move motor... ");
  char timerName[] = "Motor_";
  timerName[5] = '0' + axisNumber;
  taskHandle = tasks.add(0, 0, true, 0, callback, timerName);
  if (taskHandle) {
    V("success");
    if (useFastHardwareTimers && !tasks.requestHardwareTimer(taskHandle, 0)) {
      VLF(" (no hardware timer!)");
      DF("WRN:"); D(axisPrefix); DLF("no hardware timer; using software");
    } else { VLF(""); }
  } else {
    VLF("FAILED!");
    DF("ERR:"); D(axisPrefix); DLF("motor task allocation failed");
    return false;
  }

  ready = true;
  return true;
}

void StepDirMotor::setReverse(bool state) {
  if (!ready) return;
  Motor::setReverse(state);

  if (reversed != normalizedReverse) { dirFwd = HIGH; dirRev = LOW; } else { dirFwd = LOW; dirRev = HIGH; }
  noInterrupts();
  digitalWriteEx(Pins->dir, dirFwd);
  direction = dirFwd;
  interrupts();
}

void StepDirMotor::enable(bool state) {
  if (!ready || state == enabled) return;

  if (!state) enabled = false;

  stopStepTimerAndClearPulse();
  resetToTrackingBaseline();

  VF("MSG:"); V(axisPrefix); VF("driver powered "); VF(state ? "up" : "down");

  bool ok = true;

  if (Pins->enable != OFF && Pins->enable != SHARED) {
    VF(" using pin "); VL(Pins->enable);
    digitalWriteEx(Pins->enable, (state && !driverEnableInhibited) ? Pins->enabledState : !Pins->enabledState);
  } else {
    ok = driver->enable(state && !driverEnableInhibited);
    if (ok) { VLF(" using secondary method (if available)"); } else { VLF(" using secondary method failed"); DF("ERR:"); D(axisPrefix); DLF("driver enable failed"); }
  }

  enabled = (state && ok);
}

// set frequency (+/-) in steps per second negative frequencies move reverse in direction (0 stops motion)
void StepDirMotor::setFrequencySteps(float frequency) {
  if (!ready) return;

  if (!enabled) { stopStepTimerAndClearPulse(); return; }

  // chart acceleration
  #if DEBUG != OFF && defined(DEBUG_STEPDIR_ACCEL)
    if (axisNumber == DEBUG_STEPDIR_ACCEL) {
      static unsigned long t = 0;
      if (millis() - t >= 100U) {
        DF("Axis"); D(axisNumber);
        D(" step frequency "); D(frequency); DL("Hz");
        t = millis();
      }
    }
  #endif

  // chart motor position
  #if DEBUG != OFF && defined(DEBUG_STEPDIR_POSITION)
    if (axisNumber == DEBUG_STEPDIR_POSITION) {
      static unsigned long t = 0;
      if (millis() - t >= 100U) {
        DF("Axis"); D(axisNumber);
        D(" motor step position "); D(motorSteps);
        D(" motor target position "); DL(targetSteps);
        t = millis();
      }
    }
  #endif

  if (!inBacklash) modeSwitch();

  Y;
  // negative frequency, convert to positive and reverse the direction
  int dir = 0;
  if (frequency > 0.0F) dir = 1; else if (frequency < 0.0F) { frequency = -frequency; dir = -1; }

  // if in backlash override the frequency OR change
  // microstep mode and/or swap in fast ISRs as required
  if (inBacklash) frequency = backlashFrequency;

  if (frequency != currentFrequency || microstepModeControl >= MMC_SLEWING_PAUSE) {
    lastFrequency = frequency;

    // if slewing has a larger step size divide the frequency to account for it
    if (microstepModeControl == MMC_SLEWING || microstepModeControl == MMC_SLEWING_READY) frequency /= stepSize;

    // frequency in steps per second to period in microsecond counts per step
    // also runs the timer twice as fast if using a square wave
    #if STEP_WAVE_FORM == SQUARE
      float period = 500000.0F/frequency;
    #else
      float period = 1000000.0F/frequency;
    #endif
   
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
    if (step != dir) step = 0;
    if (lastPeriodSet != lastPeriod) {
      tasks.setPeriodSubMicros(taskHandle, lastPeriod);
      lastPeriodSet = lastPeriod;
    }
    step = dir;

    if (microstepModeControl == MMC_TRACKING_READY) microstepModeControl = MMC_TRACKING;
    if (microstepModeControl == MMC_SLEWING_READY) {
      #if DEBUG == VERBOSE
        VF("MSG:"); V(axisPrefix); VF("high speed swap in took "); V(millis() - switchStartTimeMs); VLF(" ms");
      #endif
      microstepModeControl = MMC_SLEWING;
    }

  } else {
    noInterrupts();
    step = dir;
    interrupts();
  }
}

// switch microstep modes as needed
void StepDirMotor::modeSwitch() {
  if (lastFrequency <= backlashFrequency*2.0F) {
    if (microstepModeControl >= MMC_SLEWING) {
      microstepModeControl = MMC_TRACKING_READY;

      enableMoveFast(false);

      if (driver->modeSwitchAllowed || driver->modeSwitchFastAllowed) {
        VF("MSG:"); V(axisPrefix); VLF("mode switch tracking set");
        driver->modeMicrostepTracking();
      }
    }
  } else {
    if (microstepModeControl == MMC_TRACKING) {
      noInterrupts();
      if (!sync || (step == -1 && direction == dirRev) || (step == 1 && direction == dirFwd)) {
        microstepModeControl = MMC_SLEWING_REQUEST;
      }
      interrupts();
      switchStartTimeMs = millis();
    } else
    if (microstepModeControl == MMC_SLEWING_PAUSE) {
      if (driver->modeSwitchAllowed || driver->modeSwitchFastAllowed) {
        VF("MSG:"); V(axisPrefix); VLF("mode switch slewing set");
        stepSize = driver->modeMicrostepSlewing();
      }
      enableMoveFast(true);
      microstepModeControl = MMC_SLEWING_READY;
    }
  }
}

float StepDirMotor::getFrequencySteps() {
  if (!ready) return 0.0F;

  if (lastPeriod == 0) return 0;
  // Report tracking microsteps/s, including the larger increments used by fast ISRs.
  // stepSize can remain set after returning to the one-microstep tracking ISR.
  const int stepsPerPulse = (microstepModeControl == MMC_SLEWING || microstepModeControl == MMC_SLEWING_READY) ? stepSize : 1;
  #if STEP_WAVE_FORM == SQUARE
    return (8000000.0F/lastPeriod)*stepsPerPulse;
  #else
    return (16000000.0F/lastPeriod)*stepsPerPulse;
  #endif
}

// set slewing state (hint that we are about to slew or are done slewing)
void StepDirMotor::setSlewing(bool state) {
  if (!ready) return;
  
  if (state == true) driver->modeDecaySlewing(); else driver->modeDecayTracking();
}

bool StepDirMotor::isStalled(double axisPosition) {
  if (!ready || !enabled || !driver || driverEnableInhibited) return false;
  if (!driver->hasStallDetect()) return false;
//  if (microstepModeControl != MMC_SLEWING) return false;
  return driver->isStalled(step >= 0 ? lastFrequency : -lastFrequency, axisPosition);
}

// swaps in/out fast unidirectional ISR for slewing 
bool StepDirMotor::enableMoveFast(const bool fast) {
  if (fast) {
    if (direction == dirRev) {
      tasks.setCallback(taskHandle, callbackFR);
      VF("MSG:"); V(axisPrefix); VF("high speed Rev ISR swapped in at "); V(lastFrequency); VLF(" steps/sec.");
    } else {
      tasks.setCallback(taskHandle, callbackFF);
      VF("MSG:"); V(axisPrefix); VF("high speed Fwd ISR swapped in at "); V(lastFrequency); VLF(" steps/sec.");
    }
  } else {
    tasks.setCallback(taskHandle, callback);
    VF("MSG:"); V(axisPrefix); VF("high speed ISR swapped out at "); V(lastFrequency); VL(" steps/sec.");
  }
  return true;
}

// gard local guarantee: stop the step generator and force STEP inactive.
void StepDirMotor::stopStepTimerAndClearPulse() {

  // clear any previously latched stall state now that we're "stopped"
  if (driver->hasStallDetect()) driver->stallDetectReset();
  
  // already stopped?
  if (lastPeriod == 0 && lastPeriodSet == 0 && step == 0 && !takeStep) {
    digitalWriteF(Pins->step, stepClr);
    takeStep = false;
    return;
  }

  // stop task first
  if (taskHandle) tasks.setPeriodSubMicros(taskHandle, 0);

  // clear bookkeeping
  lastPeriod = 0;
  lastPeriodSet = 0;
  currentFrequency = 0.0F;
  lastFrequency = 0.0F;

  noInterrupts();
  step = 0;
  takeStep = false;
  interrupts();

  // force STEP low so we don't leave a high level latched
  digitalWriteF(Pins->step, stepClr);
}

// restore tracking pulse generation without changing position or backlash state
void StepDirMotor::resetToTrackingBaseline() {
  if (taskHandle) tasks.setCallback(taskHandle, callback);

  noInterrupts();
  // clear any pending synthetic motion state
  step = 0;
  takeStep = false;

  interrupts();

  microstepModeControl = MMC_TRACKING;
  stepSize = 1;

  #if defined(GPIO_DIRECTION_PINS)
    if (direction > DirNone) updateMotorDirection();
  #endif

  if (driver->modeSwitchAllowed || driver->modeSwitchFastAllowed) driver->modeMicrostepTracking();

  // force STEP low so we don't leave a high level latched
  digitalWriteF(Pins->step, stepClr);
}

#if defined(GPIO_DIRECTION_PINS)
  // change motor direction on request by polling
  IRAM_ATTR void StepDirMotor::updateMotorDirection() {
    if (direction == DirSetRev) {
      digitalWriteEx(Pins->dir, dirRev);
      direction = dirRev;
    } else
    if (direction == DirSetFwd) {
      digitalWriteEx(Pins->dir, dirFwd);
      direction = dirFwd;
    }
  }
#endif

IRAM_ATTR void StepDirMotor::move(const int16_t stepPin) {
  #if STEP_WAVE_FORM == PULSE
    digitalWriteF(stepPin, stepClr);
  #endif

  #ifdef GPIO_DIRECTION_PINS
    if (direction > DirNone) return;
  #endif

  if (microstepModeControl == MMC_SLEWING_REQUEST && (motorSteps + backlashSteps) % driver->getMicrostepRatio() == 0 && direction < DirNone) {
    microstepModeControl = MMC_SLEWING_PAUSE;
    tasks.immediate(monitorHandle);
  }
  if (microstepModeControl >= MMC_SLEWING_PAUSE) return;

  #if STEP_WAVE_FORM == SQUARE
    if (takeStep) {
  #endif

  long lastTargetSteps = targetSteps;
  if (sync && !inBacklash) targetSteps += step;

  if (motorSteps > targetSteps || (inBacklash && direction == dirRev)) {
    if (direction != dirRev) {
      targetSteps = lastTargetSteps;
      #ifdef GPIO_DIRECTION_PINS
        direction = DirSetRev;
      #else
        direction = dirRev;
        digitalWriteF(Pins->dir, dirRev);
      #endif
      return;
    }

    if (backlashSteps > 0) {
      backlashSteps--;
      inBacklash = backlashSteps > 0;
    } else {
      motorSteps--;
      inBacklash = false;
    }

    #ifdef SHARED_DIRECTION_PINS
      if (axisNumber > 2) { digitalWriteF(Pins->dir, direction); delayNanoseconds(pulseWidth); }
    #endif
    digitalWriteF(stepPin, stepSet);
  } else

  if (motorSteps < targetSteps || (inBacklash && direction == dirFwd)) {
    if (direction != dirFwd) {
      targetSteps = lastTargetSteps;
      #ifdef GPIO_DIRECTION_PINS
        direction = DirSetFwd;
      #else
        direction = dirFwd;
        digitalWriteF(Pins->dir, dirFwd);
      #endif
      return;
    }

    if (backlashSteps < backlashAmountSteps) {
      backlashSteps++;
      inBacklash = backlashSteps < backlashAmountSteps;
    } else {
      motorSteps++;
      inBacklash = false;
    }

    #ifdef SHARED_DIRECTION_PINS
      if (axisNumber > 2) { digitalWriteF(Pins->dir, direction); delayNanoseconds(pulseWidth); }
    #endif
    digitalWriteF(stepPin, stepSet);

  } else if (!inBacklash) direction = DirNone;

  #if STEP_WAVE_FORM == SQUARE
    } else digitalWriteF(stepPin, stepClr);
    takeStep = !takeStep;
  #endif
}

IRAM_ATTR void StepDirMotor::moveFF(const int16_t stepPin) {
  #if STEP_WAVE_FORM == PULSE
    digitalWriteF(stepPin, stepClr);
  #endif

  if (microstepModeControl >= MMC_SLEWING_PAUSE) return;

  #if STEP_WAVE_FORM == SQUARE
    if (takeStep) {
  #endif

  if (sync) targetSteps += stepSize;

  if (motorSteps < targetSteps) {
    motorSteps += stepSize;

    #ifdef SHARED_DIRECTION_PINS
      if (axisNumber > 2) { digitalWriteF(Pins->dir, direction); delayNanoseconds(pulseWidth); }
    #endif
    digitalWriteF(stepPin, stepSet);
  }

  #if STEP_WAVE_FORM == SQUARE
    } else digitalWriteF(stepPin, stepClr);
    takeStep = !takeStep;
  #endif
}

IRAM_ATTR void StepDirMotor::moveFR(const int16_t stepPin) {
  #if STEP_WAVE_FORM == PULSE
    digitalWriteF(stepPin, stepClr);
  #endif

  if (microstepModeControl >= MMC_SLEWING_PAUSE) return;

  #if STEP_WAVE_FORM == SQUARE
    if (takeStep) {
  #endif

  if (sync) targetSteps -= stepSize;

  if (motorSteps > targetSteps) {
    motorSteps -= stepSize;

    #ifdef SHARED_DIRECTION_PINS
      if (axisNumber > 2) { digitalWriteF(Pins->dir, direction); delayNanoseconds(pulseWidth); }
    #endif
    digitalWriteF(stepPin, stepSet);
  }

  #if STEP_WAVE_FORM == SQUARE
    } else digitalWriteF(stepPin, stepClr);
    takeStep = !takeStep;
  #endif
}

#endif
