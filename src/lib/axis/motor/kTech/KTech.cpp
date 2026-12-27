// -----------------------------------------------------------------------------------
// axis ktech servo motor (designed for the MS4010v3)

#include "KTech.h"

#ifdef KTECH_MOTOR_PRESENT

#include <limits.h>

#include "../../../tasks/OnTask.h"
#include "../../../canPlus/CanPlus.h"

static KTechMotor *ktechMotorInstance[9];
IRAM_ATTR void moveKTechMotorAxis1() { ktechMotorInstance[0]->move(); }
IRAM_ATTR void moveKTechMotorAxis2() { ktechMotorInstance[1]->move(); }
IRAM_ATTR void moveKTechMotorAxis3() { ktechMotorInstance[2]->move(); }
IRAM_ATTR void moveKTechMotorAxis4() { ktechMotorInstance[3]->move(); }
IRAM_ATTR void moveKTechMotorAxis5() { ktechMotorInstance[4]->move(); }
IRAM_ATTR void moveKTechMotorAxis6() { ktechMotorInstance[5]->move(); }
IRAM_ATTR void moveKTechMotorAxis7() { ktechMotorInstance[6]->move(); }
IRAM_ATTR void moveKTechMotorAxis8() { ktechMotorInstance[7]->move(); }
IRAM_ATTR void moveKTechMotorAxis9() { ktechMotorInstance[8]->move(); }

void statusKTechMotorAxis1(uint8_t data[8], uint8_t len) { ktechMotorInstance[0]->requestStatusCallback(data, len); }
void statusKTechMotorAxis2(uint8_t data[8], uint8_t len) { ktechMotorInstance[1]->requestStatusCallback(data, len); }
void statusKTechMotorAxis3(uint8_t data[8], uint8_t len) { ktechMotorInstance[2]->requestStatusCallback(data, len); }
void statusKTechMotorAxis4(uint8_t data[8], uint8_t len) { ktechMotorInstance[3]->requestStatusCallback(data, len); }
void statusKTechMotorAxis5(uint8_t data[8], uint8_t len) { ktechMotorInstance[4]->requestStatusCallback(data, len); }
void statusKTechMotorAxis6(uint8_t data[8], uint8_t len) { ktechMotorInstance[5]->requestStatusCallback(data, len); }
void statusKTechMotorAxis7(uint8_t data[8], uint8_t len) { ktechMotorInstance[6]->requestStatusCallback(data, len); }
void statusKTechMotorAxis8(uint8_t data[8], uint8_t len) { ktechMotorInstance[7]->requestStatusCallback(data, len); }
void statusKTechMotorAxis9(uint8_t data[8], uint8_t len) { ktechMotorInstance[8]->requestStatusCallback(data, len); }

// constructor
KTechMotor::KTechMotor(uint8_t axisNumber, int8_t reverse, const KTechDriverSettings *Settings, bool useFastHardwareTimers)
                       :Motor(axisNumber, reverse) {
  if (axisNumber < 1 || axisNumber > 9) return;

  driverType = ODRIVER;

  sstrcpy(axisPrefix, " Axis_KTech, ");
  axisPrefix[5] = '0' + axisNumber;

  // the motor CAN ID is the axis number!
  canID = 0x140 + axisNumber;

  statusMode = Settings->status;

  if (axisNumber > 2) useFastHardwareTimers = false;
  this->useFastHardwareTimers = useFastHardwareTimers;

  // attach the function pointers to the callbacks
  ktechMotorInstance[this->axisNumber - 1] = this;
  switch (this->axisNumber) {
    case 1: callback = moveKTechMotorAxis1; break;
    case 2: callback = moveKTechMotorAxis2; break;
    case 3: callback = moveKTechMotorAxis3; break;
    case 4: callback = moveKTechMotorAxis4; break;
    case 5: callback = moveKTechMotorAxis5; break;
    case 6: callback = moveKTechMotorAxis6; break;
    case 7: callback = moveKTechMotorAxis7; break;
    case 8: callback = moveKTechMotorAxis8; break;
    case 9: callback = moveKTechMotorAxis9; break;
  }
}

