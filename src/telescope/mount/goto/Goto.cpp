//--------------------------------------------------------------------------------------------------
// telescope mount control, sync and goto

#include "Goto.h"

#if defined(MOUNT_PRESENT)

#include "../../../lib/tasks/OnTask.h"
#include "../../../lib/nv/Nv.h"

#include "../../Telescope.h"
#include "../Mount.h"
#include "../coordinates/Transform.h"
#include "../guide/Guide.h"
#include "../home/Home.h"
#include "../park/Park.h"
#include "../limits/Limits.h"
#include "../startupAuthority/StartupAuthority.h"
#include "../status/Status.h"
#include "GotoPlanner.h"
#include "GotoSynchronous.h"

#if GOTO_FEATURE == ON
inline void gotoWrapper() { goTo.poll(); }
#endif

void Goto::init() {

  nvKey = nv().kv().computeKey("GOTO_SETTINGS");
  if (!nv().kv().getOrInit(nvKey, settings)) { DLF("WRN: Nv, init failed for GOTO_SETTINGS"); }

  settings.meridianFlipAuto = constrain(settings.meridianFlipAuto, false, true);
  settings.meridianFlipHomeMode = (MeridianFlipHomeMode)constrain((int)settings.meridianFlipHomeMode, (int)MFHM_OFF, (int)MFHM_PAUSE);
  settings.preferredPierSide = constrain(settings.preferredPierSide, PSS_NONE, PSS_SAME_ONLY);

  // force defaults if needed
  #if MFLIP_HOME_MEMORY != ON
    settings.meridianFlipHomeMode = meridianFlipHomeModeDefault;
  #endif

  if (MFLIP_AUTOMATIC_MEMORY != ON || !transform.meridianFlips) settings.meridianFlipAuto = (MFLIP_AUTOMATIC_DEFAULT == ON);

  #if PIER_SIDE_PREFERRED_MEMORY != ON
    settings.preferredPierSide = (PierSideSelect)PIER_SIDE_PREFERRED_DEFAULT;
  #endif

  // calculate base and current maximum step rates
  #if GOTO_FEATURE == ON
    usPerStepBase = 1000000.0F/((axis1.getStepsPerMeasure()/RAD_DEG_RATIO)*SLEW_RATE_BASE_DESIRED);
    #if SLEW_RATE_MEMORY != ON
      settings.usPerStepCurrent = usPerStepBase;
    #endif
  #else
    usPerStepBase = 1000000.0F/((axis1.getStepsPerMeasure()/RAD_DEG_RATIO)*1.0F);
    settings.usPerStepCurrent = usPerStepBase;
  #endif

  settings.usPerStepCurrent = constrain(settings.usPerStepCurrent, usPerStepBase/2.0F, usPerStepBase*2.0F);
  if (usPerStepBase < usPerStepLowerLimit()) usPerStepBase = usPerStepLowerLimit()*2.0F;
  if (settings.usPerStepCurrent > 1000000.0F) settings.usPerStepCurrent = usPerStepBase;
  if (settings.usPerStepCurrent < usPerStepBase/2.0F) settings.usPerStepCurrent = usPerStepBase/2.0F;
  if (settings.usPerStepCurrent > usPerStepBase*2.0F) settings.usPerStepCurrent = usPerStepBase*2.0F;

  axis1.setFrequencyMax(((1000000.0F/usPerStepBase)/axis1.getStepsPerMeasure())*2.0F);
  axis2.setFrequencyMax(((1000000.0F/usPerStepBase)/axis2.getStepsPerMeasure())*2.0F);

  if (AXIS1_HOME_TOLERANCE != 0.0F || AXIS2_HOME_TOLERANCE != 0.0F ||
      AXIS1_TARGET_TOLERANCE != 0.0F || AXIS2_TARGET_TOLERANCE != 0.0F || mount.hasAbsoluteEncoders()) encodersPresent = true;

  updateAccelerationRates();

  #if GOTO_FEATURE == ON && GOTO_PLANNER == ON
    gotoPlanner.init();
  #endif
}

// goto to equatorial target position (Native coordinate system) using the defaut preferredPierSide
CommandError Goto::request() {
  return request(target, settings.preferredPierSide);
}

#if GOTO_FEATURE == ON

