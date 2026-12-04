// -----------------------------------------------------------------------------------
// axis servo KTech motor driver (designed for the MS4010v3 with 16bit encoder)

#include "KTech.h"

#ifdef SERVO_KTECH_PRESENT

#if !defined(CAN_PLUS) || CAN_PLUS == OFF
  #error "No KTECH motor CAN interface!"
#endif

#include "../../../../tasks/OnTask.h"
#include "../../../../canPlus/CanPlus.h"

ServoKTech *ktechServoInstance[9];
void requestKTechServoAxis1() { ktechServoInstance[0]->requestStatus(); }
void requestKTechServoAxis2() { ktechServoInstance[1]->requestStatus(); }
void requestKTechServoAxis3() { ktechServoInstance[2]->requestStatus(); }
void requestKTechServoAxis4() { ktechServoInstance[3]->requestStatus(); }
void requestKTechServoAxis5() { ktechServoInstance[4]->requestStatus(); }
void requestKTechServoAxis6() { ktechServoInstance[5]->requestStatus(); }
void requestKTechServoAxis7() { ktechServoInstance[6]->requestStatus(); }
void requestKTechServoAxis8() { ktechServoInstance[7]->requestStatus(); }
void requestKTechServoAxis9() { ktechServoInstance[8]->requestStatus(); }

void statusKTechServoAxis1(uint8_t data[8], uint8_t len) { ktechServoInstance[0]->requestStatusCallback(data, len); }
void statusKTechServoAxis2(uint8_t data[8], uint8_t len) { ktechServoInstance[1]->requestStatusCallback(data, len); }
void statusKTechServoAxis3(uint8_t data[8], uint8_t len) { ktechServoInstance[2]->requestStatusCallback(data, len); }
void statusKTechServoAxis4(uint8_t data[8], uint8_t len) { ktechServoInstance[3]->requestStatusCallback(data, len); }
void statusKTechServoAxis5(uint8_t data[8], uint8_t len) { ktechServoInstance[4]->requestStatusCallback(data, len); }
void statusKTechServoAxis6(uint8_t data[8], uint8_t len) { ktechServoInstance[5]->requestStatusCallback(data, len); }
void statusKTechServoAxis7(uint8_t data[8], uint8_t len) { ktechServoInstance[6]->requestStatusCallback(data, len); }
void statusKTechServoAxis8(uint8_t data[8], uint8_t len) { ktechServoInstance[7]->requestStatusCallback(data, len); }
void statusKTechServoAxis9(uint8_t data[8], uint8_t len) { ktechServoInstance[8]->requestStatusCallback(data, len); }

ServoKTech::ServoKTech(uint8_t axisNumber, const ServoSettings *Settings, float countsToStepsRatio)
                       :ServoDriver(axisNumber, NULL, Settings) {
  if (axisNumber < 1 || axisNumber > 9) return;

  strcpy(axisPrefix, " Axis_ServoKTech, ");
  axisPrefix[5] = '0' + axisNumber;

  // the motor CAN ID is the axis number!
  canID = 0x140 + axisNumber;

  this->countsToStepsRatio.valueDefault = countsToStepsRatio;

  ktechServoInstance[this->axisNumber - 1] = this;
  switch (this->axisNumber) {
    case 1: callback = requestKTechServoAxis1; break;
    case 2: callback = requestKTechServoAxis2; break;
    case 3: callback = requestKTechServoAxis3; break;
    case 4: callback = requestKTechServoAxis4; break;
    case 5: callback = requestKTechServoAxis5; break;
    case 6: callback = requestKTechServoAxis6; break;
    case 7: callback = requestKTechServoAxis7; break;
    case 8: callback = requestKTechServoAxis8; break;
    case 9: callback = requestKTechServoAxis9; break;
  }
}

