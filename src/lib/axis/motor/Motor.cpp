// -----------------------------------------------------------------------------------
// Generic motor controller

#include "Motor.h"

#ifdef MOTOR_PRESENT

#if STEP_DIR_PIO == ON
  #define MOTOR_REFRESH_POSITION() synchronizePosition()
  #define MOTOR_BEGIN_CHANGE() beginCoordinateChange()
  #define MOTOR_END_CHANGE() endCoordinateChange()
#else
  #define MOTOR_REFRESH_POSITION() ((void)0)
  #define MOTOR_BEGIN_CHANGE() ((void)0)
  #define MOTOR_END_CHANGE() ((void)0)
#endif

Motor::Motor(uint8_t axisNumber, int8_t reverse) {
  this->axisNumber = axisNumber;
  this->reverse.valueDefault = reverse == ON;
}

bool Motor::init() {
  VF("MSG:"); V(axisPrefix); VLF("motor init");
  normalizedReverse = (bool)lround(reverse.value);
  return true;
}

// returns the specified axis parameter by name
AxisParameter* Motor::getParameterByName(const char* name) {
  for (int i = 1; i <= getParameterCount(); i++) {
    if (strcmp(getParameter(i)->name, name) == 0) { return getParameter(i); }
  }
  return &invalid;
}

// check if parameter is valid
bool Motor::parameterIsValid(AxisParameter* parameter, bool next) {
  const float value = next ? parameter->valueNv : parameter->value;

  if (isnan(value) || isinf(value)) return false;

  // reject nonsense bounds
  const float pmin = parameter->min;
  const float pmax = parameter->max;
  if (isnan(pmin) || isnan(pmax) || isinf(pmin) || isinf(pmax) || (pmax < pmin)) return false;

  if (value < pmin) return false;
  if (value > pmax) return false;

  if (parameter->type == AXP_POW2) {
    static constexpr float kIntEps = 1E-3F;

    // Value must be effectively integral
    const float vf = value;
    const int32_t vi = (int32_t)lroundf(vf);
    if (fabsf(vf - (float)vi) > kIntEps) return false;

    if (vi < 1 || vi > 256) return false;
    if ((vi & (vi - 1)) != 0) return false; // power of two check
  }

  return true;
}

// resets motor and target angular position in steps, also zeros backlash and index 
void Motor::resetPositionSteps(long value) {
  MOTOR_BEGIN_CHANGE();
  indexSteps    = 0;
  noInterrupts();
  motorSteps    = value;
  targetSteps   = value;
  backlashSteps = 0;
  interrupts();
  MOTOR_END_CHANGE();
}

// resets target position to the motor position
void Motor::resetTargetToMotorPosition() {
  MOTOR_BEGIN_CHANGE();
  noInterrupts();
  targetSteps = motorSteps;
  interrupts();
  MOTOR_END_CHANGE();
}

// get motor position in steps (including backlash)
long Motor::getMotorPositionSteps() {
  MOTOR_REFRESH_POSITION();
  noInterrupts();
  long steps = motorSteps + backlashSteps;
  interrupts();
  return steps;
}

// get instrument coordinate, in steps
long Motor::getInstrumentCoordinateSteps() {
  MOTOR_REFRESH_POSITION();
  long steps = ATOMIC_LOAD(motorSteps);
  return steps + indexSteps;
}

// set instrument coordinate, in steps
void Motor::setInstrumentCoordinateSteps(long value) {
  MOTOR_BEGIN_CHANGE();
  indexSteps = value - ATOMIC_LOAD(motorSteps);
  MOTOR_END_CHANGE();
}

// set instrument park coordinate, in steps
// should only be called when the axis is not moving
// nudge index so park lands on a stable cogging grid (multiple of 4*modulo steps)
void Motor::setInstrumentCoordinateParkSteps(long value, int modulo) {
  MOTOR_BEGIN_CHANGE();
  long priorLocationOffset = value - ATOMIC_LOAD(motorSteps);
  if (driverType == STEP_DIR) {
    if (modulo == OFF) modulo = 1;
    long steps = priorLocationOffset;
    steps -= modulo*2L;
    for (int l = 0; l < modulo*4; l++) { if (steps % (modulo*4L) == 0) break; steps++; }
    indexSteps = steps;
  } else setInstrumentCoordinateSteps(value);
  VF("MSG:"); V(axisPrefix); VF("setInstrumentCoordinateParkSteps at "); V(indexSteps); VF(" (was "); V(priorLocationOffset); VL(")");
  MOTOR_END_CHANGE();
}