// goto equatorial position (Native or Mount coordinate system)
CommandError Goto::request(Coordinate coords, PierSideSelect pierSideSelect, TargetFrame frame) {
  #if ALIGN_MAX_NUM_STARS > 1
    if (transform.align.modelCalculating()) return CE_SLEW_ERR_UNSPECIFIED;
  #endif
  if (!startupAuthority.trusted()) {
    DLF("WRN: Mount, goto rejected: SA not trusted");
    startupAuthority.logStatus();
    return CE_SLEW_ERR_UNSPECIFIED;
  }

  if (frame == TargetFrame::NativeSky) {
    coords.pierSide = PIER_SIDE_NONE;
    transform.nativeToMount(&coords);
    frame = TargetFrame::ObservedSky;
  }

  CommandError e = setTarget(&coords, pierSideSelect, true, frame);
  if (e == CE_SLEW_IN_SLEW) { abort(); return e; }
  if (e != CE_NONE) return e;

  #if GOTO_PLANNER == ON
    routeRefused = false;
  #endif

  lastAlignTarget = target;

  #if AXIS1_SECTOR_GEAR == ON || AXIS2_TANGENT_ARM == ON
    double a1, a2;

    // handle special case of a sector gear RA
    #if AXIS1_SECTOR_GEAR == ON
      transform.mountToInstrument(&target, &a1, &a2);
      a1 = a1 - axis1.getIndexPosition();
      if (a1 < axis1.getLimitMin()) return CE_SLEW_ERR_OUTSIDE_LIMITS;
      if (a1 > axis1.getLimitMax()) return CE_SLEW_ERR_OUTSIDE_LIMITS;
    #endif

    // handle special case of a tangent arm Dec
    #if AXIS2_TANGENT_ARM == ON
      transform.mountToInstrument(&target, &a1, &a2);
      a2 = a2 - axis2.getIndexPosition();
      if (a2 < axis2.getLimitMin()) return CE_SLEW_ERR_OUTSIDE_LIMITS;
      if (a2 > axis2.getLimitMax()) return CE_SLEW_ERR_OUTSIDE_LIMITS;
    #endif
  #endif

  limits.enabled(true);
  mount.syncFromOnStepToEncoders = false;
  if (firstGoto) {
    mount.tracking(true);
    firstGoto = false;
  }
  if (park.state != PS_PARKING) guide.backlashEnableControl(true);

  // allow slewing near target for Eq modes but disable for alt/az, parking, homing if encoders are not present
  nearDestinationRefineStages = 0;
  slewDestinationDistHA = 0.0;
  slewDestinationDistDec = 0.0;
  if ((encodersPresent || (park.state != PS_PARKING && home.state != HS_HOMING))) {
    nearDestinationRefineStages = GOTO_REFINE_STAGES;
    if (transform.isEquatorial()) { 
      slewDestinationDistHA = degToRad(GOTO_OFFSET);
      slewDestinationDistDec = degToRad(GOTO_OFFSET);
      if (target.pierSide == PIER_SIDE_WEST) slewDestinationDistDec = -slewDestinationDistDec;
    }
  }

  // prepare for goto
  Coordinate current = mount.getMountPosition(CR_MOUNT_HOR);
  state = GS_GOTO;
  stage = GG_NEAR_DESTINATION_START;
  start = current;
  destination = target;

  // add waypoint if needed
  if (transform.isEquatorial() && settings.meridianFlipHomeMode != MFHM_OFF && start.pierSide != destination.pierSide) {
    VLF("MSG: Mount, goto changes pier side, setting waypoint at home");
    waypoint(&current);
  }

  // allow goto and enable tracking after any of the limits below are exceeded
  // typically these are triggered by tracking into the relevant limit and
  // a goto is safe since it should always move away from the limit else it wouldn't be allowed
  // finally I enabling tracking again since that allows for easy recovery
  #if LIMIT_RECOVERY == ON
    if (limits.isBelowHorizon() ||
        (transform.mountType == ALTAZM && limits.isAboveOverhead()) ||
        limits.isPastMeridianE() || limits.isPastMeridianW() ||
        limits.isPastAxis1Min() || limits.isPastAxis1Max()) {
      VLF("MSG: Goto, limit recovery disabling limits for 1s");
      limits.limitsDisablePeriod(1.0F);
      #if LIMIT_RECOVERY_WITH_TRACKING == ON
        if (home.state != HS_HOMING && park.state != PS_PARKING) mount.tracking(true);
      #endif
    }
  #endif

  // start the goto monitor
  if (taskHandle != 0) tasks.remove(taskHandle);
  taskHandle = tasks.add(0, 0, true, 3, gotoWrapper, "MntGoto");
  if (taskHandle) {
    VLF("MSG: Mount, create goto monitor task (idle, priority 3)... success");
    VLF("MSG: Mount, attempting goto");

    #if GOTO_PLANNER == ON
      // Accept now; the goto waits for planning, with refusals reported through mount status.
      queuePlan(true);
      e = CE_NONE;
    #else
      e = startAutoSlew();
    #endif
    if (e != CE_NONE) {
      VF("MSG: Mount, goto failed with error "); VL(e);
      // undo the goto: stop an axis that did start and remove the monitor, so no goto is left running
      axis1.autoSlewAbort();
      axis2.autoSlewAbort();
      tasks.remove(taskHandle);
      taskHandle = 0;
      stage = GG_NONE;
      state = GS_NONE;
      return e;
    }

    tasks.setPeriodMicros(taskHandle, FRACTIONAL_SEC_US);
    VF("MSG: Mount, goto monitor task set rate "); V(FRACTIONAL_SEC_US); VL("us");

    mountStatus.soundAlert();

  } else {
    DLF("WRN: Mount, start goto monitor task... FAILED!");
    stage = GG_NONE;
    state = GS_NONE;
    return CE_SLEW_ERR_UNSPECIFIED;
  }

  return CE_NONE;
}
#else

// sync replaces goto to equatorial position (Native or Mount coordinate system) when GOTO_FEATURE is OFF
CommandError Goto::request(Coordinate coords, PierSideSelect pierSideSelect, TargetFrame frame) {
  mountStatus.soundAlert();

  return requestSync(coords, pierSideSelect, frame);
}
#endif

// sync to equatorial target position (Native coordinate system) using the default preferredPierSide
CommandError Goto::requestSync() {
  return requestSync(target, settings.preferredPierSide);
}

// sync to equatorial position (Native or Mount coordinate system)
CommandError Goto::requestSync(Coordinate coords, PierSideSelect pierSideSelect, TargetFrame frame) {
  #if ALIGN_MAX_NUM_STARS > 1
    if (transform.align.modelCalculating()) return CE_SLEW_ERR_UNSPECIFIED;
  #endif
  if (!startupAuthority.trusted()) {
    DLF("WRN: Mount, sync rejected: SA not trusted");
    startupAuthority.logStatus();
    return CE_SLEW_ERR_UNSPECIFIED;
  }
  
  CommandError e = limits.validateSyncPole(coords.d);
  if (e != CE_NONE) return e;

  if (frame == TargetFrame::NativeSky) {
    coords.pierSide = PIER_SIDE_NONE;
    transform.nativeToMount(&coords);
    frame = TargetFrame::ObservedSky;
  }

  e = setTarget(&coords, pierSideSelect, false, frame);
  if (e != CE_NONE) return e;
  
  if (mount.isHome()) mount.tracking(true);

  double a1, a2;
  transform.mountToInstrument(&target, &a1, &a2);
  a1 += target.a1Correction;

  e = limits.validateInstrumentCoordinate(1, a1);
  if (e != CE_NONE) return e;
  e = limits.validateInstrumentCoordinate(2, a2);
  if (e != CE_NONE) return e;
  e = limits.setInstrumentCoordinate(1, a1, true);
  if (e == CE_NONE) e = limits.setInstrumentCoordinate(2, a2, true);
  if (e != CE_NONE) return e;

  limits.enabled(true);
  mount.syncFromOnStepToEncoders = true;
  mountStatus.wake();

  VLF("MSG: Mount, sync instrument coordinates updated");

  return CE_NONE;
}