bool KTechMotor::init() {
  if (ready) return true;
  if (!Motor::init()) return false;

  if (!canPlus.ready) {
    DF("ERR:"); D(axisPrefix); DLF("No CAN interface!");
    return false;
  }

  ready = true;
  enable(false);

  // start the motion timer
  VF("MSG:"); V(axisPrefix); VF("start task to synthesize motion... ");
  char timerName[] = "Ax_KTec";
  timerName[2] = axisNumber + '0';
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
    DF("ERR:"); D(axisPrefix); DLF("motor task allocation failed");
    ready = false;
    return false;
  }
 
  stopSyntheticMotion();

  // get ready for status messages
  if (statusMode == ON) {
    void (*statusCallback)(uint8_t[8], uint8_t) = nullptr;
    switch (this->axisNumber) {
      case 1: statusCallback = statusKTechMotorAxis1; break;
      case 2: statusCallback = statusKTechMotorAxis2; break;
      case 3: statusCallback = statusKTechMotorAxis3; break;
      case 4: statusCallback = statusKTechMotorAxis4; break;
      case 5: statusCallback = statusKTechMotorAxis5; break;
      case 6: statusCallback = statusKTechMotorAxis6; break;
      case 7: statusCallback = statusKTechMotorAxis7; break;
      case 8: statusCallback = statusKTechMotorAxis8; break;
      case 9: statusCallback = statusKTechMotorAxis9; break;
    }

    // Preserve successful registrations if a later startup step needs a retry.
    if (statusCallback && !statusCallbackRegistered)
      statusCallbackRegistered = canPlus.callbackRegisterMessage(canID, 0x9a, statusCallback);
    if (!statusCallbackRegistered) {
      DF("ERR:"); D(axisPrefix); DLF("status callback registration failed!");
      tasks.remove(taskHandle);
      taskHandle = 0;
      ready = false;
      return false;
    }
  }

  return true;
}

// low level reversal of axis directions
// \param state: OFF normal or ON to reverse
void KTechMotor::setReverse(int8_t state) {
  if (!ready) return;

  if (state == ON) {
    V("WRN:"); V(axisPrefix); VLF("axis reversal must be accomplished with hardware or KTech setup!");
  }
}

// sets motor enable on/off (if possible)
void KTechMotor::enable(bool state) {
  if (!ready || (state && (enabled || disablePending))) return;

  if (!state) enabled = false;

  stopSyntheticMotion();
  resetToTrackingBaseline();

  VF("MSG:"); V(axisPrefix); VF("driver powered "); VLF(state ? "up" : "down");

  // best-effort command (no ACK assumed)
  if (state) {
    static const uint8_t cmdOn[]  = "\x88\x00\x00\x00\x00\x00\x00\x00";
    enabled = canPlus.writePacket(canID, cmdOn, 8) == 1;
    if (!enabled) status.fault = true;
  } else {
    requestDisable();
  }
}

void KTechMotor::requestDisable() {
  // Stop commands bypass normal position/query pacing and never yield.
  static const uint8_t cmdOff[] = "\x80\x00\x00\x00\x00\x00\x00\x00";
  disablePending = canPlus.writePacket(canID, cmdOff, 8) != 1;
  if (disablePending) status.fault = true;
}

void KTechMotor::setInstrumentCoordinateSteps(long value) {
  Motor::setInstrumentCoordinateSteps(value);
}

// resets motor and target angular position in steps, also zeros backlash and index
void KTechMotor::resetPositionSteps(long value) {
  if (!ready) return;

  static const uint8_t cmd[] = "\x95\x00\x00\x00";
  canPlus.txWait();
  canPlus.beginPacket(canID);
  canPlus.write(cmd, 4);
  canPlus.write((uint8_t*)&value, 4);
  if (!canPlus.endPacket()) {
    // Keep local and driver coordinates aligned if the reset was not queued.
    status.fault = true;
    enable(false);
    return;
  }

  Motor::resetPositionSteps(value);
}

// set frequency (+/-) in steps per second negative frequencies move reverse in direction (0 stops motion)
void KTechMotor::setFrequencySteps(float frequency) {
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
  step = dir * stepSize;
  absStep = (int)labs(step); 
  interrupts();
}