bool ServoKTech::init(bool reverse) {
  // Velocity commands require CAN even when driver-status polling is disabled.
  if (!canPlus.ready) { DF("ERR:"); D(axisPrefix); DLF("no CAN interface!"); return false; }
  if (!ServoDriver::init(reverse)) return false;

  // automatically set fault status for known drivers
  status.active = statusMode != OFF;

  // get ready for status messages
  if (statusMode == ON) {

    if (!statusCallbackRegistered) {
      void (*statusCallback)(uint8_t data[8], uint8_t len) = nullptr;
      switch (this->axisNumber) {
        case 1: statusCallback = statusKTechServoAxis1; break;
        case 2: statusCallback = statusKTechServoAxis2; break;
        case 3: statusCallback = statusKTechServoAxis3; break;
        case 4: statusCallback = statusKTechServoAxis4; break;
        case 5: statusCallback = statusKTechServoAxis5; break;
        case 6: statusCallback = statusKTechServoAxis6; break;
        case 7: statusCallback = statusKTechServoAxis7; break;
        case 8: statusCallback = statusKTechServoAxis8; break;
        case 9: statusCallback = statusKTechServoAxis9; break;
      }
      if (!statusCallback || !canPlus.callbackRegisterMessage(canID, 0x9a, statusCallback)) {
        DF("ERR:"); D(axisPrefix); DLF("status callback registration failed!");
        return false;
      }
      statusCallbackRegistered = true;
    }

    if (!statusTaskHandle) {
      VF("MSG:"); V(axisPrefix); VF("start callback status request task (rate "); V(KTECH_STATUS_MS); VF("ms priority 7)... ");
      char name[] = "Ax_StaK";
      name[2] = axisNumber + '0';
      statusTaskHandle = tasks.add(KTECH_STATUS_MS, 0, true, 7, callback, name);
      if (statusTaskHandle) { VLF("success"); } else {
        DLF("FAILED!");
        return false;
      }
    }
  } else {
    VF("MSG:"); V(axisPrefix); VLF("no driver status");
  }

  return true;
}

// enable or disable the driver using the enable pin or other method
void ServoKTech::enable(bool state) {
  enabled = state;

  VF("MSG:"); V(axisPrefix); VF("powered ");

  static const uint8_t cmd[] = "\xa2\x00\x00\x00\x00\x00\x00\x00";
  canPlus.txWait();
  canPlus.writePacket(canID, cmd, 8);

  if (state) {
    static const uint8_t cmd[] = "\x88\x00\x00\x00\x00\x00\x00\x00";
    canPlus.txWait();
    canPlus.writePacket(canID, cmd, 8);
    VLF("up");
  } else {
    static const uint8_t cmd[] = "\x80\x00\x00\x00\x00\x00\x00\x00";
    canPlus.txWait();
    canPlus.writePacket(canID, cmd, 8);
    VLF("down");
  } 
  
  velocityRamp = 0.0F;
}

// velocity is in units of 0.01 deg/s
// so with an encoder of 65536 counts per turn into 360:1 reduction (65536 counts per degree) = a velocity of 36000 motor "steps"/s
float ServoKTech::setMotorVelocity(float velocity) {
  velocity = ServoDriver::setMotorVelocity(velocity);

  int32_t velocityNext = lroundf(velocity*countsToStepsRatio.value);
  if (reversed) velocityNext = -velocityNext;

  if (canPlus.txTryLock()) {
    static const uint8_t cmd[] = "\xa2\x00\x00\x00";
    canPlus.beginPacket(canID);
    canPlus.write(cmd, 4);
    canPlus.write((uint8_t*)&velocityNext, 4);
    canPlus.endPacket();
    velocityLast = velocityNext;
    canPlus.rxBurst(1000);
  }

  return velocity;
}

// request driver status from CAN
void ServoKTech::requestStatus() {
  static const uint8_t cmd[] = "\x9a\x00\x00\x00\x00\x00\x00\x00";
  if (canPlus.txTryLock()) canPlus.writePacket(canID, cmd, 8);
}

void ServoKTech::updateStatus() {
  // CAN callbacks decode the complete fault state, including errors that have
  // no counterpart in the generic short-circuit/temperature status fields.
  if (statusMode == ON) readStatus();
}

void ServoKTech::readStatus() {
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
  }
}

// update the associated driver status from CAN
void ServoKTech::requestStatusCallback(uint8_t data[8], uint8_t len) {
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
  lastStatusUpdateTime          = millis();
}

#endif