// checks for valid target and determines pier side (Mount coordinate system)
CommandError Goto::setTarget(Coordinate *coords, PierSideSelect pierSideSelect, bool isGoto, TargetFrame frame, Coordinate *previewTarget) {
  if (frame != TargetFrame::ObservedSky && frame != TargetFrame::Mount) return CE_PARAM_FORM;
  CommandError e = validate(previewTarget != nullptr);
  if (!previewTarget && e == CE_SLEW_ERR_IN_STANDBY && (encodersPresent || mount.isHome())) {
    mount.enable(true);
    e = validate();
  }
  if (e == CE_NONE && isGoto && transform.isEquatorial() && limits.isAboveOverhead()) e = CE_SLEW_ERR_OUTSIDE_LIMITS;
  if (e != CE_NONE) return e;

  Coordinate &target = previewTarget ? *previewTarget : this->target;
  target = *coords;

  if (transform.mountType == ALTAZM) transform.horToEqu(&target); else
  if (transform.mountType == ALTALT) transform.aaToEqu(&target); else transform.equToHor(&target);

  // east side of pier is always the default polar-home position
  // east side of pier - we're in the western sky and the HA's are positive
  // west side of pier - we're in the eastern sky and the HA's are negative

  Coordinate current = mount.getMountPosition(CR_MOUNT);

  if (!transform.meridianFlips) pierSideSelect = PSS_EAST_ONLY;

  bool pierSideBest = false;
  if (pierSideSelect == PSS_AUTO) {
    if (transform.mountType != ALTAZM && transform.mountType != ALTALT) {
      if (isGoto && (current.h < -Deg90 || current.h > Deg90)) pierSideSelect = PSS_WEST; else pierSideSelect = PSS_EAST;
    } else pierSideSelect = PSS_BEST;
  }
  if (pierSideSelect == PSS_BEST) {
    if (current.pierSide == PIER_SIDE_WEST) pierSideSelect = PSS_WEST; else pierSideSelect = PSS_EAST;
    pierSideBest = true;
  }
  if (pierSideSelect == PSS_SAME_ONLY) {
    if (current.pierSide == PIER_SIDE_WEST) pierSideSelect = PSS_WEST_ONLY; else pierSideSelect = PSS_EAST_ONLY;
  }

  bool eastReachable, westReachable;

  target.pierSide = current.pierSide;
  target.a1Correction = 0.0;

  double axis1TargetCorrectionE = 0.0;
  double axis1TargetCorrectionW = 0.0;
  e = limits.validateTarget(&target, &eastReachable, &westReachable, &axis1TargetCorrectionE, &axis1TargetCorrectionW, isGoto);
  if (e != CE_NONE) return e;

  double a1, a2, a1e, a1w, a2e, a2w;
  a1 = axis1.getInstrumentCoordinate();
  a2 = axis2.getInstrumentCoordinate();

  target.pierSide = PIER_SIDE_EAST;
  transform.mountToInstrument(&target, &a1e, &a2e);
  a1e += axis1TargetCorrectionE;

  target.pierSide = PIER_SIDE_WEST;
  transform.mountToInstrument(&target, &a1w, &a2w);
  a1w += axis1TargetCorrectionW;

  target.pierSide = current.pierSide;

  VF("MSG: Mount, set-target current axis1 "); V(radToDeg(a1)); VF(" and axis2 "); VL(radToDeg(a2));
  VF("MSG: Mount, set-target targetE axis1 "); V(radToDeg(a1e)); VF(" and axis2 "); VL(radToDeg(a2e));
  VF("MSG: Mount, set-target targetW axis1 "); V(radToDeg(a1w)); VF(" and axis2 "); VL(radToDeg(a2w));

  double eastDistance, westDistance;
  if (dist(a1, a1e) > dist(a2, a2e)) eastDistance = dist(a1, a1e); else eastDistance = dist(a2, a2e);
  if (dist(a1, a1w) > dist(a2, a2w)) westDistance = dist(a1, a1w); else westDistance = dist(a2, a2w);

  if (mount.isHome() && transform.mountType == GEM && park.state != PS_PARKING && home.state != HS_HOMING) {
    VLF("MSG: Mount, set-target destination from home based on HA");
    if (target.h < 0) pierSideSelect = PSS_WEST; else pierSideSelect = PSS_EAST;
  }

  target.pierSide = PIER_SIDE_NONE;

  if (pierSideSelect == PSS_EAST_ONLY) {
    VLF("MSG: Mount, set-target using PPS_EAST_ONLY");
    if (eastReachable) target.pierSide = PIER_SIDE_EAST;
  } else
  if (pierSideSelect == PSS_WEST_ONLY) {
    VLF("MSG: Mount, set-target using PPS_WEST_ONLY");
    if (westReachable) target.pierSide = PIER_SIDE_WEST;
  } else
  if (pierSideSelect == PSS_EAST) {
    VLF("MSG: Mount, set-target using PPS_EAST");
    if (westReachable && !eastReachable) target.pierSide = PIER_SIDE_WEST; else
    if (isGoto && westReachable && pierSideBest && westDistance < eastDistance) {
      VLF("MSG: Mount, set-target destination in alternate (W) orientation is closer");
      target.pierSide = PIER_SIDE_WEST; 
    } else
    if (eastReachable) target.pierSide = PIER_SIDE_EAST;
  } else
  if (pierSideSelect == PSS_WEST) {
    VLF("MSG: Mount, set-target using PPS_WEST");
    if (eastReachable && !westReachable) target.pierSide = PIER_SIDE_EAST; else
    if (isGoto && eastReachable && pierSideBest && eastDistance < westDistance) {
      VLF("MSG: Mount, set-target destination in normal (E) orientation is closer");
      target.pierSide = PIER_SIDE_EAST;
    } else
    if (westReachable) target.pierSide = PIER_SIDE_WEST;
  }

  if (target.pierSide == PIER_SIDE_NONE) {
    VLF("MSG: Mount, set-target destination outside limits");
    return CE_SLEW_ERR_OUTSIDE_LIMITS;
  }

  VF("MSG: Mount, set-target destination ");
  if (current.pierSide == PIER_SIDE_NONE) { VF("NONE"); } else
  if (current.pierSide == PIER_SIDE_EAST) { VF("EAST"); } else
  if (current.pierSide == PIER_SIDE_WEST) { VF("WEST"); } else { VF("?"); }
  if (current.pierSide == target.pierSide) { VF(" stays "); } else { VF(" to "); }
  if (target.pierSide == PIER_SIDE_NONE) { VLF("NONE"); } else
  if (target.pierSide == PIER_SIDE_EAST) { VLF("EAST"); } else
  if (target.pierSide == PIER_SIDE_WEST) { VLF("WEST"); } else { VLF("?"); }

  if (target.pierSide != PIER_SIDE_EAST && target.pierSide != PIER_SIDE_WEST) {
    VLF("MSG: Mount, set-target destination pier side defaults to EAST");
    target.pierSide = PIER_SIDE_EAST;
  }

  // adjust Axis1 coordinate range as needed to allow going past +/-180 degrees
  if (target.pierSide == PIER_SIDE_EAST) target.a1Correction = axis1TargetCorrectionE;
  if (target.pierSide == PIER_SIDE_WEST) target.a1Correction = axis1TargetCorrectionW;

  if (frame == TargetFrame::ObservedSky) transform.observedPlaceToMount(&target);
  else transform.setCoordinateAxes(&target);
  if (transform.mountType == ALTAZM) transform.horToEqu(&target); else
  if (transform.mountType == ALTALT) transform.aaToEqu(&target); else transform.equToHor(&target);

  transform.hourAngleToRightAscension(&target, false);

  return CE_NONE;
}

