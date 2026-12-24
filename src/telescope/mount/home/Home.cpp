//--------------------------------------------------------------------------------------------------
// telescope mount control, homing

#include "Home.h"

#ifdef MOUNT_PRESENT

#include "../../../lib/tasks/OnTask.h"
#include "../../../lib/nv/Nv.h"

#include "../../Telescope.h"
#include "../Mount.h"
#include "../goto/Goto.h"
#include "../guide/Guide.h"
#include "../park/Park.h"
#include "../limits/Limits.h"
#include "../pec/Pec.h"
#include "../startupAuthority/StartupAuthority.h"

// init the home position (according to settings and mount type)
void Home::init() {
  nvKey = nv().kv().computeKey("HOME_SETTINGS");
  if (!nv().kv().getOrInit(nvKey, settings)) { DLF("WRN: Nv, init failed for HOME_SETTINGS"); }

  settings.automaticAtBoot = constrain(settings.automaticAtBoot, false, true);
  settings.axis1.senseOffset = constrain(settings.axis1.senseOffset, degToArcsecL(-180L), degToArcsecL(180L)); 
  settings.axis1.senseReverse = constrain(settings.axis1.senseReverse, false, true);
  settings.axis2.senseOffset = constrain(settings.axis2.senseOffset, degToArcsecL(-180L), degToArcsecL(180L));
  settings.axis2.senseReverse = constrain(settings.axis2.senseReverse, false, true);

  #ifndef AXIS1_HOME_DEFAULT
    if (transform.mountType == GEM) position.h = Deg90; else { position.h = 0.0L; position.z = 0.0L; position.aa1 = 0.0L; }
  #else
    if (transform.mountType == ALTAZM) position.z = degToRad(AXIS1_HOME_DEFAULT); else
    if (transform.mountType == ALTALT) position.aa1 = degToRad(AXIS1_HOME_DEFAULT); else position.h = degToRad(AXIS1_HOME_DEFAULT);
  #endif

  #ifndef AXIS2_HOME_DEFAULT
    if (transform.mountType == ALTAZM) position.a = 0.0; else
    if (transform.mountType == ALTALT) position.aa2 = 0.0; else position.d = site.locationEx.latitude.sign*Deg90;
  #else
    if (transform.mountType == ALTAZM) position.a = degToRad(AXIS2_HOME_DEFAULT);
    if (transform.mountType == ALTALT) position.aa2 = degToRad(AXIS2_HOME_DEFAULT); else position.d = degToRad(AXIS2_HOME_DEFAULT);
  #endif

  setReversal();

  position.pierSide = PIER_SIDE_NONE;
}