float KTechMotor::getFrequencySteps() {
  if (!ready) return 0.0F;

  if (lastPeriod == 0) return 0;
  return (16000000.0F / lastPeriod) * absStep;
}

// set slewing state (hint that we are about to slew or are done slewing)
void KTechMotor::setSlewing(bool state) {
  if (!ready) return;

  isSlewing = state;
}

// updates PID and sets ktech position
void KTechMotor::poll() {
  if (!ready) return;

  // Retry a failed stop before sending any more queries or motion commands.
  if (disablePending) {
    requestDisable();
    return;
  }

  const unsigned long now = millis();

  // hard faults on loss of comms during motion
  if (statusMode == ON && enabled) {
    if (!hasHeartbeat(KTECH_STATUS_MS * 4U) || status.fault) {
      status.fault = true;
      enable(false);
      return;
    }
  }

  if (statusMode == ON && (now - lastStatusRequestTime) >= KTECH_STATUS_MS) {
    lastStatusRequestTime = now;
    static const uint8_t cmd[] = "\x9a\x00\x00\x00\x00\x00\x00\x00";
    canPlus.writePacket(canID, cmd, 8);
  }

  if (!enabled) return;

  if (now - lastSetPositionTime < CAN_SEND_RATE_MS) return;
  lastSetPositionTime = now;

  noInterrupts();
  #if KTECH_SLEW_DIRECT == ON
    long target = targetSteps + backlashSteps;
  #else
    long target = motorSteps + backlashSteps;
  #endif
  interrupts();

  if (lastTarget != target) {
    static const uint8_t cmd[] = "\xa3\x00\x00\x00";
    canPlus.txWait();
    canPlus.beginPacket(canID);
    canPlus.write(cmd, 4);
    canPlus.write((uint8_t*)&target, 4);
    if (canPlus.endPacket()) lastTarget = target;
  }
}

void KTechMotor::stopSyntheticMotion() {
  if (lastPeriod == 0 && step == 0 && absStep == 0) return;
  currentFrequency = 0.0F;
  lastPeriod = 0;
  noInterrupts();
  step = 0;
  absStep = 0;
  interrupts();
  if (taskHandle) tasks.setPeriodSubMicros(taskHandle, 0);
}

void KTechMotor::resetToTrackingBaseline() {
  noInterrupts();
  step = 0;
  absStep = 0;
  interrupts();

  currentFrequency = 0.0F;
  lastPeriod = 0;
  stepSize = 1;

  // force next poll() to send target
  lastTarget = LONG_MIN;
}

// sets dir as required and moves coord toward target at setFrequencySteps() rate
IRAM_ATTR void KTechMotor::move() {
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
}

void KTechMotor::updateStatus() {
  if (statusMode == OFF) return;
  if (millis() - lastStatusUpdateTime >= KTECH_STATUS_MS*4U) {
    status.outputA.shortToGround  = true;
    status.outputA.openLoad       = true;
    status.outputB.shortToGround  = true;
    status.outputB.openLoad       = true;
    status.overTemperatureWarning = true;
    status.overTemperature        = true;
    status.standstill             = true;
    status.fault                  = true;
    status.active                 = true;
  }
}

// update the associated driver status from CAN
void KTechMotor::requestStatusCallback(uint8_t data[8], uint8_t len) {
  if (statusMode == OFF || len < 8) return;

  uint8_t errorState = data[7];
  status.outputA.shortToGround  = false;
  status.outputA.openLoad       = false;
  status.outputB.shortToGround  = false;
  status.outputB.openLoad       = false;
  status.overTemperatureWarning = false;
  status.overTemperature        = bitRead(errorState, 3);
  status.standstill             = false;
  status.fault                  = bitRead(errorState, 0) || bitRead(errorState, 3);
  status.active                 = true;

  lastStatusUpdateTime          = millis();
  statusValid                   = true;
}

bool KTechMotor::hasHeartbeat(uint32_t maxAgeMs) const {
  if (!ready || statusMode == OFF) return false;

  const unsigned long now = millis();
  const unsigned long age = now - lastStatusUpdateTime;

  return statusValid && (age < maxAgeMs);
}

#endif