// stop any presently active goto
void Goto::abort() {
  if (state == GS_GOTO && stage > GG_READY_ABORT) stage = GG_READY_ABORT;
}

void Goto::rebaseSiderealTime(double radians) {
  if (state == GS_GOTO) target.r += radians;
}

// general status checks ahead of sync or goto
CommandError Goto::validate(bool preview) {
  #if ALIGN_MAX_NUM_STARS > 1
    if (transform.align.modelCalculating()) return CE_SLEW_ERR_UNSPECIFIED;
  #endif
  if ((!axis1.isEnabled() || !axis2.isEnabled()) && !(preview && (encodersPresent || mount.isHome()))) return CE_SLEW_ERR_IN_STANDBY;
  // Parking starts its own goto with PS_PARKING set and no active goto yet.
  if (park.state == PS_PARKED || (park.state == PS_PARKING && state != GS_NONE)) return CE_SLEW_ERR_IN_PARK;
  // Ordinary unsensed homing starts its own goto; direct centering does not.
  #if AXIS1_SECTOR_GEAR == ON || AXIS2_TANGENT_ARM == ON
    if (home.state == HS_HOMING) return CE_SLEW_IN_MOTION;
  #else
    if (home.state == HS_HOMING && (home.hasSense || state != GS_NONE)) return CE_SLEW_IN_MOTION;
  #endif
  if (state != GS_NONE)        return CE_SLEW_IN_SLEW;
  if (!preview) guide.stopPulseGuides();
  if (guide.state != GU_NONE && !(preview && guide.state == GU_PULSE_GUIDE)) return CE_SLEW_IN_MOTION;
  if (mount.isSlewing())       return CE_SLEW_IN_MOTION;
  if (limits.isGotoError())    return CE_SLEW_ERR_OUTSIDE_LIMITS;
  if (mount.motorFault())      return CE_SLEW_ERR_HARDWARE_FAULT;
  return CE_NONE;
}

// add an align star (at the current position relative to target)
CommandError Goto::alignAddStar(bool sync) {
  #if ALIGN_MAX_NUM_STARS > 1
    if (transform.align.modelCalculating()) return CE_SLEW_ERR_UNSPECIFIED;
  #endif
  if (park.state == PS_PARKED || park.state == PS_PARKING) return CE_SLEW_ERR_IN_PARK;
  if (home.state == HS_HOMING || state != GS_NONE || mount.isSlewing()) return CE_SLEW_IN_MOTION;
  if (alignState.currentStar > alignState.lastStar) return CE_PARAM_RANGE;

  CommandError e = limits.validateSyncPole(alignState.currentStar == 1 || sync ? gotoTarget.d : lastAlignTarget.d);
  if (e != CE_NONE) return e;

  // first star, get ready for a new pointing model, init/sync then call gta.addStar 
  if (alignState.currentStar == 1) {
    #if ALIGN_MAX_NUM_STARS > 1  
      transform.align.init(transform.mountType, site.location.latitude);
    #endif
    e = requestSync(gotoTarget, PSS_SAME_ONLY);
    lastAlignTarget = mount.getMountPosition(CR_MOUNT_ALL);
    transform.hourAngleToRightAscension(&lastAlignTarget, true);
  }

  // add an align star
  if (e == CE_NONE) {
    Coordinate mountPosition = mount.getMountPosition(CR_MOUNT_ALL);
    if (sync) { lastAlignTarget = gotoTarget; }

    // update the targets HA and Horizon coords as necessary
    transform.rightAscensionToHourAngle(&lastAlignTarget, true);
    if (transform.mountType == ALTAZM) transform.equToHor(&lastAlignTarget); else
    if (transform.mountType == ALTALT) transform.equToAa(&lastAlignTarget);

    #if ALIGN_MAX_NUM_STARS > 1
      e = transform.align.addStar(alignState.currentStar, alignState.lastStar, &lastAlignTarget, &mountPosition);
    #else
      UNUSED(mountPosition);
    #endif

    if (e == CE_NONE) alignState.currentStar++;
  }

  return e;
}