// move mount to the home position
CommandError Home::request() {
    #if GOTO_FEATURE == OFF
      DLF("WRN: Mount, home rejected because goto is disabled");
      return CE_SLEW_ERR_UNSPECIFIED;
    #endif

    if (park.state == PS_PARKED || park.state == PS_PARKING) return CE_SLEW_ERR_IN_PARK;
    #if ALIGN_MAX_NUM_STARS > 1
      if (transform.align.modelCalculating()) return CE_SLEW_ERR_UNSPECIFIED;
    #endif
    if (state == HS_HOMING) {
      #if AXIS1_SECTOR_GEAR == OFF && AXIS2_TANGENT_ARM == OFF
        goTo.alignCancelPending();
      #endif
      return CE_SLEW_IN_MOTION;
    }
    if (!startupAuthority.trusted() && !hasSense) {
      DLF("WRN: Mount, home rejected because startup authority is not trusted and no home switches are present");
      startupAuthority.logStatus();
      return CE_SLEW_ERR_UNSPECIFIED;
    }
    if (!site.dateIsReady || !site.timeIsReady) return CE_SLEW_ERR_IN_STANDBY;
    if (goTo.state != GS_NONE) return CE_SLEW_IN_MOTION;
    guide.stopPulseGuides();
    if (guide.state != GU_NONE) return CE_SLEW_IN_MOTION;
    if (mount.isSlewing()) return CE_SLEW_IN_MOTION;

    Coordinate homePosition = getPosition(CR_MOUNT_EQU);
    #if AXIS1_SECTOR_GEAR == OFF && AXIS2_TANGENT_ARM == OFF
      if (hasSense && startupAuthority.trusted()) {
        double a1 = axis1.getInstrumentCoordinate() - homePosition.a1;
        double a2 = axis2.getInstrumentCoordinate() - homePosition.a2;
        VF("MSG: Mount, homing from a1="); V(radToDeg(a1)); VF(" degrees a2="); V(radToDeg(a2)); VLF(" degrees");
        if (abs(a1) > degToRad(AXIS1_SENSE_HOME_DIST_LIMIT) - abs(arcsecToRad(settings.axis1.senseOffset))) return CE_SLEW_ERR_OUTSIDE_LIMITS;
        if (abs(a2) > degToRad(AXIS2_SENSE_HOME_DIST_LIMIT) - abs(arcsecToRad(settings.axis2.senseOffset))) return CE_SLEW_ERR_OUTSIDE_LIMITS;
      }
    #endif

    failed = false;
    wasTracking = mount.isTracking();
    #if AXIS1_SECTOR_GEAR == ON || AXIS2_TANGENT_ARM == OFF
      mount.tracking(false);
    #endif

    // make sure the motors are powered on
    mount.enable(true);
    goTo.firstGoto = false;

    if (hasSense) {
      CommandError e;

      #if AXIS1_SECTOR_GEAR == OFF && AXIS2_TANGENT_ARM == OFF
        mount.trackingRate = hzToSidereal(TRACKING_RATE_DEFAULT_HZ);
        mount.trackingRateOffsetRA = 0.0F;
        mount.trackingRateOffsetDec = 0.0F;
        goTo.firstGoto = true;
      #endif

      VLF("MSG: Mount, guiding to home");
      state = HS_HOMING;
      #if MOUNT_COORDS_MEMORY == ON
        mount.saveCoordinateMemory(false);
      #endif
      e = guide.startHome();
      #if AXIS1_SECTOR_GEAR == OFF && AXIS2_TANGENT_ARM == OFF
        if (e == CE_NONE || guide.state != GU_NONE) {
          // A switch search establishes the mount orientation anew.
          startupAuthority.invalidateHomeReference();
          if (goTo.alignActive()) goTo.alignCancel();
        }
      #endif
      if (e != CE_NONE) {
        failed = true;
        // A partially started search remains active until its axes stop.
        if (guide.state == GU_NONE) {
          state = HS_NONE;
          #if AXIS1_SECTOR_GEAR == ON
            if (!startupAuthority.hasLatchedFault() && !mount.motorFault()) mount.tracking(wasTracking);
          #endif
        }
        return e;
      }
    } else {
      #if AXIS1_SECTOR_GEAR == OFF && AXIS2_TANGENT_ARM == OFF
        VLF("MSG: Mount, moving to home");
        state = HS_HOMING;

        CommandError result = goTo.request(homePosition, PSS_EAST_ONLY, TargetFrame::Mount);
        if (result == CE_NONE && goTo.alignActive()) goTo.alignCancel();
        if (result != CE_NONE) {
          DF("WRN: Mount, moving to home goto failed (code "); D(result); DLF(")");
          state = HS_NONE;
        }
        return result;
      #else
        CommandError result = CE_NONE;
        #if AXIS1_SECTOR_GEAR == ON
          VLF("MSG: Mount, moving SG to home");
          axis1.setFrequencySlew(goTo.rate);
          axis1.setTargetCoordinate(axis1.getIndexPosition());
          VLF("Mount, axis1 home target coordinates set");
          result = axis1.autoGoto(degToRadF((float)(SLEW_ACCELERATION_DIST)));
        #endif
        #if AXIS2_TANGENT_ARM == ON
          VLF("MSG: Mount, moving TA to home");
          if (result == CE_NONE) {
            axis2.setFrequencySlew(goTo.rate*((float)(AXIS2_SLEW_RATE_PERCENT)/100.0F));
            axis2.setTargetCoordinate(axis2.getIndexPosition());
            VLF("Mount, axis2 home target coordinates set");
            result = axis2.autoGoto(degToRadF((float)(SLEW_ACCELERATION_DIST)));
          }
        #endif
        if (result != CE_NONE) {
          axis1.autoSlewAbort();
          axis2.autoSlewAbort();
          failed = true;
          if (mount.isSlewing()) state = HS_HOMING; else {
            #if AXIS1_SECTOR_GEAR == ON
              if (!startupAuthority.hasLatchedFault() && !mount.motorFault()) mount.tracking(wasTracking);
            #endif
          }
          return result;
        }
        state = HS_HOMING;
      #endif
    }
  return CE_NONE;
}