// get target coordinate (with index), in steps
long Motor::getTargetCoordinateSteps() {
  MOTOR_REFRESH_POSITION();
  long steps = ATOMIC_LOAD(targetSteps) + indexSteps;
  return steps;
}

// set target coordinate (with index), in steps
void Motor::setTargetCoordinateSteps(long value) {
  MOTOR_BEGIN_CHANGE();
  noInterrupts();
  targetSteps = value - indexSteps;
  interrupts();
  MOTOR_END_CHANGE();
}

// set target park coordinate, in steps (taking into account stepper motor cogging when powered off)
// should only be called when the axis is not moving
void Motor::setTargetCoordinateParkSteps(long value, int modulo) {
  MOTOR_BEGIN_CHANGE();
  if (driverType == STEP_DIR) {
    if (modulo == OFF) modulo = 1;
    long steps = value - indexSteps;
    steps -= modulo*2L;
    for (int l = 0; l < modulo*4; l++) { if (steps % (modulo*4L) == 0) break; steps++; }
    noInterrupts();
    targetSteps = steps;
    interrupts();
  } else setTargetCoordinateSteps(value);
  VF("MSG:"); V(axisPrefix); VF("setTargetCoordinateParkSteps at "); V(targetSteps); VF(" (was "); V(value - indexSteps); VL(")");
  MOTOR_END_CHANGE();
}

// get backlash amount in steps
long Motor::getBacklashSteps() {
  uint16_t backlash = ATOMIC_LOAD(backlashAmountSteps);
  return (long)backlash;
}

// set backlash amount in steps
void Motor::setBacklashSteps(long value) {
  MOTOR_BEGIN_CHANGE();
  if (value < 0) value = 0;
  if (value > 65535) value = 65535;
  ATOMIC_STORE(backlashAmountSteps, (uint16_t)value);
  MOTOR_END_CHANGE();
}

// mark origin coordinate for autoGoto as current location
void Motor::markOriginCoordinateSteps() {
  MOTOR_REFRESH_POSITION();
  noInterrupts();
  originSteps = motorSteps;
  interrupts();
}

// distance to target in steps (+/-)
long Motor::getTargetDistanceSteps() {
  MOTOR_REFRESH_POSITION();
  noInterrupts();
  long dist = targetSteps - motorSteps;
  interrupts();
  return dist;
}

// distance to origin or target, whichever is closer, in steps
long Motor::getOriginOrTargetDistanceSteps() {
  MOTOR_REFRESH_POSITION();
  long steps = ATOMIC_LOAD(motorSteps);
  long distanceOrigin = labs(originSteps - steps);
  long distanceTarget = labs(targetSteps - steps);
  if (distanceOrigin < distanceTarget) return distanceOrigin; else return distanceTarget;
}

// returns 1 if distance to origin is closer else -1 if target is closer
int Motor::getRampDirection() {
  MOTOR_REFRESH_POSITION();
  long steps = ATOMIC_LOAD(motorSteps);
  long distanceOrigin = labs(originSteps - steps);
  long distanceTarget = labs(targetSteps - steps);
  if (distanceOrigin < distanceTarget) return 1; else return -1;
}

// set backlash frequency in steps per second
void Motor::setBacklashFrequencySteps(float frequency) {
  backlashFrequency = frequency;
}

// get the current direction of motion
Direction Motor::getDirection() {
  if (getFrequencySteps() != 0.0F) {
    if (step >= 1) return DIR_FORWARD;
    if (step <= -1) return DIR_REVERSE;
  }
  return DIR_NONE;
}

void Motor::disableBacklash() {
  MOTOR_BEGIN_CHANGE();
  noInterrupts();
  backlashAmountStepsStore = backlashAmountSteps;
  backlashAmountSteps = 0;
  motorSteps += backlashSteps;
  backlashStepsStore = backlashSteps;
  backlashSteps = 0;
  interrupts();
  MOTOR_END_CHANGE();
}

void Motor::enableBacklash() {
  MOTOR_BEGIN_CHANGE();
  noInterrupts();
  backlashSteps = backlashStepsStore;
  motorSteps -= backlashSteps;
  backlashAmountSteps = backlashAmountStepsStore;
  interrupts();
  backlashStepsStore = 0;
  backlashAmountStepsStore = 0;
  MOTOR_END_CHANGE();
}

#endif