// reset the alignment model
void Goto::alignCancel() {
  pendingAlignmentStars = 0;
  alignState.currentStar = 0;
  alignState.lastStar = 0;
}

void Goto::alignReset() {
  alignCancel();
  #if ALIGN_MAX_NUM_STARS > 1
    transform.align.modelClear();
  #endif
}

void Goto::alignHomeDone(bool success) {
  uint8_t stars = pendingAlignmentStars;
  pendingAlignmentStars = 0;
  if (!stars || !success || !startupAuthority.trusted() || mount.motorFault() || mount.isSlewing() ||
      park.state == PS_PARKED || park.state == PS_PARKING) return;
  // An alignment starts with a fresh model after its prerequisite home succeeds.
  alignReset();
  mount.tracking(true);
  if (!mount.isTracking()) return;
  alignState.lastStar = stars;
  alignState.currentStar = 1;
  VLF("MSG: Mount, alignment started after home");
}

#if GOTO_FEATURE == ON
// set any additional destinations required for a goto
void Goto::waypoint(Coordinate *current) {
  // HA goes from +90...0..-90
  //                W   .   E
  // meridian flip, only happens for equatorial mounts

  stage = GG_WAYPOINT_HOME;

  // default goes straight to the home position
  destination = home.getPosition(CR_MOUNT);

  // if the home position is at 0 hours, we're done
  if (destination.h == 0.0) return;

  double d60 = degToRad(120);
  double d45 = degToRad(135);
  if (current->pierSide == PIER_SIDE_EAST) { d60 = Deg180 - d60; d45 = Deg180 - d45; }

  // decide if we should first move to 60 deg. HA (4 hours) to get away from the horizon limits
  if (current->a < Deg10 && fabs(start.h) > Deg90) { destination.h = d60; stage = GG_WAYPOINT_AVOID; return; }

  // decide if we should first move to 45 deg. HA (3 hours) to get away from the horizon limits
  // if at a low latitude and in the opposite sky, |HA| = 6 is very low on the horizon and we need
  // to delay arriving there during a meridian flip.  In the extreme case, where the user is very
  // near the Earths equator an Horizon limit of -10 or -15 may be necessary for proper operation
  if (current->a < Deg20 && site.locationEx.latitude.absval < Deg45) {
    if (site.location.latitude >= 0) {
      if (current->d <= Deg90 - site.location.latitude) { destination.h = d45; stage = GG_WAYPOINT_AVOID; }
    } else {
      if (current->d >= -Deg90 - site.location.latitude) { destination.h = d45; stage = GG_WAYPOINT_AVOID; }
    }
  }
}