// reset mount, moves to the home position first if home switches are present
CommandError Home::requestWithReset(bool allowDistantSync) {
  #if GOTO_FEATURE == OFF
    DLF("WRN: Mount, reset/home rejected because goto is disabled");
    return CE_SLEW_ERR_UNSPECIFIED;
  #endif

  if (park.state == PS_PARKED || park.state == PS_PARKING) return CE_SLEW_ERR_IN_PARK;
  if (state == HS_HOMING) return CE_SLEW_IN_MOTION;
  if (!startupAuthority.trusted() && !hasSense) {
    DLF("WRN: Mount, reset/home rejected because startup authority is not trusted and no home switches are present");
    startupAuthority.logStatus();
    return CE_SLEW_ERR_UNSPECIFIED;
  }
  if (hasSense) {
    return request();
  } else return reset(true, false, false, allowDistantSync);
}

// clear home state on abort
void Home::requestAborted() {
  state = HS_NONE;
  failed = true;
}

// after finding home switches displace the mount axes as specified
void Home::guideDone(bool success) {
  if (mount.motorFault()) {
    startupAuthority.setTrusted(false, StartupAuthority::Reason::MotorFault);
    success = false;
  }
  if (!success) {
    state = HS_NONE;
    failed = true;
    #if AXIS1_SECTOR_GEAR == ON
      if (!startupAuthority.hasLatchedFault() && !mount.motorFault()) mount.tracking(wasTracking);
    #endif
    goTo.alignHomeDone(false);
    DLF("WRN: Home::guideDone(), sensed home failed");
    return;
  }

  #if AXIS1_SECTOR_GEAR == OFF && AXIS2_TANGENT_ARM == OFF
    // The switches establish a new reference; don't expose partially updated coordinates.
    startupAuthority.invalidateHomeReference();
    if (useOffset()) {
      CommandError e = reset(false, true);
      if (mount.motorFault()) startupAuthority.setTrusted(false, StartupAuthority::Reason::MotorFault);
      if (e != CE_NONE || !startupAuthority.trusted()) {
        state = HS_NONE;
        failed = true;
        goTo.alignHomeDone(false);
        if (e != CE_NONE) { DF("WRN: Home::guideDone(), reset after sensed home failed (code "); D(e); DLF(")"); }
        else DLF("WRN: Home::guideDone(), sensed home did not establish coordinate trust");
        return;
      }

      #if MOUNT_HOME_AT_OFFSETS == OFF
        VF("MSG: Mount, finishing move to home with goto to (");
        double a1 = axis1.getInstrumentCoordinate() - arcsecToRad(site.locationEx.latitude.sign*settings.axis1.senseOffset);
        double a2 = axis2.getInstrumentCoordinate() - arcsecToRad(settings.axis2.senseOffset);
        V(radToDeg(a1)); VF(","); V(radToDeg(a2)); VLF(")");
        axis1.setTargetCoordinate(a1);
        e = axis1.autoGoto(goTo.getRadsPerSecond());
        axis2.setTargetCoordinate(a2);
        if (e == CE_NONE) e = axis2.autoGoto(goTo.getRadsPerSecond());
        finishingMove = true;
        if (e != CE_NONE) {
          axis1.autoSlewAbort();
          axis2.autoSlewAbort();
        }
      #endif
      mount.syncFromOnStepToEncoders = true;

      #if MOUNT_HOME_AT_OFFSETS == OFF
        return;
      #else
        state = HS_NONE;
        failed = false;
        goTo.alignHomeDone(true);
      #endif
    } else {
      CommandError e = reset(false, true);
      if (mount.motorFault()) startupAuthority.setTrusted(false, StartupAuthority::Reason::MotorFault);
      if (e != CE_NONE || !startupAuthority.trusted()) {
        state = HS_NONE;
        failed = true;
        goTo.alignHomeDone(false);
        if (e != CE_NONE) { DF("WRN: Home::guideDone(), reset after sensed home failed (code "); D(e); DLF(")"); }
        else DLF("WRN: Home::guideDone(), sensed home did not establish coordinate trust");
      } else {
        state = HS_NONE;
        failed = false;
        mount.syncFromOnStepToEncoders = true;
        goTo.alignHomeDone(true);
      }
    }
  #else
    CommandError e = CE_NONE;

    #if AXIS1_SECTOR_GEAR == ON 
      VLF("MSG: Mount, sector gear set origin");
      double h = axis1.getInstrumentCoordinate();
      #if AXIS1_PEC == ON
        long wormPosition = pec.getWormPosition();
      #endif
      e = axis1.resetPosition(0.0L);
      if (e != CE_NONE) DLF("WRN: Home::guideDone(), failed to resetPosition Axis1");
      // the motor hasn't moved, so keep the PEC index where it was on the worm
      #if AXIS1_PEC == ON
        if (e == CE_NONE) pec.setWormPosition(wormPosition);
      #endif
      if (e == CE_NONE) {
        e = limits.setInstrumentCoordinate(1, h, true);
        if (e != CE_NONE) DLF("WRN: Home::guideDone(), failed to setInstrumentCoordinate Axis1");
      }
    #endif

    #if AXIS2_TANGENT_ARM == ON 
      VLF("MSG: Mount, tangent arm set origin");
      double d = axis2.getInstrumentCoordinate();
      if (e == CE_NONE) {
        e = axis2.resetPosition(0.0L);
        if (e != CE_NONE) DLF("WRN: Home::guideDone(), failed to resetPosition Axis2");
      }
      if (e == CE_NONE) {
        e = limits.setInstrumentCoordinate(2, d, true);
        if (e != CE_NONE) DLF("WRN: Home::guideDone(), failed to setInstrumentCoordinate Axis2");
      }
    #endif

    if (e != CE_NONE) {
      state = HS_NONE;
      if (mount.motorFault()) startupAuthority.setTrusted(false, StartupAuthority::Reason::MotorFault);
      else startupAuthority.invalidateHomeReference();
      mount.tracking(false);
      failed = true;
      goTo.alignHomeDone(false);
      return;
    }

    failed = false;
    mount.captureNominalIndexPositions();
    state = HS_NONE;
    #if AXIS1_SECTOR_GEAR == ON
      if (!startupAuthority.hasLatchedFault() && !mount.motorFault()) mount.tracking(wasTracking);
    #endif
    goTo.alignHomeDone(true);
  #endif
}

