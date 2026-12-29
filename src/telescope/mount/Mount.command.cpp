//--------------------------------------------------------------------------------------------------
// telescope mount control, commands

#include "Mount.h"

#ifdef MOUNT_PRESENT

#include "../../lib/tasks/OnTask.h"
#include "../../lib/nv/Nv.h"

#include "site/Site.h"
#include "coordinates/Transform.h"
#include "goto/Goto.h"
#include "guide/Guide.h"
#include "limits/Limits.h"
#include "park/Park.h"
#include "startupAuthority/StartupAuthority.h"

bool Mount::command(char *reply, char *command, char *parameter, bool *suppressFrame, bool *numericReply, CommandError *commandError) {
  PrecisionMode precisionMode = PM_HIGH;

  if (command[0] == 'G') {
    // :GA#       Get Mount Altitude
    //            Returns: sDD*MM# or sDD*MM'SS# (based on precision setting)
    // :GAH#      High precision
    //            Returns: sDD*MM'SS.SSS# (high precision)
    if (command[1] == 'A' && (parameter[0] == 0 || parameter[1] == 0)) {
      if (parameter[0] == 'H') precisionMode = PM_HIGHEST; else if (parameter[0] != 0) { *commandError = CE_PARAM_FORM; return true; }
      double a = getPosition(CR_MOUNT_ALT).a;
      #if AXIS1_SECTOR_GEAR == OFF && AXIS2_TANGENT_ARM == OFF
        if (guide.state == GU_HOME_GUIDE || guide.state == GU_HOME_GUIDE_ABORT) {
          Coordinate homePosition = home.getPosition(CR_MOUNT_ALT);
          homePosition.pierSide = PIER_SIDE_NONE;
          a = transform.mountToNative(&homePosition).a;
        }
      #endif
      convert.doubleToDms(reply, radToDeg(a), false, true, precisionMode);
      *numericReply = false;
    } else

    // :GD#       Get Mount Declination
    //            Returns: sDD*MM# or sDD*MM:SS# (based on precision setting)
    // :GDH#      Returns: sDD*MM:SS.SSS# (high precision)
    if (command[1] == 'D' && (parameter[0] == 0 || parameter[1] == 0)) {
      if (parameter[0] == 'H' || parameter[0] == 'e') precisionMode = PM_HIGHEST; else if (parameter[0] != 0) { *commandError = CE_PARAM_FORM; return true; }
      double d = getPosition().d;
      #if AXIS1_SECTOR_GEAR == OFF && AXIS2_TANGENT_ARM == OFF
        if (guide.state == GU_HOME_GUIDE || guide.state == GU_HOME_GUIDE_ABORT) {
          Coordinate homePosition = home.getPosition();
          homePosition.pierSide = PIER_SIDE_NONE;
          d = transform.mountToNative(&homePosition).d;
        }
      #endif
      // Stored float coordinates can round slightly beyond either celestial pole.
      double dDeg = radToDeg(d);
      if (dDeg > 90.0) dDeg = 90.0;
      else if (dDeg < -90.0) dDeg = -90.0;
      convert.doubleToDms(reply, dDeg, false, true, precisionMode);
      *numericReply = false;
    } else

    // :GR#       Get Mount Right Ascension
    //            Returns: HH:MM.T# or HH:MM:SS# (based on precision setting)
    // :GRH#      Returns: HH:MM:SS.SSSS# (high precision)
    if (command[1] == 'R' && (parameter[0] == 0 || parameter[1] == 0)) {
      if (parameter[0] == 'H' || parameter[0] == 'a') precisionMode = PM_HIGHEST; else if (parameter[0] != 0) { *commandError = CE_PARAM_FORM; return true; }
      double r = getPosition().r;
      #if AXIS1_SECTOR_GEAR == OFF && AXIS2_TANGENT_ARM == OFF
        if (guide.state == GU_HOME_GUIDE || guide.state == GU_HOME_GUIDE_ABORT) {
          Coordinate homePosition = home.getPosition();
          homePosition.pierSide = PIER_SIDE_NONE;
          r = transform.mountToNative(&homePosition).r;
        }
      #endif
      convert.doubleToHms(reply, radToHrs(r), false, precisionMode, true);
      *numericReply = false;
    } else

    // :GT#         Get tracking rate, 0.0 unless TrackingSidereal
    //              Returns: n.n# (OnStep returns more decimal places than LX200 standard)
    if (command[1] == 'T' && parameter[0] == 0)  {
      if (trackingState == TS_NONE) strcpy(reply,"0"); else sprintF(reply, "%0.5f", siderealToHz(trackingRate));
      *numericReply = false;
    } else 

    // :GX          OnStep extended command
    if (command[1] == 'X' && parameter[2] == 0)  {

      // :GX4[n]#   Get angles [n]
      //            (0 and 1) Returns instrument angle in: DDD:MM:SS#
      //            (2 and 3) Returns instrument angle in: n.nnnnnn#
      //            (4 and 5) Returns encoder angle in counts: n#
      if (parameter[0] == '4')  {
        *numericReply = false;
        switch (parameter[1]) {
          case '0': convert.doubleToDms(reply, radToDeg(axis1.getInstrumentCoordinate()), true, true, PM_HIGH); break;
          case '1': convert.doubleToDms(reply, radToDeg(axis2.getInstrumentCoordinate()), true, true, PM_HIGH); break; 
          case '2': sprintF(reply, "%0.6f", radToDeg(axis1.getInstrumentCoordinate())); break;
          case '3': sprintF(reply, "%0.6f", radToDeg(axis2.getInstrumentCoordinate())); break;
          case '4': sprintf(reply, "%ld", (long)axis1.motor->getEncoderCount()); break;
          case '5': sprintf(reply, "%ld", (long)axis2.motor->getEncoderCount()); break;
          default:  *numericReply = true; *commandError = CE_CMD_UNKNOWN;
        }
      } else

      // :GXE[m]#   Get mount setting
      //            Returns: n#
      if (parameter[0] == 'E')  {
        switch (parameter[1]) {
          case '4': sprintf(reply, "%ld", lround(axis1.getStepsPerMeasure()/RAD_DEG_RATIO)); *numericReply = false; break;
          case '5': sprintf(reply, "%ld", lround(axis2.getStepsPerMeasure()/RAD_DEG_RATIO)); *numericReply = false; break;
          case 'E': reply[0] = '0' + (MOUNT_COORDS - 1); *suppressFrame = true; *numericReply = false; break;
          case 'F': if (AXIS2_TANGENT_ARM != ON) *commandError = CE_0; break;
          case 'G': if (AXIS1_SECTOR_GEAR != ON) *commandError = CE_0; break;
          case 'M': sprintf(reply, "%d", (int)settings.mountType); *numericReply = false; break;
        default:
          return false;
        }
      } else

      // :GXFn#     Get frequency setting and workload
      //            Returns: Value
      if (parameter[0] == 'F')  {
        switch (parameter[1]) {
          case '3': sprintF(reply, "%0.6f", (axis1.getDirection() == DIR_FORWARD) ? axis1.getFrequencySteps() : -axis1.getFrequencySteps()); *numericReply = false; break;
          case '4': sprintF(reply, "%0.6f", (axis2.getDirection() == DIR_FORWARD) ? axis2.getFrequencySteps() : -axis2.getFrequencySteps()); *numericReply = false; break;
          case 'A': sprintf(reply, "%d%%", 50); *numericReply = false; break; // workload
          case 'F': // index position for Axis1
            sprintF(reply, "%0.6f", radToDeg(transform.instrumentToMount(axis1.getIndexPosition(), axis2.getIndexPosition()).a1));
            *numericReply = false;
          break;
          case 'G': // index position for Axis2
            sprintF(reply, "%0.6f", radToDeg(transform.instrumentToMount(axis1.getIndexPosition(), axis2.getIndexPosition()).a2));
            *numericReply = false;
          break;
        default:
          return false;
        }
      } else

      // :GXTD#     Get tracking rate offset Dec in arc-seconds/sidereal second
      //            Returns: n.nnnnnn#
      if (parameter[0] == 'T' && parameter[1] == 'D' && parameter[2] == 0) {
        sprintF(reply, "%0.8f", trackingRateOffsetDec*15.0F);
        *numericReply = false;
      } else

      // :GXTR#     Get tracking rate offset RA in arc-seconds/sidereal second
      //            Returns: n.nnnnnn#
      if (parameter[0] == 'T' && parameter[1] == 'R' && parameter[2] == 0) {
        sprintF(reply, "%0.8f", trackingRateOffsetRA*15.0F);
        *numericReply = false;
      } else return false;

    } else

    // :GZ#       Get Mount Azimuth
    //            Returns: DDD*MM# or DDD*MM'SS# (based on precision setting)
    // :GZH#      High precision
    //            Returns: DDD*MM'SS.SSS# (high precision)
    if (command[1] == 'Z' && (parameter[0] == 0 || parameter[1] == 0)) {
      if (parameter[0] == 'H') precisionMode = PM_HIGHEST; else if (parameter[0] != 0) { *commandError = CE_PARAM_FORM; return true; }
      double z = getPosition(CR_MOUNT_HOR).z;
      #if AXIS1_SECTOR_GEAR == OFF && AXIS2_TANGENT_ARM == OFF
        if (guide.state == GU_HOME_GUIDE || guide.state == GU_HOME_GUIDE_ABORT) {
          Coordinate homePosition = home.getPosition(CR_MOUNT_HOR);
          homePosition.pierSide = PIER_SIDE_NONE;
          z = transform.mountToNative(&homePosition).z;
        }
      #endif
      convert.doubleToDms(reply, NormalizeAzimuth(radToDeg(z)), true, false, precisionMode);
      *numericReply = false;
    } else return false;
  } else

  if (command[0] == 'S') {
    //  :ST[H.H]# Set Tracking Rate in Hz where 60.0 is the solar rate
    //            Return: 0 on failure
    //                    1 on success
    if (command[1] == 'T') {
      double f;
      if (!convert.atof2(parameter, &f)) *commandError = CE_PARAM_FORM; else
      if ((f >= 30.0 && f < 90.0) || fabs(f) < 0.1) {
        if (fabs(f) < 0.1) tracking(false); else {
          #if GOTO_FEATURE == ON
            if (park.state != PS_PARKED) {
              trackingRate = hzToSidereal(f);
              tracking(true);
            }
          #endif
        }
      } else *commandError = CE_PARAM_RANGE;
    } else

    //  :SEO#         Set coordinate origin for absolute encoders or mount coordinate memory
    //                Return: 0 on failure
    //                        1 on success
    if (command[1] == 'E' && parameter[0] == 'O' && parameter[1] == 0) {
      if (park.state == PS_PARKED) { *commandError = CE_PARKED; return true; }
      if (!mount.isTracking() && !mount.isSlewing()) {
        bool handled = false;

        #ifdef HAS_ABSOLUTE_ENCODER_SERVO
          handled = true;
          VLF("MSG: Mount, setting absolute encoder origin");

          #if AXIS1_ENCODER == SERIAL_BRIDGE && AXIS2_ENCODER == SERIAL_BRIDGE && defined(SERIAL_ENCODER)
            SERIAL_ENCODER.print(":SO#");
          #else
            // Keep the drives off until restart, including if calibration or storage fails.
            encoderOriginRestartRequired = true;
            enable(false);
            int32_t zero = (int32_t)axis1.motor->encoderZero();
            if (zero == ENCODER_ORIGIN_UNSET) { *commandError = CE_0; return true; }
            KvPartition::Status axis1Status = nv().kv().put("AXIS1_ENCODER_ORIGIN_V2", zero);
            if (axis1Status == KvPartition::Status::Ok) {
              V("MSG: Mount, absolute encoder saved AXIS1_ENCODER_ORIGIN_V2 "); V(zero); VLF(" to NV/EEPROM");
            } else {
              DLF("WRN: Mount, failed to save axis 1 encoder origin to NV");
              *commandError = CE_0;
            }

            zero = (int32_t)axis2.motor->encoderZero();
            if (zero == ENCODER_ORIGIN_UNSET) { *commandError = CE_0; return true; }
            KvPartition::Status axis2Status = nv().kv().put("AXIS2_ENCODER_ORIGIN_V2", zero);
            if (axis2Status == KvPartition::Status::Ok) {
              V("MSG: Mount, absolute encoder saved AXIS2_ENCODER_ORIGIN_V2 "); V(zero); VLF(" to NV/EEPROM");
            } else {
              DLF("WRN: Mount, failed to save axis 2 encoder origin to NV");
              *commandError = CE_0;
            }
          #endif

          #ifdef HAL_RESET
            if (*commandError == CE_NONE) {
              enable(false);
              VLF("MSG: Mount, flushing NV/EEPROM before reset...");
              bool flushOk = !nv().active().hasCommit() || nv().active().commit() == NvDevice::IoStatus::Ok;
              const uint32_t startMs = millis();
              const uint32_t timeoutMs = 5000;
              // The lower-priority NV service cannot run when this command yields.
              while (flushOk && !nv().active().commitDone() && (uint32_t)(millis() - startMs) < timeoutMs) {
                nv().poll();
                tasks.yield(1);
              }
              if (flushOk && nv().active().commitDone()) {
                VLF("MSG: Mount, resetting OnStep...");
                tasks.yield(1000);
                HAL_RESET();
              } else {
                DLF("WRN: Mount, NV flush failed/timed out; reset cancelled");
                *commandError = CE_0;
              }
            }
          #endif
        #endif

        #if MOUNT_COORDS_MEMORY == ON
          if (!handled && !hasAbsoluteEncoders()) {
            CommandError e = home.reset(true, true);
            if (e != CE_NONE) { *commandError = e; return true; }

            limits.enabled(site.isDateTimeReady() && startupAuthority.trusted());

            syncFromOnStepToEncoders = true;
            handled = true;

            VLF("MSG: Mount, setting mount coordinate memory origin");
          }
        #endif

        if (!handled) {
          *commandError = CE_0;
          DLF("MSG: Mount, origin setting failed; feature unavailable");
        }
      } else {
        *commandError = CE_0;
        DLF("MSG: Mount, origin setting failed; mount is moving");
      }
    } else

    if (command[1] == 'X') {
      if (parameter[2] != ',') { *commandError = CE_PARAM_FORM; return true; }

      // :SX4[m],[n]#   Set encoder axis [m] to value [n]
      //                Return: 0 on failure
      //                        1 on success
      if (parameter[0] == '4') {
        double d;
        static double encoderAxis1 = NAN;
        static double encoderAxis2 = NAN;

        switch (parameter[1]) {

          // stage encoder Axis1 value (depreciated)
          case '0':
            if (!convert.atof2(&parameter[3], &d)) { encoderAxis1 = NAN; *commandError = CE_PARAM_FORM; } else
            if (fabs(d) <= 360.0L) { encoderAxis1 = degToRad(d); } else { encoderAxis1 = NAN; *commandError = CE_PARAM_RANGE; }
          break;

          // stage encoder Axis2 value (depreciated)
          case '1':
            if (!convert.atof2(&parameter[3], &d)) { encoderAxis2 = NAN; *commandError = CE_PARAM_FORM; } else
            if (fabs(d) <= 360.0L) { encoderAxis2 = degToRad(d); } else { encoderAxis2 = NAN; *commandError = CE_PARAM_RANGE; }
          break;

          // sync from encoder values (depreciated)
          case '2':
            if (parameter[3] == '1' && parameter[4] == 0) {
              #if GOTO_FEATURE == ON
                CommandError e = goTo.validate();
                if (e != CE_NONE) { *commandError = e; return true; }
              #endif
              if (isnan(encoderAxis1) || isnan(encoderAxis2) || syncFromOnStepToEncoders) { *commandError = CE_0; return true; }
              *commandError = limits.validateInstrumentCoordinate(1, encoderAxis1, true);
              if (*commandError == CE_NONE) *commandError = limits.validateInstrumentCoordinate(2, encoderAxis2, true);
              if (*commandError != CE_NONE) return true;
              *commandError = limits.setInstrumentCoordinate(1, encoderAxis1, true);
              if (*commandError == CE_NONE) *commandError = limits.setInstrumentCoordinate(2, encoderAxis2, true);
              if (*commandError != CE_NONE) return true;
            }
          break;

          // allow sws to control sync mode
          case '3': syncFromOnStepToEncoders = false; break;

          // set and sync from encoder Axis1 and Axis2 values
          // append 'a' if both SWS encoder values are absolute and trusted
          case '4': {
            char *parameter2 = strchr(&parameter[3], ',');
            if (!parameter2) { encoderAxis1 = encoderAxis2 = NAN; *commandError = CE_PARAM_FORM; return true; }
            *parameter2++ = 0;
            size_t length2 = strlen(parameter2);
            bool absoluteAuthority = length2 > 0 && parameter2[length2 - 1] == 'a';
            if (absoluteAuthority) parameter2[length2 - 1] = 0;
            double axis1Value, axis2Value;
            bool valid1 = convert.atof2(&parameter[3], &axis1Value);
            bool valid2 = convert.atof2(parameter2, &axis2Value);
            parameter2[-1] = ',';
            if (absoluteAuthority) parameter2[length2 - 1] = 'a';
            if (!valid1 || !valid2) { encoderAxis1 = encoderAxis2 = NAN; *commandError = CE_PARAM_FORM; return true; }
            if (fabs(axis1Value) > 360.0L || fabs(axis2Value) > 360.0L) { encoderAxis1 = encoderAxis2 = NAN; *commandError = CE_PARAM_RANGE; return true; }
            encoderAxis1 = degToRad(axis1Value);
            encoderAxis2 = degToRad(axis2Value);

            #if GOTO_FEATURE == ON
              CommandError e = goTo.validate();              
              if (e != CE_NONE && e != CE_SLEW_ERR_IN_STANDBY && e != CE_SLEW_IN_SLEW) { *commandError = e; return true; }
            #endif

            if ( isnan(encoderAxis1) ||
                 isnan(encoderAxis2) ||
                 syncFromOnStepToEncoders ||
                 (goTo.state != GS_NONE && goTo.stage != GG_NEAR_DESTINATION_WAIT) ||
                 guide.state != GU_NONE) { *commandError = CE_0; return true; }

            *commandError = limits.validateInstrumentCoordinate(1, encoderAxis1, true);
            if (*commandError == CE_NONE) *commandError = limits.validateInstrumentCoordinate(2, encoderAxis2, true);
            if (*commandError != CE_NONE) return true;
            *commandError = limits.setInstrumentCoordinate(1, encoderAxis1, true);
            if (*commandError == CE_NONE) *commandError = limits.setInstrumentCoordinate(2, encoderAxis2, true);
            if (*commandError != CE_NONE) return true;
            if (absoluteAuthority) {
              captureNominalIndexPositions();
              startupAuthority.setTrusted(true);
              swsAbsoluteEncodersPresent = true;
              goTo.encodersPresent = true;
              VLF("MSG: Mount, sync from trusted paired absolute SWS encoders");
            }
          break; }

          default: *commandError = CE_CMD_UNKNOWN; break;
        }
      } else

      // :SXEM,[n]#   Set mount type (for next restart), 0 default or 5 Tracker
      //              Return: 0 on failure
      //                      1 on success
      if (parameter[0] == 'E' && parameter[1] == 'M') {
        int16_t mountType;
        if (!convert.atoi2(&parameter[3], &mountType)) *commandError = CE_PARAM_FORM; else
        if (mountType == 0 ||
            #if MOUNT_TRACKER == ON
              mountType == TRACKER ||
            #endif
            (mountType == GEM && AXIS1_WRAP == OFF) ||
            (mountType == FORK && AXIS1_WRAP == OFF) ||
            (mountType == ALTAZM && AXIS2_TANGENT_ARM == OFF)) {
          settings.mountType = mountType;
          nv().kv().put(nvKey, settings);
        } else *commandError = CE_PARAM_RANGE;
      } else

      // :SXTD,n.n#   Set tracking rate offset Dec in arc-seconds/sidereal second
      //              Return: 0 on failure
      //                      1 on success
      if (parameter[0] == 'T' && parameter[1] == 'D') {
        double f;
        if (!convert.atof2(&parameter[3], &f)) { *commandError = CE_PARAM_FORM; return true; }
        #if AXIS2_TANGENT_ARM == ON
          if (f != 0.0F) { *commandError = CE_0; return true; }
        #endif
        if (f < -1800.0F) f = -1800.0F;
        if (f > 1800.0F) f = 1800.0F;
        trackingRateOffsetDec = (float)(f/15.0);
        update();
      } else

      // :SXTR,n.n# Set tracking rate offset RA in arc-seconds/sidereal second
      //            Return: 0 failure, 1 success
      if (parameter[0] == 'T' && parameter[1] == 'R') {
        double f;
        if (!convert.atof2(&parameter[3], &f)) { *commandError = CE_PARAM_FORM; return true; }
        if (f < -1800.0F) f = -1800.0F;
        if (f > 1800.0F) f = 1800.0F;
        trackingRateOffsetRA = (float)(f/15.0);
        update();
      } else return false;

    } else return false;
  } else

  // T - Tracking Commands
  //
  // :TS#       Track rate solar    60Hz
  // :TK#       Track rate king     60.136Hz
  // :TL#       Track rate lunar    57.9Hz
  // :TQ#       Track rate sidereal 60.164Hz
  //
  // :T+#       Master sidereal clock faster by 0.02 Hertz (stored in EEPROM)
  // :T-#       Master sidereal clock slower by 0.02 Hertz (stored in EEPROM)
  // :TR#       Master sidereal clock reset (to calculated sidereal rate, stored in EEPROM)
  //            Returns: Nothing
  //
  // :Te#       Tracking enable
  // :Td#       Tracking disable
  //
  // :To#       Track full compensation on
  // :Tr#       Track refraction compensation on
  // :Tn#       Track compensation off
  // :T1#       Track dual axis off (disable Dec tracking on Eq mounts)
  // :T2#       Track dual axis on
  //            Return: 0 on failure
  //                    1 on success
  if (command[0] == 'T' && parameter[0] == 0) {
    if (command[1] == 'o') { settings.rc = RC_MODEL; } else
    if (command[1] == 'r') { settings.rc = RC_REFRACTION; } else
    if (command[1] == 'n') { settings.rc = RC_NONE; } else
    if (command[1] == '1') {
      if (settings.rc == RC_REFRACTION_DUAL) settings.rc = RC_REFRACTION; else
      if (settings.rc == RC_MODEL_DUAL) settings.rc = RC_MODEL;
    } else
    if (command[1] == '2') {
      #if AXIS2_TANGENT_ARM == ON
        *commandError = CE_0;
      #else
        if (settings.rc == RC_REFRACTION) settings.rc = RC_REFRACTION_DUAL; else
        if (settings.rc == RC_MODEL) settings.rc = RC_MODEL_DUAL;
      #endif
    } else
    if (command[1] == 'S') { trackingRate = hzToSidereal(SOLAR_RATE_HZ); } else
    if (command[1] == 'K') { trackingRate = hzToSidereal(KING_RATE_HZ); } else
    if (command[1] == 'L') { trackingRate = hzToSidereal(LUNAR_RATE_HZ); } else
    if (command[1] == 'Q') { trackingRate = hzToSidereal(SIDEREAL_RATE_HZ); } else
    if (command[1] == '+') { site.setSiderealPeriod(site.getSiderealPeriod() - hzToSubMicros(0.02F)); } else
    if (command[1] == '-') { site.setSiderealPeriod(site.getSiderealPeriod() + hzToSubMicros(0.02F)); } else
    if (command[1] == 'R') { site.setSiderealPeriod(SIDEREAL_PERIOD); } else
    if (command[1] == 'e') {
      #if GOTO_FEATURE == ON
        if (park.state != PS_PARKED) {
      #endif
      tracking(true);
      #if GOTO_FEATURE == ON
        } else *commandError = CE_PARKED;
      #endif
    } else
    if (command[1] == 'd') {
      tracking(false);
    } else *commandError = CE_CMD_UNKNOWN;

    if (!transform.isEquatorial()) {
      if (settings.rc == RC_MODEL) settings.rc = RC_MODEL_DUAL;
      if (settings.rc == RC_REFRACTION) settings.rc = RC_REFRACTION_DUAL;
    }

    if (*commandError == CE_NONE) {
      switch (command[1]) { case 'S': case 'K': case 'L': case 'Q': case '+': case '-': case 'R': *numericReply = false; }
      nv().kv().put(nvKey, settings);
      update();
    }
  } else

  //  $ - Set parameter
  // :$BD[n]#   Set Dec/Alt backlash in arc-seconds
  //            Return: 0 on failure
  //                    1 on success
  // :$BR[n]#   Set RA/Azm backlash in arc-seconds
  //            Return: 0 on failure
  //                    1 on success
  //        Set the Backlash values.  Units are arc-seconds
  if (command[0] == '$' && command[1] == 'B') {
    int16_t arcSecs;
    if (convert.atoi2((char*)&parameter[1], &arcSecs)) {
      if (arcSecs >= 0 && arcSecs <= 3600) {
        if (parameter[0] == 'D') {
          settings.backlash.axis2 = arcsecToRad(arcSecs);
          if (park.state != PS_PARKING) axis2.setBacklash(settings.backlash.axis2);
          nv().kv().put(nvKey, settings);
        } else
        if (parameter[0] == 'R') {
          settings.backlash.axis1 = arcsecToRad(arcSecs);
          if (park.state != PS_PARKING) axis1.setBacklash(settings.backlash.axis1);
          nv().kv().put(nvKey, settings);
        } else *commandError = CE_CMD_UNKNOWN;
      } else *commandError = CE_PARAM_RANGE;
    } else *commandError = CE_PARAM_FORM;
  } else

  //  % - Return parameter
  // :%BD#      Get Dec/Alt Antibacklash value in arc-seconds
  //            Return: n#
  // :%BR#      Get RA/Azm Antibacklash value in arc-seconds
  //            Return: n#
  if (command[0] == '%' && command[1] == 'B' && parameter[1] == 0) {
    if (parameter[0] == 'D') {
        int arcSec = round(radToArcsec(settings.backlash.axis2));
        if (arcSec < 0) arcSec = 0;
        if (arcSec > 3600) arcSec = 3600;
        sprintf(reply, "%d", arcSec);
        *numericReply = false;
    } else
    if (parameter[0] == 'R') {
        int arcSec = round(radToArcsec(settings.backlash.axis1));
        if (arcSec < 0) arcSec = 0;
        if (arcSec > 3600) arcSec = 3600;
        sprintf(reply, "%d", arcSec);
        *numericReply = false;
    } else *commandError = CE_CMD_UNKNOWN;
  } else return false;

  return true;
}

#endif