// monitor goto
void Goto::poll() {
  // Check for an abort or motion error before a delayed axis can start.
  bool abortRequested = stage != GG_ABORT &&
    (stage == GG_READY_ABORT || axis1.motionError(DIR_BOTH) || axis2.motionError(DIR_BOTH));

  // start a delayed axis, a goto with an axis that failed to start is aborted
  bool startFailed = false;
  #if GOTO_SYNCHRONOUS == ON
    if (stage != GG_ABORT && !abortRequested) {
      CommandError e = gotoSynchronous.poll();
      if (e != CE_NONE) { DF("ERR: Mount, goto delayed axis start failed, code "); DL(e); startFailed = true; }
    }
  #endif

  // abort for a pending request, a motion error, or a failed delayed start
  if (abortRequested || startFailed) {
    VLF("MSG: Mount, goto abort requested");
    stage = GG_ABORT;
    meridianFlipHome.paused = false;
    meridianFlipHome.resume = false;
    axis1.autoSlewAbort();
    axis2.autoSlewAbort();
  }

  #if GOTO_SYNCHRONOUS == ON
    if (stage == GG_ABORT) gotoSynchronous.cancel();
  #endif

  #if GOTO_PLANNER == ON
    if (planPending) {
      if (stage == GG_ABORT) {
        planPending = false;
        slewPending = false;
        initialPlan = false;
        tasks.setPriority(taskHandle, 3);
        // Cleanup must also run on a normal-priority pass, after this callback returns.
        return;
      }
      CommandError e = planSegment();
      planPending = false;
      tasks.setPriority(taskHandle, 3);
      if (stage > GG_READY_ABORT && e != CE_NONE) { routeRefused = true; stage = GG_READY_ABORT; }
      return;
    }
    if (slewPending) {
      slewPending = false;
      if (stage > GG_READY_ABORT) {
        startSegment();
        return;
      }
    }
  #endif

  const unsigned long now = millis();

  // abort any goto that might hang!
  if (axis1.isSlewing()) {
    if (!axis1.nearTarget()) nearTargetTimeoutAxis1 = now;
    if (now - nearTargetTimeoutAxis1 > 15000U) {
      DLF("WRN: Mount, goto axis1 timed out aborting slew!");
      abort();
    }
  }
  if (axis2.isSlewing()) {
    if (!axis2.nearTarget()) nearTargetTimeoutAxis2 = now;
    if (now - nearTargetTimeoutAxis2 > 15000U) {
      DLF("WRN: Mount, goto axis2 timed out aborting slew!");
      abort();
    }
  }

  if (!mount.isSlewing()) {
    #if GOTO_SYNCHRONOUS == ON
      if (stage != GG_ABORT && gotoSynchronous.pending()) return;
    #endif
    // Stopping is not necessarily arrival: an axis may have been interrupted.
    if (stage > GG_READY_ABORT && (!axis1.motionCompleted() || !axis2.motionCompleted())) {
      VLF("WRN: Mount, goto stopped before both axes completed");
      stage = GG_ABORT;
    }
    #if GOTO_PLANNER == ON
      if (stage == GG_WAYPOINT_ROUTE) {
        VLF("MSG: Mount, goto route waypoint reached");
        if (!gotoPlanner.nextWaypoint(&destination)) { stage = routeStage; destination = routeDestination; }
        if (!startSegment()) goto skip;
      } else
    #endif

    if (stage == GG_WAYPOINT_AVOID) {
      VLF("MSG: Mount, goto waypoint reached");
      stage = GG_WAYPOINT_HOME;
      destination = home.getPosition(CR_MOUNT);
      #if GOTO_PLANNER == ON
        queuePlan();
        return;
      #else
        if (!startSegment()) goto skip;
      #endif
    } else

    if (stage == GG_WAYPOINT_HOME) {
      if (settings.meridianFlipHomeMode == MFHM_PAUSE && !meridianFlipHome.resume) { meridianFlipHome.paused = true; goto skip; }
      meridianFlipHome.paused = false;
      meridianFlipHome.resume = false;

      VLF("MSG: Mount, goto home reached");
      stage = GG_NEAR_DESTINATION_START;
      destination = target;
      #if GOTO_PLANNER == ON
        queuePlan();
        return;
      #else
        if (!startSegment()) goto skip;
      #endif
    } else

    if (stage == GG_NEAR_DESTINATION_START) {
      if (nearDestinationRefineStages >= 1) {
        VLF("MSG: Mount, goto near destination wait started");
        nearDestinationTimeout = now + GOTO_SETTLE_TIME;
        stage = GG_NEAR_DESTINATION_WAIT;
      } else stage = GG_NEAR_DESTINATION;
    } else

    if (stage == GG_NEAR_DESTINATION_WAIT) {
      if ((long)(now - nearDestinationTimeout) > 0) {
        VLF("MSG: Mount, goto near destination wait done");
        stage = GG_NEAR_DESTINATION;
      }
    } else

    if (stage == GG_NEAR_DESTINATION) {
      if (nearDestinationRefineStages >= 1) {

        if (--nearDestinationRefineStages) stage = GG_NEAR_DESTINATION_START; else stage = GG_DESTINATION;

        VLF("MSG: Mount, goto near destination reached");
        destination = target;
        if (!alignActive() || GOTO_OFFSET_ALIGN == OFF) {
          slewDestinationDistHA = 0.0;
          slewDestinationDistDec = 0.0;
        }
        if (!startSegment()) goto skip;
      } else {
        stage = GG_DESTINATION;
        VLF("MSG: Mount, goto near destination skipped");
      }
    } else

    if (stage == GG_DESTINATION || stage == GG_ABORT) {
      VLF("MSG: Mount, goto destination reached");
      state = GS_NONE;
      mount.update();

      // back to normal motor frequencies
      axis1.setFrequencyScale(1.0F);
      axis2.setFrequencyScale(1.0F);
      #if GOTO_SYNCHRONOUS == ON
        updateAccelerationRates();
      #endif

      // kill this monitor
      tasks.setDurationComplete(taskHandle);
      taskHandle = 0;
      VLF("MSG: Mount, goto monitor task terminated");

      // check if parking and mark as finished or unparked as needed
      if (park.state == PS_PARKING) {
        if (stage == GG_ABORT) park.requestAborted(); else park.requestDone();
      }

      // check if homing
      if (home.state == HS_HOMING) {
        if (stage == GG_ABORT) home.requestAborted(); else home.requestDone();
      }

      // reset goto stage
      stage = GG_NONE;

      mountStatus.soundAlert();

      return;
    }
  }

  // adjust rates near the horizon to help avoid exceeding the minimum altitude limit
  if (limits.hasSoftwareLimits() && transform.isEquatorial() && MOUNT_HORIZON_AVOIDANCE == ON) {
    if (site.locationEx.latitude.absval > degToRad(10.0)) {
      static float last_a2 = 0;
      Coordinate coords = mount.getMountPosition(CR_MOUNT_ALT);
      float a2 = site.locationEx.latitude.sign*coords.d;

      // range 0.2 to 1.0, where a larger distance has less slowdown effect
      float slowdownFactor = radToDeg(coords.a - limits.settings.altitude.min)/(SLEW_ACCELERATION_DIST*2.0);

      // constrain
      if (slowdownFactor > 1.0F) slowdownFactor = 1.0F;
      if (slowdownFactor < 0.2F) slowdownFactor = 0.2F;

      // if Dec is decreasing slow down the Dec axis, if Dec is increasing slow down the RA axis
      float sfr = 0.5F/FRACTIONAL_SEC;
      float slowdownFactor1 = 1.0F;
      float slowdownFactor2 = 1.0F;
      static float slowdownFactor1a = 1.0F;
      static float slowdownFactor2a = 1.0F;
      #if GOTO_SYNCHRONOUS == ON
        slowdownFactor1 = slowdownFactor;
        slowdownFactor2 = slowdownFactor;
      #else
        if (a2 < last_a2) slowdownFactor2 = slowdownFactor; else slowdownFactor1 = slowdownFactor;
      #endif

      if (slowdownFactor1a < slowdownFactor1) { slowdownFactor1a += sfr; }
      if (slowdownFactor1a > slowdownFactor1) { slowdownFactor1a -= sfr; }
      if (slowdownFactor1a > 1.0F) slowdownFactor1a = 1.0F;
      if (slowdownFactor1a < 0.2F) slowdownFactor1a = 0.2F;
      if (slowdownFactor2a < slowdownFactor2) { slowdownFactor2a += sfr; }
      if (slowdownFactor2a > slowdownFactor2) { slowdownFactor2a -= sfr; }
      if (slowdownFactor2a > 1.0F) slowdownFactor2a = 1.0F;
      if (slowdownFactor2a < 0.2F) slowdownFactor2a = 0.2F;

      axis1.setFrequencyScale(slowdownFactor1a);
      axis2.setFrequencyScale(slowdownFactor2a);

      last_a2 = a2;
    } else {
      axis1.setFrequencyScale(1.0F);
      axis2.setFrequencyScale(1.0F);
    }
  }

  skip:

  // keep updating the axis targets to match the mount target
  // but allow timeout to stop tracking to guarantee synchronization
  if (AXIS1_TARGET_TOLERANCE != 0.0F || AXIS2_TARGET_TOLERANCE != 0.0F || !axis1.nearTarget() || !axis2.nearTarget()) nearTargetTimeout = millis();

  if (mount.isTracking()) {
    target.r += siderealToRad(mount.trackingRateOffsetRA)/FRACTIONAL_SEC;
    target.d += siderealToRad(mount.trackingRateOffsetDec)/FRACTIONAL_SEC;
    transform.rightAscensionToHourAngle(&target, false);
    if (stage >= GG_NEAR_DESTINATION_START) {
      if (millis() - nearTargetTimeout < 5000U) {
        Coordinate nearTarget = target;
        nearTarget.h -= slewDestinationDistHA;
        nearTarget.d -= slewDestinationDistDec;

        if (transform.mountType == ALTAZM) transform.equToHor(&nearTarget); else
        if (transform.mountType == ALTALT) transform.equToAa(&nearTarget);

        double a1, a2;
        transform.mountToInstrument(&nearTarget, &a1, &a2);

        axis1.setTargetCoordinate(a1 + nearTarget.a1Correction);
        axis2.setTargetCoordinate(a2);
      }
    }
  }
}