void Home::poll() {
  #if AXIS1_SECTOR_GEAR == ON || AXIS2_TANGENT_ARM == ON
    // Unsensed mechanical centering moves directly, without a goto state.
    if (state == HS_HOMING && !hasSense) {
      if (mount.isSlewing()) return;
      bool fault = mount.motorFault();
      failed = failed || fault;
      if (fault) startupAuthority.setTrusted(false, StartupAuthority::Reason::MotorFault);
      #if AXIS1_SECTOR_GEAR == ON
        failed = failed || !axis1.motionCompleted();
      #endif
      #if AXIS2_TANGENT_ARM == ON
        failed = failed || !axis2.motionCompleted();
      #endif
      state = HS_NONE;
      #if AXIS1_SECTOR_GEAR == ON
        if (!startupAuthority.hasLatchedFault() && !fault) mount.tracking(wasTracking);
      #endif
      return;
    }
  #endif
  if (!finishingMove || mount.isSlewing()) return;
  finishingMove = false;
  bool fault = mount.motorFault();
  if (fault) startupAuthority.setTrusted(false, StartupAuthority::Reason::MotorFault);
  // A stopped move has reached home if its trusted coordinates are within tolerance.
  failed = fault || !startupAuthority.trusted() || !mount.isHome();
  state = HS_NONE;
  goTo.alignHomeDone(!failed);
}

// once homed mark as done
void Home::requestDone() {
  state = HS_NONE;
  failed = false;
  // Unsensed return home provides no new coordinate reference.
  resetTracking();
}

void Home::resetTracking() {
  mount.tracking(false);
  mount.trackingRate = hzToSidereal(TRACKING_RATE_DEFAULT_HZ);
  mount.trackingRateOffsetRA = 0.0F;
  mount.trackingRateOffsetDec = 0.0F;
  goTo.firstGoto = true;
}

