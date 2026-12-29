//--------------------------------------------------------------------------------------------------
// telescope focuser control, commands

#include "Focuser.h"

#ifdef FOCUSER_PRESENT

#include "../../../lib/convert/Convert.h"
#include "../../../lib/axis/Axis.h"
#include <float.h>

extern Axis *axes[6];

// by default reply[80] == "", suppressFrame == false, numericReply == true, and commandError == CE_NONE
// return true if the command has been completely handled and no further command() will be called, or false if not
// for commands that are handled repeatedly commandError might contain CE_NONE or CE_1 to indicate success
// numericReply=true means boolean/numeric-style responses (e.g., CE_1/CE_0/errors) rather than a payload
bool Focuser::command(char *reply, char *command, char *parameter, bool *suppressFrame, bool *numericReply, CommandError *commandError) {
  if (!ready) return false;

  static int index = 0;

  // process any focuser axis commands
  for (int index = 0; index < FOCUSER_MAX; index++) {
    if (axes[index] != NULL) {
      if (axes[index]->command(reply, command, parameter, suppressFrame, numericReply, commandError)) return true;
    }
  }

  if (command[0] == 'h') {
    // :hP#       Moves focuser(s) to the park position
    //            Return: 0 on failure
    //                    1 on success
    if (command[1] == 'P' && parameter[0] == 0) {
      CommandError e = CE_NONE;
      for (int index = 0; index < FOCUSER_MAX; index++) {
        CommandError e1 = park(index);
        if (e1 != CE_NONE) e = e1;
      }
      if (e == CE_NONE) *commandError = CE_1; else { VF("MSG: Focusers, park error "); VL(e); *commandError = e; }
      return false;
    } else 

    // :hR#       Restore parked focuser(s) to operation
    //            Return: 0 on failure
    //                    1 on success
    if (command[1] == 'R' && parameter[0] == 0) {
      CommandError e = CE_NONE;
      for (int index = 0; index < FOCUSER_MAX; index++) {
        CommandError e1 = unpark(index);
        if (e1 != CE_NONE) e = e1;
      }
      if (e == CE_NONE) *commandError = CE_1; else { VF("MSG: Focusers, unpark error "); VL(e); *commandError = e; }
      return false;
    } else return false;
  } else

  if (command[0] == 'F' && command[1] == 'A') {
    // :FA#    Focuser Active?
    //            Return: 0 on failure (no focusers)
    //                    1 to 6 on success
    if (parameter[0] == 0) {
      if (active < 0 || axes[active] == NULL) { *commandError = CE_0; return true; }
      sprintf(reply, "%d", active + 1);
      *numericReply = false;
      *suppressFrame = true;
    } else

    // :FA[n]#    Select focuser where [n] = 1 to 6
    //            Return: 0 on failure
    //                    1 on success
    if (parameter[1] == 0) {
      int i = parameter[0] - '1';
      if (i >= 0 && i < FOCUSER_MAX && axes[i] != NULL) active = i; else *commandError = CE_PARAM_RANGE;
    } else return false;
  } else

  // :F[...]#   Use selected focuser (defaults to the first focuser)
  // :F1[...]#  Focuser #1 (Axis4)
  // :F2[...]#  Focuser #2 (Axis5)
  // :F3[...]#  Focuser #3 (Axis6)
  // :F4[...]#  Focuser #4 (Axis7)
  // :F5[...]#  Focuser #5 (Axis8)
  // :F6[...]#  Focuser #6 (Axis9)
  if (command[0] == 'F') {

    // check that the requested focuser is active
    int i = command[1] - '1';
    if (i >= 0 && i < 6 && parameter[0] != 0) {
      // if not active return false so other focuser devices may process the command
      if (axes[i] == NULL) return false;
      index = i;
      command[1] = parameter[0];
      char temp[32];
      strcpy(temp, &parameter[1]);
      strcpy(&parameter[0], temp);
    } else index = active;

    // check for no default focuser
    if (index < 0) { *commandError = CE_CMD_UNKNOWN; return true; }

    // check for commands that shouldn't have a parameter
    if (strchr("aTpIMtuQF1234+-GZHh", command[1]) && parameter[0] != 0) { *commandError = CE_PARAM_FORM; return true; }

    // get ready for commands that convert to microns or steps (these commands are upper-case for microns OR lower-case for steps)
    const float MicronsToSteps = axes[index]->getStepsPerMeasure();
    const float StepsToMicrons = MicronsToSteps != 0.0F ? (1.0F / MicronsToSteps) : 0.0F;
    float MicronsToUnits = 1.0F;
    float StepsToUnits  = StepsToMicrons;
    float UnitsToSteps  = MicronsToSteps;
    if (strchr("bdgimrs", command[1])) {
      MicronsToUnits = MicronsToSteps;
      StepsToUnits = 1.0F;
      UnitsToSteps = 1.0F;
    }

    // :Fa#       Get primary focuser
    //            Returns: 1 true if active
    if (command[1] == 'a') {
      // always return true
    } else

    // :FT#       Get status
    //            Returns: s#
    if (command[1] == 'T') {
      if (axes[index]->isSlewing()) strcpy(reply,"M"); else strcpy(reply,"S"); // [M] for moving or [S] for stopped
      char temp[2] = "0";
      temp[0] = '0' + getGotoRate(index);
      strcat(reply, temp); // [1] to [5] for 0.5x to 2x goto rate
      *numericReply = false;
    } else

    // :Fp#       Get mode
    //            Return: 0 for absolute
    //                    1 for pseudo absolute
    if (command[1] == 'p') {
      if (!isDC(index)) *commandError = CE_0;
    } else

    // :FI#       Get full in position (in microns or steps)
    //            Returns: n#
    if (toupper(command[1]) == 'I') {
      sprintf(reply, "%ld", lround(axes[index]->getLimitMin()*MicronsToUnits));
      *numericReply = false;
    } else

    // :FM#       Get max position (in microns or steps)
    //            Returns: n#
    if (toupper(command[1]) == 'M') {
      sprintf(reply, "%ld", lround(axes[index]->getLimitMax()*MicronsToUnits));
      *numericReply = false;
    } else

    // :Fe#       Get focuser temperature differential
    //            Returns: n# temperature in deg. C
    if (command[1] == 'e') {
      if (getTcfEnable(index)) sprintF(reply, "%3.1f", getTemperature() - getTcfT0(index)); else sprintF(reply, "%3.1f", 0.0);
      *numericReply = false;
    } else

    // :Ft#       Get focuser temperature
    //            Returns: n# temperature in deg. C
    if (command[1] == 't') {
      sprintF(reply, "%3.1f", getTemperature());
      *numericReply = false;
    } else

    // :Fu#       Get focuser microns per step
    //            Returns: n.n#
    if (command[1] == 'u') {
      sprintF(reply, "%7.5f", (MicronsToSteps != 0.0F) ? (1.0F/MicronsToSteps) : 0.0F);
      *numericReply = false;
    } else

    // :FB#       Get focuser backlash amount (in steps or microns)
    //            Return: n#
    if (toupper(command[1]) == 'B' && parameter[0] == 0) {
      sprintf(reply, "%ld", lround(getBacklashSteps(index)*StepsToUnits));
      *numericReply = false;
    } else

    // :FB[n]#    Set focuser backlash amount (in steps or microns)
    //            Return: 0 on failure
    //                    1 on success
    if (toupper(command[1]) == 'B') {
      int32_t value;
      if (!convert.atol2(parameter, &value)) *commandError = CE_PARAM_FORM; else {
        double steps = (double)value*UnitsToSteps;
        if (steps <= -0.5 || steps >= 10000.5) *commandError = CE_PARAM_RANGE; else
          *commandError = setBacklashSteps(index, lround(steps));
      }
    } else

    // :FC#       Get focuser temperature compensation coefficient in microns per °C)
    //            Return: n.n#
    if (command[1] == 'C' && parameter[0] == 0) {
      sprintF(reply, "%7.5f", getTcfCoef(index));
      *numericReply = false;
    } else

    // :FC[sn.n]# Set focuser temperature compensation coefficient in microns per °C (+ moves out as temperature falls)
    //            Return: 0 on failure
    //                    1 on success
    if (command[1] == 'C') {
      double value;
      if (!convert.atof2(parameter, &value) || value < -FLT_MAX || value > FLT_MAX) *commandError = CE_PARAM_FORM; else
      if (!setTcfCoef(index, (float)value)) *commandError = CE_PARAM_RANGE;
    } else

    // :Fc#       Get focuser temperature compensation enable status
    //            Return: 0 if disabled
    //                    1 if enabled
    if (command[1] == 'c' && parameter[0] == 0) {
      if (!getTcfEnable(index)) *commandError = CE_0;
    } else

    // :Fc[n]#    Enable/disable focuser temperature compensation where [n] = 0 or 1
    //            Return: 0 on failure
    //                    1 on success
    if (command[1] == 'c' && parameter[1] == 0) {
      if (parameter[0] != '0' && parameter[0] != '1') *commandError = CE_PARAM_RANGE; else
        *commandError = setTcfEnable(index, parameter[0] == '1');
    } else

    // :FD#       Get focuser temperature compensation deadband amount (in steps or microns)
    //            Return: n#
    if (toupper(command[1]) == 'D' && parameter[0] == 0) {
      sprintf(reply, "%ld", lround(getTcfDeadband(index)*StepsToUnits));
      *numericReply = false;
    } else

    // :FD[n]#    Set focuser temperature compensation deadband amount (in steps or microns)
    //            Return: 0 on failure
    //                    1 on success
    if (toupper(command[1]) == 'D') {
      int32_t value;
      if (!convert.atol2(parameter, &value)) *commandError = CE_PARAM_FORM; else {
        double steps = (double)value*UnitsToSteps;
        if (steps < 0.5 || steps >= 10000.5 || !setTcfDeadband(index, lround(steps))) *commandError = CE_PARAM_RANGE;
      }
    } else

    // :FP#       Get focuser DC Motor Power Level (in %)
    //            Returns: n#
    // :FP[n]#    Set focuser DC Motor Power Level (in %)
    //            Return: 0 on failure
    //                    1 on success
    if (command[1] == 'P') {
      if (isDC(index)) {
        if (parameter[0] == 0) {
          sprintf(reply, "%d",(int)getDcPower(index)); *numericReply = false; 
        } else {
          int32_t value;
          if (!convert.atol2(parameter, &value)) *commandError = CE_PARAM_FORM; else
          if (value < 0 || value > 100 || !setDcPower(index, (int)value)) *commandError = CE_PARAM_RANGE;
        }
      } else *commandError = CE_CMD_UNKNOWN;
    } else

    // :FQ#       Stop the focuser
    //            Returns: Nothing
    if (command[1] == 'Q') {
      if (axes[index]->isHoming()) {
        axes[index]->autoSlewAbort();
        homing[index] = true;
      } else axes[index]->autoSlewStop();
      *numericReply = false;
    } else

    // :F[n]#     Set focuser move or goto rate
    //            move rate where n = 1 for 1um/sec, 2 for 10um/sec, 3 for 100um/sec, 4 for 0.5x goto rate
    //            goto rate where n = 5 for 0.5x, 6 for 0.66x, 7 for 1x, 8 for 1.5x, 9 for 2x AXISn_SLEW_RATE_BASE_DESIRED
    //            Returns: Nothing
    if (command[1] >= '1' && command[1] <= '9') {
      if (strlen(parameter) == 0) {
        int v = command[1] - '0';
        if (v < 5) setMoveRate(index, v); else setGotoRate(index, v - 4);
      } else *commandError = CE_PARAM_FORM;
      *numericReply = false;
    } else

    // :FW#       Get focuser working slew rate
    //            goto rate in um/s
    //            Returns: n#
    if (command[1] == 'W') {
      sprintf(reply, "%d", settings[index].gotoRate);
      *numericReply = false;
    } else

    // :F+#       Move focuser in (toward objective)
    //            Returns: Nothing
    if (command[1] == '+') {
      *commandError = move(index, DIR_FORWARD);
      *numericReply = false;
    } else

    // :F-#       Move focuser out (away from objective)
    //            Returns: Nothing
    if (command[1] == '-') {
      *commandError = move(index, DIR_REVERSE);
      *numericReply = false;
    } else

    // :FG#       Get focuser current position (in microns or steps)
    //            Returns: sn#
    if (toupper(command[1]) == 'G') {
      sprintf(reply, "%ld", lround((axes[index]->getInstrumentCoordinateSteps() - tcfSteps[index])*StepsToUnits));
      *numericReply = false;
    } else

    // :FR[sn]#   Goto focuser target position relative (in microns or steps)
    //            Returns: Nothing
    if (toupper(command[1]) == 'R') {
      int32_t value;
      if (!convert.atol2(parameter, &value)) *commandError = CE_PARAM_FORM; else {
        double steps = (double)target[index] + (double)value*UnitsToSteps;
        if (steps < -2147483648.0 || steps >= 2147483648.0) *commandError = CE_PARAM_RANGE; else
          *commandError = gotoTarget(index, (long)steps);
      }
      *numericReply = false;
    } else

    // :FS[n]#    Goto focuser target position (in microns or steps)
    //            Return: 0 on failure
    //                    1 on success
    if (toupper(command[1]) == 'S') {
      int32_t value;
      if (!convert.atol2(parameter, &value)) *commandError = CE_PARAM_FORM; else {
        double steps = (double)value*UnitsToSteps;
        if (steps < -2147483648.0 || steps >= 2147483648.0) *commandError = CE_PARAM_RANGE; else
          *commandError = gotoTarget(index, (long)steps);
      }
    } else

    // :FZ#       Set focuser position as zero
    //            Returns: Nothing
    if (command[1] == 'Z') {
      *commandError = resetTarget(index, 0);
      *numericReply = false;
    } else

    // :FH#       Set focuser position as home
    //            Returns: Nothing
    if (command[1] == 'H') {
      *commandError = resetTarget(index, lround(getHomePosition(index)*MicronsToSteps));
      *numericReply = false;
    } else

    // :Fh#       Move focuser target position to home
    //            Returns: Nothing
    if (command[1] == 'h') {
      if (axes[index]->hasHomeSense()) {
        *commandError = moveHome(index);
      } else {
        *commandError = gotoTarget(index, lround(getHomePosition(index)*MicronsToSteps));
      }
      *numericReply = false;
    } else *commandError = CE_CMD_UNKNOWN;

  } else return false;

  return true;
}

#endif