// start the next segment of a goto in progress, a segment that fails to start aborts the goto
bool Goto::startSegment() {
  CommandError e = startAutoSlew();
  if (e == CE_NONE) return true;
  DF("ERR: Mount, goto segment start failed, code "); DL(e);
  axis1.autoSlewAbort();
  axis2.autoSlewAbort();
  #if GOTO_SYNCHRONOUS == ON
    gotoSynchronous.cancel();
  #endif
  meridianFlipHome.paused = false;
  meridianFlipHome.resume = false;
  stage = GG_ABORT;
  return false;
}

// start slews with approach correction and parking/homing support
CommandError Goto::startAutoSlew() {
  CommandError e;

  const unsigned long now = millis();
  nearTargetTimeoutAxis1 = now;
  nearTargetTimeoutAxis2 = now;

  bool offset = stage == GG_NEAR_DESTINATION || stage == GG_DESTINATION;
  #if GOTO_SYNCHRONOUS == ON
    // while tracking poll() aims this leg at the offset point, so the axes are scaled for that point
    if (stage == GG_NEAR_DESTINATION_START && mount.isTracking()) offset = true;
  #endif
  if (offset) {
    destination.h -= slewDestinationDistHA;
    destination.d -= slewDestinationDistDec;
  }

  double a1, a2;
  transform.mountToInstrument(&destination, &a1, &a2);

  if (stage == GG_DESTINATION && park.state == PS_PARKING) {
    axis1.setTargetCoordinatePark(a1 + destination.a1Correction);
    axis2.setTargetCoordinatePark(a2);
  } else {
    axis1.setTargetCoordinate(a1 + destination.a1Correction);
    axis2.setTargetCoordinate(a2);
  }

  VF("MSG: Mount, goto target coordinates set (a1="); V(radToDeg(a1)); VF(" deg, a2="); V(radToDeg(a2)); VLF(" deg)");

  mountStatus.wake();

  #if GOTO_SYNCHRONOUS == ON
    e = gotoSynchronous.start(radsPerSecondCurrent, radsPerSecondCurrent*((float)(AXIS2_SLEW_RATE_PERCENT)/100.0F));
  #else
    e = axis1.autoGoto(radsPerSecondCurrent);
    if (e == CE_NONE) e = axis2.autoGoto(radsPerSecondCurrent*((float)(AXIS2_SLEW_RATE_PERCENT)/100.0F));
  #endif

  nearTargetTimeout = millis();

  return e;
}

#if GOTO_PLANNER == ON
void Goto::queuePlan(bool initial) {
  planPending = true;
  slewPending = true;
  initialPlan = initial;
  tasks.setPriority(taskHandle, 7);
}

// ask the planning engine for a route to the destination, the first waypoint becomes the destination
CommandError Goto::planSegment() {
  const GotoStage plannedStage = stage;
  Coordinate plannedDestination = destination;
  if (initialPlan) {
    initialPlan = false;
    CommandError e = checkApproach();
    if (state != GS_GOTO || stage != plannedStage) return CE_NONE;
    if (e != CE_NONE) return e;

    // Preserve the upfront route check from home, but perform it before motion at background priority.
    if (plannedStage == GG_WAYPOINT_HOME || plannedStage == GG_WAYPOINT_AVOID) {
      Coordinate homePosition = home.getPosition(CR_MOUNT);
      Coordinate fromHome = transform.instrumentToMount(homePosition.a1, homePosition.a2);
      Coordinate aim = aimPoint(target, GG_NEAR_DESTINATION_START);
      e = gotoPlanner.plan(&fromHome, &aim, GG_NEAR_DESTINATION_START);
      if (state != GS_GOTO || stage != plannedStage) return CE_NONE;
      if (e != CE_NONE) {
        VF("MSG: Mount, goto refused, no route on from home, error "); VL(e);
        return e;
      }
    }
  }

  Coordinate current = transform.instrumentToMount(axis1.getInstrumentCoordinate(), axis2.getInstrumentCoordinate());
  Coordinate aim = aimPoint(plannedDestination, plannedStage);
  CommandError e = gotoPlanner.plan(&current, &aim, plannedStage);
  // Yielded commands may cancel the goto. Never publish a route over the abort request.
  if (state != GS_GOTO || stage != plannedStage) return CE_NONE;
  if (e != CE_NONE) { VF("MSG: Mount, goto route refused with error "); VL(e); return e; }

  Coordinate waypoint;
  if (gotoPlanner.nextWaypoint(&waypoint)) {
    VLF("MSG: Mount, goto route planned");
    routeStage = plannedStage;
    routeDestination = plannedDestination;
    stage = GG_WAYPOINT_ROUTE;
    destination = waypoint;
  }
  return CE_NONE;
}