// reset mount at home
CommandError Home::reset(bool fullReset, bool authoritative, bool initializeCoordinates, bool allowDistantSync) {
  #if ALIGN_MAX_NUM_STARS > 1
    if (transform.align.modelCalculating()) return CE_SLEW_ERR_UNSPECIFIED;
  #endif
  #if GOTO_FEATURE == ON
    if (goTo.state != GS_NONE) {
      axis1.autoSlewAbort();
      axis2.autoSlewAbort();
      return CE_SLEW_IN_MOTION;
    }
  #endif
  guide.stopPulseGuides();
  if (guide.state != GU_NONE) {
    if (guide.state == GU_HOME_GUIDE) guide.stop();
    return CE_SLEW_IN_MOTION;
  }
  if (mount.isSlewing()) return CE_SLEW_IN_MOTION;

  // refresh the home position
  init();

  // stop tracking and set default rate
  resetTracking();

  tasks.yieldMicros(10000);

  Coordinate homePosition = getPosition(CR_MOUNT);
  bool syncCoordinates = false;
  #if AXIS1_WRAP == OFF && AXIS1_SECTOR_GEAR == OFF && AXIS2_TANGENT_ARM == OFF
    syncCoordinates = !mount.hasAbsoluteEncoders() && !authoritative && limits.isEnabled() && limits.hasSoftwareLimits() &&
                      limits.hasSyncAxisLimits();
  #endif
  // Absolute servos still need the initial home mapping to initialize from their encoders.
  const bool resetCoordinates = (!mount.hasAbsoluteEncoders() || initializeCoordinates) && !syncCoordinates;

  if (resetCoordinates || syncCoordinates) {
    #if MOUNT_HOME_AT_OFFSETS == OFF
      if (useOffset() && state == HS_HOMING && !fullReset) {
        homePosition.a1 += arcsecToRad(site.locationEx.latitude.sign*settings.axis1.senseOffset);
        homePosition.a2 += arcsecToRad(settings.axis2.senseOffset);
      }
    #endif

    CommandError e = CE_NONE;
    if (syncCoordinates) {
      // Adjust the home mapping like Sync, retaining motor counters.
      e = limits.validateInstrumentCoordinate(1, homePosition.a1, allowDistantSync);
      if (e == CE_NONE) e = limits.validateInstrumentCoordinate(2, homePosition.a2, allowDistantSync);
      if (e != CE_NONE) {
        DLF("WRN: Home::reset(), coordinate adjustment rejected by sync threshold");
        if (fullReset) mount.enable(MOUNT_ENABLE_IN_STANDBY == ON);
        return e;
      }
    }

    if (resetCoordinates) {
      #if AXIS1_PEC == ON
        long wormPosition = pec.getWormPosition();
      #endif
      if (axis1.resetPosition(0.0L) != 0) {
        DLF("WRN: Home::reset(), failed to resetPosition Axis1");
        if (fullReset) mount.enable(MOUNT_ENABLE_IN_STANDBY == ON);
        return CE_SLEW_IN_MOTION;
      }
      // the motor hasn't moved, so keep the PEC index where it was on the worm
      #if AXIS1_PEC == ON
        pec.setWormPosition(wormPosition);
      #endif
      if (axis2.resetPosition(0.0L) != 0) {
        DLF("WRN: Home::reset(), failed to resetPosition Axis2");
        startupAuthority.invalidateHomeReference();
        if (fullReset) mount.enable(MOUNT_ENABLE_IN_STANDBY == ON);
        return CE_SLEW_IN_MOTION;
      }
    }

    e = limits.setInstrumentCoordinate(1, homePosition.a1, true);
    if (e == CE_NONE) e = limits.setInstrumentCoordinate(2, homePosition.a2, true);
    if (e != CE_NONE) {
      startupAuthority.invalidateHomeReference();
      if (fullReset) mount.enable(MOUNT_ENABLE_IN_STANDBY == ON);
      return e;
    }
    if (syncCoordinates) mount.syncFromOnStepToEncoders = true;
  }

  // An explicit bypass establishes the new mapping as the sync reference only
  // after both axes have been updated successfully.
  if (resetCoordinates || authoritative || (syncCoordinates && allowDistantSync)) mount.captureNominalIndexPositions();

  axis1.setBacklash(mount.settings.backlash.axis1);
  axis2.setBacklash(mount.settings.backlash.axis2);

  axis1.setFrequencySlew(degToRadF(0.1F));
  axis2.setFrequencySlew(degToRadF(0.1F));

  // make sure the motors are powered off
  if (fullReset) {
    mount.enable(MOUNT_ENABLE_IN_STANDBY == ON);

    #if GOTO_FEATURE == ON
      if (goTo.alignActive()) goTo.alignCancel();
    #endif

    VF("MSG: Mount, reset at home (");
    V(radToDeg(homePosition.a1)); VF(","); V(radToDeg(homePosition.a2));
    VLF(") and in standby");
  } else {
    VF("MSG: Mount, reset at home (");
    V(radToDeg(homePosition.a1)); VF(","); V(radToDeg(homePosition.a2));
    VLF(")");
  }

  if (authoritative) startupAuthority.setTrusted(true);

  return CE_NONE;
}

