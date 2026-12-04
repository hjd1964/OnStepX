//--------------------------------------------------------------------------------------------------
// telescope mount control, commands

#include "Axis.h"

#ifdef MOTOR_PRESENT

#include "../../lib/nv/Nv.h"

#include "../convert/Convert.h"

extern AxesRevert revert;

bool Axis::command(char *reply, char *command, char *parameter, bool *suppressFrame, bool *numericReply, CommandError *commandError) {
  *suppressFrame = false;

  if (command[0] == 'G' && command[1] == 'X') {

    // :GXA[n],[p]# Get axis/motor/driver parameter
    //              Returns: Value
    if (parameter[0] == 'A' && parameter[1] >= '1' && parameter[1] <= '9' && parameter[2] == ',') {
      if (parameter[1] - '0' != axisNumber) return false;

      // return motor/driver name
      if (parameter[3] == 'M' && parameter[4] == 0) {
        strncpy(reply, motor->name(), 40);
        *numericReply = false;
        return true;
      }

      uint8_t parameterNumber;
      if (!convert.atoi2(&parameter[3], &parameterNumber) || parameterNumber > getParameterCount()) { *commandError = CE_PARAM_RANGE; return true; }

      // check if all axes are set to revert
      if (revert.all) { *commandError = CE_0; return true; }

      // check if this axis is set to revert
      if (getAxisRevert()) { *commandError = CE_0; return true; }

      // requesting parameter 0 returns the parameter count
      if (parameterNumber == 0) {
        sprintf(reply, "%d", (int)getParameterCount());
        *numericReply = false;
        return true;
      }

      // get parameter values
      double value = ((parameterNumber == 1) ? stepsPerMeasureValueNv : getParameter(parameterNumber)->valueNv);
      float min = getParameter(parameterNumber)->min;
      float max = getParameter(parameterNumber)->max;
      AxisParameterType type = getParameter(parameterNumber)->type;

      // convert to degrees if necessary
      if (getParameter(parameterNumber)->type == AXP_FLOAT_RAD) {
        value = radToDeg(value);
        min = radToDeg(min);
        max = radToDeg(max);
        type = AXP_FLOAT;
      }
      if (getParameter(parameterNumber)->type == AXP_FLOAT_RAD_INV) {
        value = degToRad(value);
        min = degToRad(min);
        max = degToRad(max);
        type = AXP_FLOAT;
      }

      char valueStr[24];
      sprintF(valueStr, "%1.3f", value);
      convert.stripNumericStr(valueStr);

      sprintf(reply, "%s,%ld,%ld,%d,%s", valueStr, lround(min), lround(max), (int)type, getParameter(parameterNumber)->name);

      *numericReply = false;
      return true;
    }

    #ifdef SERVO_MOTOR_PRESENT
      // :GXS[n]#   Get axis servo delta (in counts) and velocity
      //            Returns: Values
      if (parameter[0] == 'S' && parameter[2] == 0) {
        int index = parameter[1] - '1';
        if (index > 8) { *commandError = CE_PARAM_RANGE; return true; }
        if (index + 1 != axisNumber) return false; // command wasn't processed
        if (motor->driverType != SERVO) { *commandError = CE_CMD_UNKNOWN; return true; } // not a servo

        char temp[20];
        sprintF(temp, "%0.3f", ((ServoMotor*)motor)->velocityPercent);
        sprintf(reply, "%ld,%s", ((ServoMotor*)motor)->delta, temp);
        *numericReply = false;
      } else
    #endif

    // :GXSG[n]#   Get live StallGuard telemetry for axis [n]
    //             Returns: sg,trip,badMs,armed,latched
    if (parameter[0] == 'S' && parameter[1] == 'G' && parameter[3] == 0) {
      int index = parameter[2] - '1';
      if (index < 0 || index > 8) { *commandError = CE_PARAM_RANGE; return true; }
      if (index + 1 != axisNumber) return false; // command wasn't processed
      if (!motor->getStallGuardTelemetry(reply, 40)) { *commandError = CE_0; return true; }
      *numericReply = false;
      return true;
    } else

    // :GXU[n]#   Get stepper driver statUs for axis [n]
    //            Returns: Value
    if (parameter[0] == 'U' && parameter[2] == 0) {
      int index = parameter[1] - '1';
      if (index < 0 || index > 8) { *commandError = CE_PARAM_RANGE; return true; }
      if (index + 1 != axisNumber) return false; // command wasn't processed
      DriverStatus status = getStatus();
      if (status.active) {
        strcat(reply, status.standstill ? "ST," : ",");
        strcat(reply, status.outputA.openLoad ? "OA," : ",");
        strcat(reply, status.outputB.openLoad ? "OB," : ",");
        strcat(reply, status.outputA.shortToGround ? "GA," : ",");
        strcat(reply, status.outputB.shortToGround ? "GB," : ",");
        strcat(reply, status.overTemperature ? "OT," : ",");        // > 150C
        strcat(reply, status.overTemperatureWarning ? "PW," : ","); // > 120C
        strcat(reply, status.fault ? "GF" : "");
      } else { *commandError = CE_0; return true; }
      *numericReply = false;
    } else return false;
  } else

  if (command[0] == 'S' && command[1] == 'X') {

    // :SXA[n],R#           Revert axis/motor/driver parameters to default
    // :SXA[n],[p],nnnn.n#  Set axis/motor/driver parameter value
    if (parameter[0] == 'A' && parameter[2] == ',') {

      // check for axis settings enable/disable
      // :SXAC,0#   for run-time NV (EEPROM) axis settings
      // :SXAC,1#   for compile-time Config.h axis settings
      //            Return: 0 failure, 1 success
      if (parameter[1] == 'C') {
        if ((parameter[3] == '0' || parameter[3] == '1') && parameter[4] == 0) {
          AxesRevert nextRevert = revert;
          nextRevert.all = parameter[3] == '1';
          if (nv().kv().put(nvRevertKey, nextRevert) != KvPartition::Status::Ok) {
            *commandError = CE_0;
            return true;
          }
          revert = nextRevert;

          if (parameter[3] == '0') {
            VLF("MSG: Using Axes settings from NV (EEPROM)");
          } else {
            VLF("MSG: Using Axes settings from Config.h");
          }

          return true;
        } else { *commandError = CE_PARAM_RANGE; return false; }
      }

      // check for a valid axisNumber
      int index = parameter[1] - '1';
      if (index + 1 != axisNumber) return false;

      // check if all axes are set to revert
      if (revert.all) { *commandError = CE_0; return true; }

      // check if this axis is set to revert
      if (getAxisRevert()) { *commandError = CE_0; return true; }

      // :SXA[n],R# reverts this axis to defaults on next boot
      if (parameter[3] == 'R' && parameter[4] == 0) {
        const AxesRevert priorRevert = revert;
        setAxisRevert(true);
        if (nv().kv().put(nvRevertKey, revert) != KvPartition::Status::Ok) {
          revert = priorRevert;
          *commandError = CE_0;
        }
        return true;
      }

      // :SXA[n],[p],nnn.n#  Set axis/motor/driver parameter value
      // :SXA[n],[p],nnn.n#  :SXA1,14,12.5#
      char* valueStr = strchr(&parameter[3], ',');
      if (valueStr == NULL) { *commandError = CE_PARAM_FORM; return true; }
      // Parse only the parameter number, then restore the command before returning.
      *valueStr = 0;
      uint8_t parameterNumber;
      const bool validNumber = convert.atoi2(&parameter[3], &parameterNumber);
      *valueStr = ',';
      if (!validNumber || parameterNumber < 1 || parameterNumber > getParameterCount()) { *commandError = CE_PARAM_RANGE; return true; }
      double value;
      if (!convert.atof2(++valueStr, &value)) { *commandError = CE_PARAM_FORM; return true; }

      // convert to radians if necessary
      if (getParameter(parameterNumber)->type == AXP_FLOAT_RAD) value = degToRad(value);
      if (getParameter(parameterNumber)->type == AXP_FLOAT_RAD_INV) value = radToDeg(value);

      if (parameterIsValid(getParameter(parameterNumber), value, true)) {
        // Build the candidate record without changing the reported or active settings.
        AxisStoredSettings nvAxisSettings = {};
        nvAxisSettings.stepsPerMeasure = parameterNumber == 1 ? value : stepsPerMeasureValueNv;
        for (int i = 1; i <= getParameterCount(); i++) {
          nvAxisSettings.value[i - 1] = i == parameterNumber ? value : getParameter(i)->valueNv;
        }

        // write the settings to NV
        if (nv().kv().put(nvKey, nvAxisSettings) != KvPartition::Status::Ok) {
          *commandError = CE_0;
          return true;
        }

        getParameter(parameterNumber)->valueNv = value;
        if (parameterNumber == 1) stepsPerMeasureValueNv = value;

        // update immediate parameters now
        AxisParameterType type = getParameter(parameterNumber)->type;
        if (type == AXP_BOOLEAN_IMMEDIATE || type == AXP_INTEGER_IMMEDIATE || type == AXP_FLOAT_IMMEDIATE) {
          getParameter(parameterNumber)->value = value;
        }

      } else *commandError = CE_PARAM_RANGE;
    } else return false;
  } else return false;

  return true;
}

#endif