Coordinate Goto::aimPoint(Coordinate destination, GotoStage stage) {
  bool offset = stage == GG_NEAR_DESTINATION || stage == GG_DESTINATION;
  // while tracking the first leg to the target ends at the approach point, aimed there by startAutoSlew() or poll()
  if (stage == GG_NEAR_DESTINATION_START && mount.isTracking()) offset = true;
  if (offset) {
    destination.h -= slewDestinationDistHA;
    destination.d -= slewDestinationDistDec;
  }
  return destination;
}

// refuse a target inside a goto zone; the GOTO_OFFSET approach point must keep clear of every zone and limit, with a
// clear leg from it to the target, else the goto goes to the target without it (as it would with GOTO_OFFSET 0)
CommandError Goto::checkApproach() {
  CommandError e = gotoPlanner.checkTarget(&target, false);
  if (e != CE_NONE) return e;
  if (slewDestinationDistHA == 0.0 && slewDestinationDistDec == 0.0) return CE_NONE;

  Coordinate approach = target;
  approach.h -= slewDestinationDistHA;
  approach.d -= slewDestinationDistDec;
  // past the pole the approach point isn't a position the planning engine can convert
  bool clear = fabs(approach.d) <= Deg90;
  if (clear) clear = gotoPlanner.checkTarget(&approach, true) == CE_NONE;
  if (clear) clear = gotoPlanner.checkLeg(&approach, &target, true) == CE_NONE;
  if (!clear) {
    VLF("MSG: Mount, goto approach point isn't clear, going to the target without it");
    slewDestinationDistHA = 0.0;
    slewDestinationDistDec = 0.0;
  }
  return CE_NONE;
}
#endif
#endif

// update acceleration rates for goto and guiding
void Goto::updateAccelerationRates() {
  radsPerSecondCurrent = (1000000.0F/settings.usPerStepCurrent)/(float)axis1.getStepsPerMeasure();
  rate = radsPerSecondCurrent;
  #if GOTO_FEATURE == ON
    float secondsToAccelerate = (degToRadF((float)(SLEW_ACCELERATION_DIST))/radsPerSecondCurrent)*2.0F;
    float secondsToAccelerateAbort = (degToRadF((float)(SLEW_RAPID_STOP_DIST))/radsPerSecondCurrent)*2.0F;
  #else
    float secondsToAccelerate = (degToRadF((float)(5.0F))/radsPerSecondCurrent)*2.0F;
    float secondsToAccelerateAbort = (degToRadF((float)(2.0F))/radsPerSecondCurrent)*2.0F;
  #endif
  axis1.setSlewAccelerationRate(radsPerSecondCurrent/secondsToAccelerate);
  axis1.setSlewAccelerationRateAbort(radsPerSecondCurrent/secondsToAccelerateAbort);
  axis2.setSlewAccelerationRate(radsPerSecondCurrent/secondsToAccelerate);
  axis2.setSlewAccelerationRateAbort(radsPerSecondCurrent/secondsToAccelerateAbort);
  #if GOTO_SYNCHRONOUS == ON
    gotoSynchronous.setAccelerationRates(radsPerSecondCurrent/secondsToAccelerate, radsPerSecondCurrent/secondsToAccelerateAbort);
  #endif
}

// estimate average microseconds per step lower limit
float Goto::usPerStepLowerLimit() {
  // basis is platform/clock-rate specific (for square wave)
  float r_us = HAL_MAXRATE_LOWER_LIMIT;
  
  // higher speed ISR code path?
  #if STEP_WAVE_FORM == PULSE || STEP_WAVE_FORM == DEDGE
    r_us /= 1.6F;
  #endif

  // average required goto us rates for each axis with any micro-step mode switching applied
  float r_us_axis1 = r_us/axis1.getStepsPerStepSlewing();
  float r_us_axis2 = r_us/axis2.getStepsPerStepSlewing();

  #if STEP_DIR_PIO == ON
    const float maxSteps1 = axis1.motor->getFrequencyStepsMax();
    const float maxSteps2 = axis2.motor->getFrequencyStepsMax();
    if (maxSteps1 > 0) r_us_axis1 = 1000000.0F/maxSteps1;
    if (maxSteps2 > 0) r_us_axis2 = 1000000.0F/maxSteps2;
    if (maxSteps1 > 0 || maxSteps2 > 0) {
      // The axes have independent generators. Constrain the common angular slew
      // rate to the slower axis, including gearing and the axis2 rate multiplier.
      const float axis2Scale = (axis2.getStepsPerMeasure()/axis1.getStepsPerMeasure())*((float)AXIS2_SLEW_RATE_PERCENT/100.0F);
      return fmax(r_us_axis1, r_us_axis2*axis2Scale);
    }
  #endif

  // average in axis2 step rate scaling for drives where the reduction ratio isn't equal
  r_us = (1.0F/(1.0F/r_us_axis1 + 1.0F/r_us_axis2))*2.0F;

  // return rate in us units
  return r_us;
}

Goto goTo;

#endif