// get the home position (Mount coordinate system)
Coordinate Home::getPosition(CoordReturn coordReturn) {
  Coordinate homePosition = position;

  homePosition.pierSide = PIER_SIDE_EAST;

  #if MOUNT_HOME_AT_OFFSETS == ON
    if (useOffset()) {
      if (transform.mountType == ALTAZM) {
          homePosition.z += arcsecToRad(settings.axis1.senseOffset);
          homePosition.a += arcsecToRad(settings.axis2.senseOffset);
      } else
      if (transform.mountType == ALTALT) {
          homePosition.aa1 += arcsecToRad(settings.axis1.senseOffset);
          homePosition.aa2 += arcsecToRad(settings.axis2.senseOffset);
      } else {
        homePosition.h += arcsecToRad(site.locationEx.latitude.sign*settings.axis1.senseOffset);
        homePosition.d += arcsecToRad(settings.axis2.senseOffset);
      }
    }
  #endif

  if (transform.mountType == ALTAZM) {
    homePosition.a1 = homePosition.z;
    homePosition.a2 = homePosition.a;
  } else
  if (transform.mountType == ALTALT) {
    homePosition.a1 = homePosition.aa1;
    homePosition.a2 = homePosition.aa2;
  } else {
    homePosition.a1 = homePosition.h;
    homePosition.a2 = homePosition.d;

    if (site.location.latitude >= 0.0) {
      if (homePosition.d > Deg90) {
        homePosition.pierSide = PIER_SIDE_WEST;
        homePosition.h -= Deg180;
        homePosition.d  = Deg180 - homePosition.d;
      }
    } else {
      if (homePosition.d < -Deg90) {
        homePosition.pierSide = PIER_SIDE_WEST;
        homePosition.h -= Deg180;
        homePosition.d  = (-Deg180) - homePosition.d;
      }
    }
  }

  switch (coordReturn) {
    case CR_MOUNT:
    break;
    case CR_MOUNT_EQU:
      if (transform.mountType == ALTAZM) transform.horToEqu(&homePosition);
      if (transform.mountType == ALTALT) transform.aaToEqu(&homePosition);
      transform.hourAngleToRightAscension(&homePosition, true);
    break;
    case CR_MOUNT_ALT:
    case CR_MOUNT_HOR:
      if (transform.isEquatorial()) transform.equToHor(&homePosition);
      else if (transform.mountType == ALTALT) transform.aaToHor(&homePosition);
    break;
    case CR_MOUNT_ALL:
      if (transform.mountType == ALTAZM) transform.horToEqu(&homePosition); else
      if (transform.mountType == ALTALT) transform.aaToEqu(&homePosition); else transform.equToHor(&homePosition);
      transform.hourAngleToRightAscension(&homePosition, true);
    break;
  }

  return homePosition;
}

bool Home::useOffset() {
  if (hasSense && (settings.axis1.senseOffset != 0 || settings.axis2.senseOffset != 0)) return true; else return false;
}

void Home::setReversal() {
  bool latitudeReversal = transform.isEquatorial() && site.locationEx.latitude.sign < 0.0;
  axis1.setReverse(latitudeReversal);
  if (!settings.axis1.senseReverse) axis1.setHomeReverse(latitudeReversal); else axis1.setHomeReverse(!latitudeReversal);
  axis2.setHomeReverse(settings.axis2.senseReverse);
}

Home home;

#endif
