// -----------------------------------------------------------------------------------
// servo motor PID feedback

#include "Pid.h"

#ifdef SERVO_MOTOR_PRESENT

#if AXIS1_SERVO_FEEDBACK == PID || AXIS2_SERVO_FEEDBACK == PID || AXIS3_SERVO_FEEDBACK == PID || \
    AXIS4_SERVO_FEEDBACK == PID || AXIS5_SERVO_FEEDBACK == PID || AXIS6_SERVO_FEEDBACK == PID || \
    AXIS7_SERVO_FEEDBACK == PID || AXIS8_SERVO_FEEDBACK == PID || AXIS9_SERVO_FEEDBACK == PID

Pid::Pid(const float P, const float I, const float D) {
  this->P.valueDefault = P;
  this->I.valueDefault = I;
  this->D.valueDefault = D;
}

// initialize PID control and parameters
void Pid::init(uint8_t axisNumber, ServoControl *control) {
  if (ready) return;

  Feedback::init(axisNumber, control);
  ready = false;

  axisPrefix[5] = '0' + axisNumber;

  pid = new QuickPID(&control->in, &control->out, &control->set,
                     0, 0, 0,
                     QuickPID::pMode::PID_PMODE, QuickPID::dMode::PID_DMODE, QuickPID::iAwMode::PID_IMODE,
                     QuickPID::Action::direct);
  if (pid == nullptr) { DF("ERR:"); D(axisPrefix); DLF("couldn't allocate PID controller!"); return; }
  pid->SetSampleTimeUs(PID_SAMPLE_TIME_US);
  pid->Initialize();
  pid->SetMode(QuickPID::Control::automatic);
  ready = true;
}

// reset feedback control and parameters
void Pid::reset() {
  if (!ready) return;

  VF("MSG:"); V(axisPrefix); VLF("reset");
  control->out = 0;
  trackingSelected = false;
  selectTrackingParameters();
}

void Pid::setControlDirection(int8_t state) {
  if (!ready) return;

  if (state == ON) pid->SetControllerDirection(QuickPID::Action::reverse); else pid->SetControllerDirection(QuickPID::Action::direct);
}

void Pid::setControlRange(float controlRange) {
  if (!ready) return;

  VF("MSG:"); V(axisPrefix); VF("setting feedback range +/-"); VL(controlRange);
  pid->SetOutputLimits(-controlRange, controlRange);
}

// select PID param set for tracking
void Pid::selectTrackingParameters() {
  if (!ready) return;
  if (!trackingSelected) {
    VF("MSG:"); V(axisPrefix); VL("tracking selected");
    trackingSelected = true;
    pid->Reset();
    pid->Initialize(); // seed derivative history from the current measurement
    pid->SetOutputSum(0);
    applyTunings();
  }
}

// select PID param set for slewing
void Pid::selectSlewingParameters() {
  if (!ready) return;
  if (trackingSelected) {
    VF("MSG:"); V(axisPrefix); VL("slewing selected");
    trackingSelected = false;
    pid->Reset();
    pid->Initialize(); // seed derivative history from the current measurement
    pid->SetOutputSum(0);
    applyTunings();
  }
}

void Pid::applyTunings() {
  pid->SetTunings(P.value, I.value, D.value);
  lastP = P.value;
  lastI = I.value;
  lastD = D.value;
}

// variable PID params isn't used
void Pid::variableParameters(float percent) {
  UNUSED(percent);
}

#endif

#endif
