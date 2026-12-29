//--------------------------------------------------------------------------------------------------
// telescope mount control, commands

#include "Goto.h"
#include <float.h>

#if defined(MOUNT_PRESENT)

#include "../../../lib/tasks/OnTask.h"
#include "../../../lib/nv/Nv.h"

#include "../site/Site.h"
#include "../Mount.h"
#include "../guide/Guide.h"
#include "../home/Home.h"
#include "../park/Park.h"
#include "../limits/Limits.h"
#include "../status/Status.h"

#if ALIGN_MAX_NUM_STARS > 1
#include "../coordinates/Align.bounds.h"

// Alignment hour angles are signed, unlike the unsigned RA/time parser.
static bool alignmentHourAngleToDouble(double *value, char *text) {
  bool negative = *text == '-';
  if (*text == '-' || *text == '+') text++;
  double hours;
  if (!convert.hmsToDouble(&hours, text, PM_HIGH)) return false;
  *value = negative ? -hours : hours;
  return true;
}
#endif

bool Goto::command(char *reply, char *command, char *parameter, bool *suppressFrame, bool *numericReply, CommandError *commandError) {
  PrecisionMode precisionMode = PM_HIGH;

  if (command[0] == 'A') {
    // :AW#       Align Write to EEPROM
    //            Returns: 1 on success
    if (command[1] == 'W' && parameter[0] == 0) {
      #if ALIGN_MAX_NUM_STARS > 1  
        if (transform.align.modelCalculating()) { *commandError = CE_SLEW_ERR_UNSPECIFIED; return true; }
        transform.align.modelWrite();
      #endif
    } else

    // :A?#       Align status
    //            Returns: mno#
    //            where m is the maximum number of alignment stars
    //                  n is the current alignment star (0 otherwise) note: this is always 1 greater than the number
    //                    of alignment stars accepted and so can range from '0' to ':' (':' = '0' + 10)
    //                  o is the last required alignment star when an alignment is in progress (0 otherwise)
    if (command[1] == '?' && parameter[0] == 0) {
      reply[0] = '0' + ALIGN_MAX_NUM_STARS;
      reply[1] = '0' + alignState.currentStar;
      reply[2] = '0' + alignState.lastStar;
      reply[3] = 0;
      *numericReply = false;
    } else

    // :A[n]#     Start Telescope Manual Alignment Sequence
    //            This is to initiate a n-star alignment for 1..MAX_NUM_ALIGN_STARS:
    //            1) Before calling this function, the telescope should be in the polar-home position
    //            2) Call this function with the # of align stars you'd like to use
    //            3) Set the target location (RA/Dec) to a bright star, etc. (not too near the NCP/SCP)
    //            4) Issue a goto command
    //            5) Center the star/object using the guide commands (as needed)
    //            6) Call :A+# command to accept the correction
    //            ( for two+ star alignment )
    //            7) Back to #3 above until done, except where possible choose at least one star on both meridian sides
    //            Return: 0 on failure
    //                    1 on success
    if (command[1] >= '1' && command[1] <= ALIGN_MAX_NUM_STARS + '0' && parameter[0] == 0) {
      if (park.state == PS_PARKED || park.state == PS_PARKING) {
        *commandError = CE_SLEW_ERR_IN_PARK;
        return true;
      }
      if (home.state == HS_HOMING) {
        *commandError = CE_SLEW_IN_MOTION;
        return true;
      }
      if (state != GS_NONE) {
        *commandError = CE_SLEW_IN_MOTION;
        return true;
      }
      // set current time and date before calling this routine
      #if ALIGN_AUTO_HOME == ON && GOTO_FEATURE == ON
        *commandError = home.requestWithReset(MOUNT_STARTUP_MODE != SA_STRICT);
        if (*commandError != CE_NONE) return true;
        if (home.state == HS_HOMING) {
          pendingAlignmentStars = command[1] - '0';
          return true;
        }
      #else
        *commandError = home.reset(true, false, false, MOUNT_STARTUP_MODE != SA_STRICT);
        if (*commandError != CE_NONE) return true;
      #endif
      // Starting a new alignment intentionally replaces the previous model.
      alignReset();
      mount.tracking(true);

      // start align...
      alignState.lastStar = command[1] - '0';
      alignState.currentStar = 1;
      VLF("MSG: Mount, align requested");
    } else

    // :A+#       Align accept target location
    //            Return: 0 on failure
    //                    1 on success
    if (command[1] == '+' && parameter[0] == 0) {
      if (alignActive()) {
        #if ALIGN_MAX_NUM_STARS > 1
          if (transform.align.modelCalculating()) { *commandError = CE_SLEW_ERR_UNSPECIFIED; return true; }
        #endif
        CommandError e = alignAddStar();
        if (e != CE_NONE) {
          if (e != CE_SLEW_IN_MOTION && e != CE_SLEW_ERR_IN_PARK) {
            alignState.lastStar = 0;
            alignState.currentStar = 0;
          }
          *commandError = e;
          DLF("ERR: Mount, failed to add align point");
        } else { VLF("MSG: Mount, align point added"); }
      } else *commandError = CE_ALIGN_NOT_ACTIVE;
    } else *commandError = CE_CMD_UNKNOWN;
  } else

  //  C - Sync Control
  // :CS#       Synchonize the telescope with the current right ascension and declination coordinates
  //            Returns: Nothing (Sync's fail silently)
  // :CM#       Synchonize the telescope with the current database object (as above)
  //            Returns: "N/A#" on success, "En#" on failure where n is the error code per the :MS# command
  if (command[0] == 'C' && (command[1] == 'S' || command[1] == 'M') && parameter[0] == 0) {
    CommandError e;

    if (alignActive()) {
      #if ALIGN_MAX_NUM_STARS > 1
        if (transform.align.modelCalculating()) {
          e = CE_SLEW_ERR_UNSPECIFIED;
        } else
      #endif
      {
        e = alignAddStar(true);
        if (e != CE_NONE) {
          if (e != CE_SLEW_IN_MOTION && e != CE_SLEW_ERR_IN_PARK) {
            alignState.lastStar = 0;
            alignState.currentStar = 0;
          }
          DLF("ERR: Mount, failed to add align point");
        } else { VLF("MSG: Mount, align point added"); }
      }
    } else {
      Coordinate before = mount.getMountPosition(CR_MOUNT);
      PierSideSelect pps = settings.preferredPierSide;
      if (!mount.isHome() && PIER_SIDE_SYNC_CHANGE_SIDES == OFF) pps = PSS_SAME_ONLY;
      e = requestSync(gotoTarget, pps);
      Coordinate after = mount.getMountPosition(CR_MOUNT);
      if (before.pierSide != PIER_SIDE_NONE && before.pierSide != after.pierSide) mountStatus.soundAlert();
    }
    if (e != CE_NONE) *commandError = e;

    if (command[1] == 'M') {
      if (e == CE_NONE) strcpy(reply, "N/A"); else
      if (e >= CE_SLEW_ERR_BELOW_HORIZON && e <= CE_SLEW_ERR_UNSPECIFIED) {
        strcpy(reply, "E0");
        reply[1] = (char)(e - CE_SLEW_ERR_BELOW_HORIZON) + '1';
      } else {
        DF("ERR: Mount, sync unspecified error occured ("); D(e); DLF(")");
        strcpy(reply, "E9");
      }
    }
    *numericReply = false;
  } else

  //  D - Distance Bars
  // :D#        Return: "\0x7f#" if the mount is moving, otherwise "#".
  if (command[0] == 'D' && command[1] == 0) {
    if (goTo.state == GS_GOTO) {
      reply[0] = (char)127;
      reply[1] = 0;
    } else {
      reply[0] = '#';
      reply[1] = 0;
      *suppressFrame = true;
    }
    *numericReply = false;
  } else

  if (command[0] == 'G') {
    // :Gr#       Get target Right Ascension
    //            Returns: HH:MM.T# or HH:MM:SS (based on precision setting)
    // :GrH#      Returns: HH:MM:SS.SSSS# (high precision)
    if (command[1] == 'r' && (parameter[0] == 0 || parameter[1] == 0)) {
      if (parameter[0] == 'H' || parameter[0] == 'a') precisionMode = PM_HIGHEST; else if (parameter[0] != 0) { *commandError = CE_PARAM_FORM; return true; }
      convert.doubleToHms(reply, radToHrs(gotoTarget.r), false, precisionMode, true);
      *numericReply = false;
    } else

    // :Gd#       Get target Declination
    //            Returns: HH:MM.T# or HH:MM:SS (based on precision setting)
    // :GdH#      High precision
    //            Returns: HH:MM:SS.SSS# (high precision)
    if (command[1] == 'd' && (parameter[0] == 0 || parameter[1] == 0)) {
      if (parameter[0] == 'H' || parameter[0] == 'e') precisionMode = PM_HIGHEST; else if (parameter[0] != 0) { *commandError = CE_PARAM_FORM; return true; }
      // Stored float coordinates can round slightly beyond either celestial pole.
      double dDeg = radToDeg(gotoTarget.d);
      if (dDeg > 90.0) dDeg = 90.0;
      else if (dDeg < -90.0) dDeg = -90.0;
      convert.doubleToDms(reply, dDeg, false, true, precisionMode);
      *numericReply = false;
    } else

    // :Gal#      Get target Altitude
    //            Returns: sDD*MM# or sDD*MM'SS# (based on precision setting)
    // :GaH#      High precision
    //            Returns: sDD*MM'SS.SSS# (high precision)
    if (command[1] == 'a' && (parameter[0] == 'H' || parameter[0] == 'l') && parameter[1] == 0) {
      if (parameter[0] == 'H') precisionMode = PM_HIGHEST;
      convert.doubleToDms(reply, radToDeg(gotoTarget.a), false, true, precisionMode);
      *numericReply = false;
    } else

    // :Gz#       Get target Azimuth
    //            Returns: DDD*MM# or DDD*MM'SS# (based on precision setting)
    // :GzH#      High precision
    //            Returns: DDD*MM'SS.SSS# (high precision)
    if (command[1] == 'z' ) {
      if (parameter[0] == 'H' && parameter[1] == 0) precisionMode = PM_HIGHEST; else if (parameter[0] != 0) { *commandError = CE_PARAM_FORM; return true; }
      convert.doubleToDms(reply, radToDeg(gotoTarget.z), true, false, precisionMode);
      *numericReply = false;
    } else

    if (command[1] == 'X' && parameter[2] == 0)  {
      #if ALIGN_MAX_NUM_STARS > 1
        // :GX0[n]#   Get align setting [n]
        //            Returns: Value
        if (parameter[0] == '0')  {
          static int star = 0;
          *numericReply = false;
          if (parameter[1] >= 'A' && parameter[1] <= 'E' && star >= ALIGN_MAX_NUM_STARS) {
            *numericReply = true;
            *commandError = CE_PARAM_RANGE;
            return true;
          }
          switch (parameter[1]) {
            case '0': sprintf(reply, "%ld",(long)round((radToArcsec(transform.align.model.ax1Cor)))); break; // ax1Cor
            case '1': sprintf(reply, "%ld",(long)round((radToArcsec(transform.align.model.ax2Cor)))); break; // ax2Cor
            case '2': sprintf(reply, "%ld",(long)round((radToArcsec(transform.align.model.altCor)))); break; // altCor
            case '3': sprintf(reply, "%ld",(long)round((radToArcsec(transform.align.model.azmCor)))); break; // azmCor
            case '4': sprintf(reply, "%ld",(long)round((radToArcsec(transform.align.model.doCor))));  break; // doCor
            case '5': sprintf(reply, "%ld",(long)round((radToArcsec(transform.align.model.pdCor))));  break; // pdCor
            case '6': if (transform.mountType == FORK || transform.mountType == ALTAZM)                     // ffCor
              sprintf(reply, "%ld",(long)(round(radToArcsec(transform.align.model.dfCor)))); else sprintf(reply, "%ld",(long)(0));
            break;
            case '7': if (transform.mountType != FORK && transform.mountType != ALTAZM)                     // dfCor
              sprintf(reply, "%ld",(long)(round(radToArcsec(transform.align.model.dfCor)))); else sprintf(reply, "%ld",(long)(0));
            break;
            case '8': sprintf(reply, "%ld",(long)(round(radToArcsec(transform.align.model.tfCor)))); break;  // tfCor
            case 'a': sprintf(reply, "%ld",(long)(round(radToDeg(transform.align.model.hcp)))); break;       // hcp
            case 'b': sprintf(reply, "%ld",(long)(round(radToArcsec(transform.align.model.hca)))); break;    // hca
            case 'c': sprintf(reply, "%ld",(long)(round(radToDeg(transform.align.model.dcp)))); break;       // dcp
            case 'd': sprintf(reply, "%ld",(long)(round(radToArcsec(transform.align.model.dca)))); break;    // dca
            // number of stars, reset to first star
            case '9': { int n = 0; if (alignState.currentStar > alignState.lastStar) n = alignState.lastStar; sprintf(reply, "%ld",(long)(n)); star = 0; } break;
            case 'A': { convert.doubleToHms(reply,radToHrs(transform.align.actual[star].h),true,PM_HIGH); } break;
            case 'B': { convert.doubleToDms(reply,radToDeg(transform.align.actual[star].d),false,true,PM_HIGH); } break;
            case 'C': { convert.doubleToHms(reply,radToHrs(transform.align.mount[star].h),true,PM_HIGH); } break;
            case 'D': { convert.doubleToDms(reply,radToDeg(transform.align.mount[star].d),false,true,PM_HIGH); } break;
            // pier side (and increment n)
            case 'E': sprintf(reply, "%ld",(long)(transform.align.mount[star].side)); star++; break;
            default: *numericReply = true; *commandError = CE_CMD_UNKNOWN;
          }
        } else
      #endif

      // :GX9[n]#   Get setting [n]
      //            Returns: Value
      if (parameter[0] == '9')  {
        switch (parameter[1]) {
          // current rate in us/step
          case '2': sprintF(reply, "%0.3f", settings.usPerStepCurrent); break;
          // default base rate in us/step
          case '3': sprintF(reply, "%0.3f", usPerStepBase); break;
          // pierSide 0 = None, 1 = East, 2 = West (with suffix 'N' if meridian flips are disabled)
          case '4': sprintf(reply, "%d%s", (int)mount.getMountPosition().pierSide, (!transform.meridianFlips)?" N":""); break;
          // autoMeridianFlip
          case '5': sprintf(reply, "%d", (int)isAutoFlipEnabled()); break;
          // preferred pier side
          case '6': reply[0] = transform.meridianFlips ? "EWBA"[settings.preferredPierSide - 1] : 'E'; reply[1] = 0; break;
          // current step rate in deg/s
          case '7': sprintF(reply, "%0.1f", (1000000.0F/settings.usPerStepCurrent)/degToRadF(axis1.getStepsPerMeasure())); break;
          // fastest step rate in us/step
          case '9': sprintF(reply, "%0.3f",usPerStepLowerLimit()); break;
          default: return false;
        }
       *numericReply = false;
      } else return false;
    } else return false;
  } else

  if (command[0] == 'M') {
    // :MA#       Goto the target Alt and Az
    //            Returns: 0..9, see :MS#
    if (command[1] == 'A' && parameter[0] == 0) {
      transform.horToEqu(&gotoTarget);
      transform.hourAngleToRightAscension(&gotoTarget, true);
      CommandError e = request(gotoTarget, settings.preferredPierSide);
      strcpy(reply,"0");
      if (e >= CE_SLEW_ERR_BELOW_HORIZON && e <= CE_SLEW_ERR_UNSPECIFIED) reply[0] = (char)(e - CE_SLEW_ERR_BELOW_HORIZON) + '1';
      if (e == CE_NONE) reply[0] = '0';
      *numericReply = false;
      *suppressFrame = true;
      *commandError = e;
    } else

    // :MD#       Goto Destination pier side for the Target Object
    //            Returns:
    //              0=destination is East of the pier
    //              1=destination is West of the pier
    //              2=destination is Unknown
    if (command[1] == 'D' && parameter[0] == 0) {
      Coordinate coords = gotoTarget;
      coords.pierSide = PIER_SIDE_NONE;
      transform.nativeToMount(&coords);
      Coordinate previewTarget;
      CommandError e = setTarget(&coords, settings.preferredPierSide, true, TargetFrame::ObservedSky, &previewTarget);
      strcpy(reply, "2");
      if (e == CE_NONE && previewTarget.pierSide == PIER_SIDE_EAST) reply[0] = '0';
      if (e == CE_NONE && previewTarget.pierSide == PIER_SIDE_WEST) reply[0] = '1';
      *numericReply = false;
      *suppressFrame = true;
      *commandError = e;
    } else

    //  :MN#   Goto current RA/Dec but opposite Pier side (within meridian limit overlap)
    //  :MNe#  Goto current RA/Dec but East of the Pier (within meridian limit overlap)
    //  :MNw#  Goto current RA/Dec but West of the Pier (within meridian limit overlap)
    //         Returns: 0..9, see :MS#
    if (command[1] == 'N') {
      if (transform.meridianFlips) {
        Coordinate newTarget = mount.getPosition();
        CommandError e = CE_NONE;

        if (parameter[0] == 0) {
          parameter[1] = 0;
          if (newTarget.pierSide == PIER_SIDE_EAST) parameter[0] = 'w'; else
          if (newTarget.pierSide == PIER_SIDE_WEST) parameter[0] = 'e'; else e = CE_SLEW_ERR_UNSPECIFIED;
        }

        if (e != CE_SLEW_ERR_UNSPECIFIED) {
          if (parameter[0] == 'e' && parameter[1] == 0) e = request(newTarget, PSS_EAST_ONLY); else
          if (parameter[0] == 'w' && parameter[1] == 0) e = request(newTarget, PSS_WEST_ONLY); else e = CE_CMD_UNKNOWN;
        }

        if (e != CE_CMD_UNKNOWN) {
          if (e >= CE_SLEW_ERR_BELOW_HORIZON && e <= CE_SLEW_ERR_UNSPECIFIED) reply[0] = (char)(e - CE_SLEW_ERR_BELOW_HORIZON) + '1';
          if (e == CE_NONE) reply[0] = '0';
          reply[1] = 0;
          *numericReply = false;
          *suppressFrame = true;
        }
        *commandError = e;
      } else *commandError = CE_CMD_UNKNOWN;
    } else

    // :MP#       Goto the Current Position for Polar Align
    //            Returns: 0..9, see :MS#
    if (command[1] == 'P' && parameter[0] == 0) {
      if (transform.isEquatorial()) {
        Coordinate newTarget = mount.getPosition();
        CommandError e = validate();
        if (e == CE_NONE) e = limits.validateTarget(&newTarget, true);
        if (e == CE_NONE) {
          #if ALIGN_MAX_NUM_STARS > 1
            transform.align.model.altCor = 0.0;
            transform.align.model.azmCor = 0.0;
          #endif
          e = request(newTarget, PSS_SAME_ONLY);
        }
        if (e >= CE_SLEW_ERR_BELOW_HORIZON && e <= CE_SLEW_ERR_UNSPECIFIED) reply[0] = (char)(e - CE_SLEW_ERR_BELOW_HORIZON) + '1';
        if (e == CE_NONE) reply[0] = '0';
        reply[1] = 0;
        *numericReply = false;
        *suppressFrame = true;
        *commandError = e;
      } else *commandError = CE_CMD_UNKNOWN;
    } else

    // :MS#       Goto the Target Object
    //            Returns:
    //              0=goto is possible
    //              1=below the horizon limit
    //              2=above overhead limit
    //              3=controller in standby
    //              4=mount is parked or parking
    //              5=goto in progress
    //              6=outside limits
    //              7=hardware fault
    //              8=already in motion
    //              9=unspecified error
    if (command[1] == 'S' && parameter[0] == 0) {
      CommandError e = request(gotoTarget, settings.preferredPierSide);
      strcpy(reply,"0");
      if (e >= CE_SLEW_ERR_BELOW_HORIZON && e <= CE_SLEW_ERR_UNSPECIFIED) reply[0] = (char)(e - CE_SLEW_ERR_BELOW_HORIZON) + '1';
      if (e == CE_NONE) reply[0] = '0';
      *numericReply = false;
      *suppressFrame = true;
      *commandError = e;
    } else return false;
  } else

  if (command[0] == 'S') {
    //  :Sr[HH:MM.T]# or :Sr[HH:MM:SS]# or :Sr[HH:MM:SS.SSSS]#
    //            Set Target Right Ascension
    //            Return: 0 on failure
    //                    1 on success
    if (command[1] == 'r') {
      if (!convert.hmsToDouble(&gotoTarget.r, parameter)) *commandError = CE_PARAM_RANGE; else
      gotoTarget.r = hrsToRad(gotoTarget.r);
    } else

    //  :Sd[sDD*MM]# or :Sd[sDD*MM:SS]# or :Sd[sDD*MM:SS.SSS]#
    //            Set Target Declination
    //            Return: 0 on failure
    //                    1 on success
    if (command[1] == 'd') {
      if (!convert.dmsToDouble(&gotoTarget.d, parameter, true)) *commandError = CE_PARAM_RANGE; else
      gotoTarget.d = degToRad(gotoTarget.d);
    } else

    //  :Sa[sDD*MM]# or :Sa[sDD*MM'SS]# or :Sa[sDD*MM'SS.SSS]#
    //            Set Target Altitude
    //            Return: 0 on failure
    //                    1 on success
    if (command[1] == 'a') {
      if (!convert.dmsToDouble(&gotoTarget.a, parameter, true)) *commandError = CE_PARAM_RANGE; else
      gotoTarget.a = degToRad(gotoTarget.a);
    } else

    //  :Sz[DDD*MM]# or :Sz[DDD*MM'SS]# or :Sz[DDD*MM'SS.SSS]#
    //            Set Target Azmuith
    //            Return: 0 on failure
    //                    1 on success
    if (command[1] == 'z') {
      if (!convert.dmsToDouble(&gotoTarget.z, parameter, false)) *commandError = CE_PARAM_RANGE; else
      gotoTarget.z = degToRad(gotoTarget.z);
    } else

    if (command[1] == 'X') {
      if (parameter[2] != ',') { *commandError = CE_PARAM_FORM; return true; }

      #if ALIGN_MAX_NUM_STARS > 1
        // :SX0[m],[n]#   Set align model coefficient [m] to value [n]
        //                Return: 0 on failure
        //                        1 on success
        if (parameter[0] == '0') {
          if (state != GS_NONE || park.state == PS_PARKING || home.state == HS_HOMING || mount.isSlewing()) {
            *commandError = CE_SLEW_IN_MOTION;
            return true;
          }
          if (transform.align.modelCalculating()) { *commandError = CE_SLEW_ERR_UNSPECIFIED; return true; }
          static int star;
          if (parameter[1] >= 'A' && parameter[1] <= 'E' && star >= ALIGN_MAX_NUM_STARS) {
            *commandError = CE_PARAM_RANGE;
            return true;
          }
          double d;
          GeoAlign &align = transform.align;
          const char *value = &parameter[3];
          switch (parameter[1]) {
            case '0': *commandError = align.setCoefficient(align.model.ax1Cor, value, AlignBounds::index); break; // ax1Cor
            case '1': *commandError = align.setCoefficient(align.model.ax2Cor, value, AlignBounds::index); break; // ax2Cor
            case '2': *commandError = align.setCoefficient(align.model.altCor, value, AlignBounds::polar); break; // altCor
            case '3': *commandError = align.setCoefficient(align.model.azmCor, value, AlignBounds::polar); break; // azmCor
            case '4': *commandError = align.setCoefficient(align.model.doCor, value, AlignBounds::cone); break;   // doCor
            case '5': *commandError = align.setCoefficient(align.model.pdCor, value, AlignBounds::ortho); break;  // pdCor
            case '6':
              if (transform.mountType == FORK || transform.mountType == ALTAZM) // fdCor or ffCor
                *commandError = align.setCoefficient(align.model.dfCor, value, AlignBounds::axisFlex);
            break;
            case '7':
              if (transform.mountType != FORK && transform.mountType != ALTAZM) // fdCor or ffCor
                *commandError = align.setCoefficient(align.model.dfCor, value, AlignBounds::axisFlex);
            break;
            case '8': *commandError = align.setCoefficient(align.model.tfCor, value, AlignBounds::tubeFlex); break;  // tfCor
            case 'a': *commandError = align.setCoefficient(align.model.hcp, value, AlignBounds::phase, true); break; // hcp
            case 'b': *commandError = align.setCoefficient(align.model.hca, value, AlignBounds::harmonic); break;    // hca
            case 'c': *commandError = align.setCoefficient(align.model.dcp, value, AlignBounds::phase, true); break; // dcp
            case 'd': *commandError = align.setCoefficient(align.model.dca, value, AlignBounds::harmonic); break;    // dca
            // use :SX09,0# to start upload of stars for align, when done use :SX09,1# to calculate the pointing model, or :SX09,2# to force model activation
            case '9': {
                int16_t n;
                if (!convert.atoi2(&parameter[3], &n)) { *commandError = CE_PARAM_FORM; break; }
                if (n == 0) {
                  star = 0;
                  alignReset();
                } else
                if (n == 1) {
                  if (star >= 2) {
                    *commandError = transform.align.createModel(star);
                    if (*commandError == CE_NONE) {
                      alignState.lastStar = star;
                      alignState.currentStar = star + 1;
                    }
                  } else *commandError = CE_PARAM_RANGE;
                } else
                if (n == 2) {
                  transform.align.modelIsReady = true;
                } else *commandError = CE_PARAM_RANGE;
              }
            break;
            // Actual HA (n)
            case 'A': if (!alignmentHourAngleToDouble(&d, &parameter[3])) *commandError = CE_PARAM_FORM; else transform.align.actual[star].h = hrsToRad(d); break;
            // Actual Dec (n)
            case 'B': if (!convert.dmsToDouble(&d, &parameter[3], true, PM_HIGH)) *commandError = CE_PARAM_FORM; else transform.align.actual[star].d = degToRad(d); break;
            // Mount HA (n)
            case 'C': if (!alignmentHourAngleToDouble(&d, &parameter[3])) *commandError = CE_PARAM_FORM; else transform.align.mount[star].h = hrsToRad(d); break;
            // Mount Dec (n)
            case 'D': if (!convert.dmsToDouble(&d, &parameter[3], true, PM_HIGH)) *commandError = CE_PARAM_FORM; else transform.align.mount[star].d = degToRad(d); break;
            // Mount PierSide (and increment n)
            case 'E': {
                int16_t side;
                if (!convert.atoi2(&parameter[3], &side)) { *commandError = CE_PARAM_FORM; break; }
                if (side != -1 && side != 1) { *commandError = CE_PARAM_RANGE; break; }
                transform.align.actual[star].side = transform.align.mount[star].side = side;
                if (transform.mountType == ALTAZM) {
                  Coordinate temp;
                  temp.h = transform.align.actual[star].h;
                  temp.d = transform.align.actual[star].d;
                  transform.equToHor(&temp);
                  transform.align.actual[star].ax1 = temp.z;
                  transform.align.actual[star].ax2 = temp.a;
                  temp.h = transform.align.mount[star].h;
                  temp.d = transform.align.mount[star].d;
                  transform.equToHor(&temp);
                  transform.align.mount[star].ax1 = temp.z;
                  transform.align.mount[star].ax2 = temp.a;
                } else
                if (transform.mountType == ALTALT) {
                  Coordinate temp;
                  temp.h = transform.align.actual[star].h;
                  temp.d = transform.align.actual[star].d;
                  transform.equToAa(&temp);
                  transform.align.actual[star].ax1 = temp.aa1;
                  transform.align.actual[star].ax2 = temp.aa2;
                  temp.h = transform.align.mount[star].h;
                  temp.d = transform.align.mount[star].d;
                  transform.equToAa(&temp);
                  transform.align.mount[star].ax1 = temp.aa1;
                  transform.align.mount[star].ax2 = temp.aa2;
                } else {
                  transform.align.actual[star].ax1 = transform.align.actual[star].h;
                  transform.align.actual[star].ax2 = transform.align.actual[star].d;
                  transform.align.mount[star].ax1 = transform.align.mount[star].h;
                  transform.align.mount[star].ax2 = transform.align.mount[star].d;
                }
                star++;
              }
            break;
            default: *commandError = CE_CMD_UNKNOWN;
          }
        } else
      #endif

      // :SX9[m],[n]#   Set mount misc.
      //                Return: see below
      if (parameter[0] == '9') {
        switch (parameter[1]) {
          // set new slew rate (returns 1 success or 0 failure)
          case '2':
            if (state == GS_NONE && guide.state == GU_NONE) {
              double period;
              if (!convert.atof2(&parameter[3], &period) || period < -FLT_MAX || period > FLT_MAX) {
                *commandError = CE_PARAM_FORM;
              } else {
                settings.usPerStepCurrent = (float)period;
                if (settings.usPerStepCurrent < usPerStepBase/2.0) settings.usPerStepCurrent = usPerStepBase/2.0;
                if (settings.usPerStepCurrent > usPerStepBase*2.0) settings.usPerStepCurrent = usPerStepBase*2.0;
                if (settings.usPerStepCurrent < usPerStepLowerLimit()) settings.usPerStepCurrent = usPerStepLowerLimit();
                if (GOTO_FEATURE == OFF) settings.usPerStepCurrent = usPerStepBase; // force base rate
                nv().kv().put(nvKey, settings);
                updateAccelerationRates();
              }
            } else *commandError = CE_SLEW_IN_MOTION;
          break;
          // slew rate preset (returns nothing)
          case '3':
            *numericReply = false;
            if (state == GS_NONE && guide.state == GU_NONE) {
              if (parameter[3] < '1' || parameter[3] > '5' || parameter[4] != 0) { *commandError = CE_PARAM_FORM; break; }
              switch (parameter[3]) {
                case '5': settings.usPerStepCurrent = usPerStepBase*2.0; break; // 50%
                case '4': settings.usPerStepCurrent = usPerStepBase*1.5; break; // 66.7% (2/3x)
                case '3': settings.usPerStepCurrent = usPerStepBase;     break; // 100%
                case '2': settings.usPerStepCurrent = usPerStepBase/1.5; break; // 150%
                case '1': settings.usPerStepCurrent = usPerStepBase/2.0; break; // 200%
                default:  settings.usPerStepCurrent = usPerStepBase;
              }
              if (settings.usPerStepCurrent < usPerStepLowerLimit()) settings.usPerStepCurrent = usPerStepLowerLimit();
              if (GOTO_FEATURE == OFF) settings.usPerStepCurrent = usPerStepBase; // force base rate
              nv().kv().put(nvKey, settings);
              updateAccelerationRates();
            } else *commandError = CE_SLEW_IN_MOTION;
          break;

          // meridian flip home mode: direct, visit, or pause
          case '4':
            if (parameter[3] == 0 || parameter[4] != 0) { *commandError = CE_PARAM_FORM; break; }
            if (transform.isEquatorial() && transform.meridianFlips && GOTO_FEATURE != OFF) {
              if (parameter[3] >= '0' && parameter[3] <= '2') {
                settings.meridianFlipHomeMode = (MeridianFlipHomeMode)(parameter[3] - '0');
                #if MFLIP_HOME_MEMORY == ON
                  nv().kv().put(nvKey, settings);
                #endif
              } else *commandError = CE_PARAM_RANGE;
            } else *commandError = CE_CMD_UNKNOWN;
          break;

          // autoMeridianFlip
          case '5':
            if (parameter[3] == 0 || parameter[4] != 0) { *commandError = CE_PARAM_FORM; break; }
            if ((transform.isEquatorial()) && transform.meridianFlips && GOTO_FEATURE != OFF) {
              if (parameter[3] == '0' || parameter[3] == '1') {
                settings.meridianFlipAuto = parameter[3] - '0';
                #if MFLIP_AUTOMATIC_MEMORY == ON
                  nv().kv().put(nvKey, settings);
                #endif
              } else *commandError = CE_PARAM_RANGE;
            } else *commandError = CE_CMD_UNKNOWN;
          break;
          // preferred pier side
          case '6':
            if (parameter[3] == 0 || parameter[4] != 0) { *commandError = CE_PARAM_FORM; break; }
            if (transform.meridianFlips && GOTO_FEATURE != OFF) {
              switch (parameter[3]) {
                case 'E': settings.preferredPierSide = PSS_EAST; break;
                case 'W': settings.preferredPierSide = PSS_WEST; break;
                case 'B': settings.preferredPierSide = PSS_BEST; break;
                case 'A': settings.preferredPierSide = PSS_AUTO; break;
                default: *commandError = CE_PARAM_RANGE;
              }
              #if PIER_SIDE_PREFERRED_MEMORY == ON
                nv().kv().put(nvKey, settings);
              #endif
            } else *commandError = CE_CMD_UNKNOWN;
          break;
          // legacy pause at home toggle
          case '8':
            if (parameter[3] == 0 || parameter[4] != 0) { *commandError = CE_PARAM_FORM; break; }
            if (transform.meridianFlips && GOTO_FEATURE != OFF) {
              if (parameter[3] == '0') {
                if (settings.meridianFlipHomeMode == MFHM_PAUSE) settings.meridianFlipHomeMode = MFHM_VISIT;
                #if MFLIP_HOME_MEMORY == ON
                  nv().kv().put(nvKey, settings);
                #endif
              } else
              if (parameter[3] == '1') {
                settings.meridianFlipHomeMode = MFHM_PAUSE;
                #if MFLIP_HOME_MEMORY == ON
                  nv().kv().put(nvKey, settings);
                #endif
              } else *commandError = CE_PARAM_RANGE;
            } else *commandError = CE_CMD_UNKNOWN;
          break;
          // continue if paused at home
          case '9':
            if (parameter[3] == 0 || parameter[4] != 0) { *commandError = CE_PARAM_FORM; break; }
            if (transform.meridianFlips && GOTO_FEATURE != OFF) {
              if (parameter[3] == '1') {
                #if GOTO_FEATURE == ON
                  if (meridianFlipHome.paused) meridianFlipHome.resume = true;
                #endif
              } else *commandError = CE_PARAM_RANGE;
            } else *commandError = CE_CMD_UNKNOWN;
          break;
          default: return false;
        }
      } else return false;
    } else return false;
  } else return false;

  return true;
}

#endif
