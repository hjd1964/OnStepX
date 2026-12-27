//--------------------------------------------------------------------------------------------------
// telescope mount control, guiding

#include "Guide.h"

#ifdef MOUNT_PRESENT

#include "../../../lib/tasks/OnTask.h"
#include "../../../lib/nv/Nv.h"

#include "../../../libApp/commands/ProcessCmds.h"

#include "../../Telescope.h"
#include "../Mount.h"
#include "../goto/Goto.h"
#include "../home/Home.h"
#include "../park/Park.h"
#include "../pec/Pec.h"
#include "../home/Home.h"
#include "../limits/Limits.h"
#include "../startupAuthority/StartupAuthority.h"
#include "../status/Status.h"

inline void guideWrapper() { guide.poll(); home.poll(); }

void Guide::finalizeTimeLimit(unsigned long &guideTimeLimit) {
  if (!limits.isMotionAllowed()) guideTimeLimit = GUIDE_TIME_NO_LIMITS*1000UL;
  if (guideTimeLimit == 0) guideTimeLimit = 0x1FFFFFFF; // unlimited 0 means the maximum period, about 49 days
}

void Guide::init() {

  nvKey = nv().kv().computeKey("GUIDE_SETTINGS");
  if (!nv().kv().getOrInit(nvKey, settings.pulseRateSelect)) { DLF("WRN: Nv, init failed for GUIDE_SETTINGS"); }

  settings.axis1RateSelect = GR_20X;
  settings.axis2RateSelect = GR_20X;
  settings.pulseRateSelect = constrain(settings.pulseRateSelect, GR_QUARTER, GR_1X);

  // start guide monitor task
  VF("MSG: Mount, start guide monitor task (rate "); V(FRACTIONAL_SEC_US/2); VF("us priority 3)... ");
  int taskHandle = tasks.add(0, 0, true, 3, guideWrapper, "MtGuide");
  tasks.setPeriodMicros(taskHandle, FRACTIONAL_SEC_US/2);
  if (taskHandle) { VLF("success"); }
  else { VLF("FAILED!"); DLF("ERR: Mount, guide/home monitor task failed"); }
}

// All RA correction-rate changes account for the old interval first, including
// continuous low-rate guiding, timed pulses, reversals, and transitions to slews.
void Guide::setRateAxis1(float rate) {
  #if AXIS1_PEC == ON
    pec.accumulateGuideSteps();
  #endif
  rateAxis1 = rate;
}

// start guide at a given direction and rate on Axis1
CommandError Guide::startAxis1(GuideAction guideAction, GuideRateSelect rateSelect, unsigned long guideTimeLimit, bool pulseGuide) {
  if (guideAction == GA_NONE) return CE_NONE;
  if (!pulseGuide && (state == GU_HOME_GUIDE || state == GU_HOME_GUIDE_ABORT)) return CE_NONE;

  CommandError e = validate(1, guideAction, pulseGuide);
  if (e != CE_NONE) return e;

  float rate = rateSelectToRate(rateSelect, 1);
  const bool usePulseGuide = limits.isMotionAllowed() && rate <= 2 && (pulseGuide || rateSelect != GR_CUSTOM) &&
                             state < GU_GUIDE && !mount.isSlewing();

  if (!usePulseGuide && state == GU_PULSE_GUIDE) stop();

  guideActionAxis1 = guideAction;
  finalizeTimeLimit(guideTimeLimit);
  guideFinishTimeAxis1 = millis() + guideTimeLimit;

  if (rate <= 2) {
    axis1.setPowerDownOverrideTime(300000UL);
    axis2.setPowerDownOverrideTime(300000UL);
  }

  if (usePulseGuide) {
    backlashEnableControl(false);
    state = GU_PULSE_GUIDE;
    if (guideAction == GA_REVERSE) { VF("MSG: Guide, Axis1 rev @"); setRateAxis1(-rate); } else { VF("MSG: Guide, Axis1 fwd @"); setRateAxis1(rate); }
    V(rate); VL("X");
    mount.update();
  } else {
    setRateAxis1(0.0F);
    state = GU_GUIDE;
    backlashEnableControl(true);
    if (rateSelect != GR_CUSTOM) {
      if (guideAction == GA_REVERSE) rate -= mount.trackingRateAxis1; else rate += mount.trackingRateAxis1;
    }
    axis1.setFrequencySlew(degToRadF(rate/240.0F));
    axis1AutoSlew(guideAction);
  }

  return CE_NONE;
}

// stop guide on Axis1, use GA_BREAK to stop in either direction or specifiy the direction to be stopped GA_FORWARD or GA_REVERSE
// set abort true to rapidly stop (broken limit, etc)
void Guide::stopAxis1(GuideAction stopDirection, bool abort) {
  #if GOTO_FEATURE == ON
    if (!abort && goTo.state != GS_NONE) return;
  #endif
  if (state == GU_HOME_GUIDE && !abort) { this->abort(); return; }

  if (guideActionAxis1 > GA_BREAK || axis1.isSlewing() || rateAxis1 != 0.0F) {
    if (stopDirection != GA_BREAK && guideActionAxis1 > GA_BREAK && guideActionAxis1 != stopDirection && guideActionAxis1 != GA_HOME) return;
    setRateAxis1(0.0F);
    // Stop the actual slew even if a pulse left a nonzero correction rate.
    if (axis1.isSlewing()) {
      guideActionAxis1 = GA_BREAK;
      if (abort) axis1.autoSlewAbort(); else axis1.autoSlewStop();
    } else {
      VLF("MSG: Guide, Axis1 stopped");
      guideActionAxis1 = GA_NONE;
    }
    mount.update();
  }
}

// start guide at a given direction and rate on Axis2
CommandError Guide::startAxis2(GuideAction guideAction, GuideRateSelect rateSelect, unsigned long guideTimeLimit, bool pulseGuide) {
  if (guideAction == GA_NONE) return CE_NONE;
  if (!pulseGuide && (state == GU_HOME_GUIDE || state == GU_HOME_GUIDE_ABORT)) return CE_NONE;

  CommandError e = validate(2, guideAction, pulseGuide); // if successful always sets pierSide
  if (e != CE_NONE) return e;

  float rate = rateSelectToRate(rateSelect, 2);
  float fastestRate = rateSelectToRate(GR_MAX, 2)*((float)(AXIS2_SLEW_RATE_PERCENT)/100.0F);
  if (rate > fastestRate) rate = fastestRate;

  const bool usePulseGuide = limits.isMotionAllowed() && rate <= 2 && (pulseGuide || rateSelect != GR_CUSTOM) &&
                             state < GU_GUIDE && !mount.isSlewing();

  if (!usePulseGuide && state == GU_PULSE_GUIDE) stop();

  guideActionAxis2 = guideAction;
  finalizeTimeLimit(guideTimeLimit);
  guideFinishTimeAxis2 = millis() + guideTimeLimit;

  if (rate <= 2) {
    axis1.setPowerDownOverrideTime(300000UL);
    axis2.setPowerDownOverrideTime(300000UL);
  }

  if (usePulseGuide) {
    state = GU_PULSE_GUIDE;
    backlashEnableControl(false);
    if (pierSide == PIER_SIDE_WEST) { if (guideAction == GA_FORWARD) guideAction = GA_REVERSE; else guideAction = GA_FORWARD; };
    if (guideAction == GA_REVERSE) { VF("MSG: Guide, Axis2 rev @"); rateAxis2 = -rate; } else { VF("MSG: Guide, Axis2 fwd @"); rateAxis2 = rate; }
    V(rate); VL("X");
    mount.update();
  } else {
    rateAxis2 = 0.0F;
    state = GU_GUIDE;
    backlashEnableControl(true);
    if (rateSelect != GR_CUSTOM) {
      if (guideAction == GA_REVERSE) rate -= mount.trackingRateAxis2; else rate += mount.trackingRateAxis2;
    }
    axis2.setFrequencySlew(degToRadF(rate/240.0F));
    axis2AutoSlew(guideAction);
  }

  return CE_NONE;
}

// stop guide on Axis2, use GA_BREAK to stop in either direction or specifiy the direction to be stopped GA_FORWARD or GA_REVERSE
// set abort true to rapidly stop (broken limit, etc)
void Guide::stopAxis2(GuideAction stopDirection, bool abort) {
  #if GOTO_FEATURE == ON
    if (!abort && goTo.state != GS_NONE) return;
  #endif
  if (state == GU_HOME_GUIDE && !abort) { this->abort(); return; }

  if (guideActionAxis2 > GA_BREAK || axis2.isSlewing() || rateAxis2 != 0.0F) {
    if (stopDirection != GA_BREAK && guideActionAxis2 > GA_BREAK && guideActionAxis2 != stopDirection && guideActionAxis2 != GA_HOME) return;
    rateAxis2 = 0.0F;
    // Stop the actual slew even if a pulse left a nonzero correction rate.
    if (axis2.isSlewing()) {
      guideActionAxis2 = GA_BREAK;
      if (abort) axis2.autoSlewAbort(); else axis2.autoSlewStop();
    } else {
      VLF("MSG: Guide, Axis2 stopped");
      guideActionAxis2 = GA_NONE;
    }
    mount.update();
  }
}

// start spiral guide at the specified rate (spiral size is porportional to rate)
CommandError Guide::startSpiral(GuideRateSelect rateSelect, unsigned long guideTimeLimit) {
  if (state == GU_SPIRAL_GUIDE) { stop(); return CE_NONE; }
  if (guideActionAxis1 != GA_NONE || guideActionAxis2 != GA_NONE) return CE_SLEW_IN_MOTION;
  if (!limits.isMotionAllowed()) return CE_SLEW_ERR_OUTSIDE_LIMITS;

  CommandError e = validate(0, GA_SPIRAL);
  if (e != CE_NONE) return e;

  backlashEnableControl(true);

  if (rateSelect < GR_2X)       rateSelect = GR_2X;
  if (rateSelect > GR_HALF_MAX) rateSelect = GR_HALF_MAX;
  spiralGuideRateSelect = rateSelect;

  VF("MSG: guideSpiralStart(), using guide rates to "); V(rateSelectToRate(spiralGuideRateSelect)); VL("X");

  finalizeTimeLimit(guideTimeLimit);
  spiralStartTime = millis();
  guideFinishTimeAxis1 = spiralStartTime + guideTimeLimit;
  guideFinishTimeAxis2 = guideFinishTimeAxis1;

  // setup and call the polling routine once to start the guides
  Coordinate location = mount.getMountPosition(CR_MOUNT);
  spiralScaleAxis1 = cos(location.a2);
  spiralPoll();

  state = GU_SPIRAL_GUIDE;
  return CE_NONE;
}

// start guide home (for use with home switches)
CommandError Guide::startHome() {
  #if GOTO_FEATURE == ON
    if (state == GU_HOME_GUIDE) { abort(); return CE_NONE; }
    if (guideActionAxis1 != GA_NONE || guideActionAxis2 != GA_NONE) return CE_SLEW_IN_MOTION;

    CommandError e = validate(0, GA_HOME);
    if (e != CE_NONE) return e;

    backlashEnableControl(true);

    // use guiding and switches to find home
    mountStatus.soundAlert();
    state = GU_HOME_GUIDE;

    #if AXIS1_SECTOR_GEAR == ON || AXIS2_TANGENT_ARM == OFF
      guideFinishTimeAxis1 = millis() + (unsigned long)(GUIDE_HOME_TIME_LIMIT * 1000.0);
      guideActionAxis1 = GA_HOME;
      axis1.setFrequencySlew(goTo.rate);
      e = axis1.autoSlewHome();
      if (e != CE_NONE) { abort(); return e; }
    #endif

    #if AXIS1_SECTOR_GEAR == OFF || AXIS2_TANGENT_ARM == ON
      guideFinishTimeAxis2 = millis() + (unsigned long)(GUIDE_HOME_TIME_LIMIT * 1000.0);
      guideActionAxis2 = GA_HOME;
      axis2.setFrequencySlew(goTo.rate*((float)(AXIS2_SLEW_RATE_PERCENT)/100.0F));
      e = axis2.autoSlewHome();
      if (e != CE_NONE) { abort(); return e; }
    #endif
  #else
    DLF("WRN: Mount, sensed home rejected because goto is disabled");
    return CE_SLEW_ERR_UNSPECIFIED;
  #endif
  return CE_NONE;
}

// stop both axes of guide
void Guide::stop() {
  stopAxis1();
  stopAxis2();
}

void Guide::stopPulseGuides() {
  if (state != GU_PULSE_GUIDE) return;
  stop();
  poll();
}

// abort both axes of guide
void Guide::abort() {
  if (state == GU_HOME_GUIDE) {
    VLF("MSG: Mount, aborting home guide");
    state = GU_HOME_GUIDE_ABORT;
  }
  stopAxis1(GA_BREAK, true);
  stopAxis2(GA_BREAK, true);
}

// keep guide rate <= half max
float Guide::limitGuideRate(float rate) {
  #if GOTO_FEATURE == ON
    float rateLimit = radToDegF(goTo.rate)*120.0F;
    if (rate > rateLimit) rate = rateLimit;
  #endif
  return rate;
}

// return guide rate (sidereal x) for guide rate selection
float Guide::rateSelectToRate(GuideRateSelect rateSelect, uint8_t axis) {
  switch (rateSelect) {
    case GR_QUARTER: return 0.25F;
    case GR_HALF: return 0.5F;
    case GR_1X: return 1.0F;
    case GR_2X: return 2.0F;
    case GR_4X: return limitGuideRate(4.0F);
    case GR_8X: return limitGuideRate(8.0F);
    case GR_20X: return limitGuideRate(20.0F);
    #if GOTO_FEATURE == ON
      case GR_48X: return limitGuideRate(48.0F);
      case GR_HALF_MAX: return radToDegF(goTo.rate)*120.0F;
      case GR_MAX: return radToDegF(goTo.rate)*240.0F;
    #else
      case GR_48X: return limitGuideRate(20.0F);
      case GR_HALF_MAX: return limitGuideRate(20.0F);
      case GR_MAX: return limitGuideRate(20.0F);
    #endif
    case GR_CUSTOM: if (axis == 1) return customRateAxis1; else if (axis == 2) return customRateAxis2; else return 0.0F;
    default: return 0.0F;
  }
}

// valid guide for Axis1
bool Guide::validAxis1(GuideAction guideAction) {
  Coordinate location = mount.getMountPosition(CR_MOUNT_ALT);

  if (!limits.isEnabled() || !limits.hasSoftwareLimits()) return true;

  #if AXIS1_SECTOR_GEAR == ON
    location.a1 = axis1.getMotorPosition();
  #endif

  // for Fork and Alt/Azm mounts limits are based on shaft angles
  // so convert axis1 into normal PIER_SIDE_EAST coordinates
  if (transform.mountType != GEM && location.pierSide == PIER_SIDE_WEST) location.a1 += Deg180;

  if (guideAction == GA_REVERSE || guideAction == GA_SPIRAL) {
    if (transform.mountType == GEM && location.pierSide == PIER_SIDE_EAST) {
      if (location.h < -limits.settings.pastMeridianE) return false;
    }
    if (location.a1 < axis1.getLimitMin()) return false;
  }

  if (guideAction == GA_FORWARD || guideAction == GA_SPIRAL) {
    if (transform.mountType == GEM && location.pierSide == PIER_SIDE_WEST) {
      if (location.h > limits.settings.pastMeridianW) return false;
    }
    if (location.a1 > axis1.getLimitMax()) return false;
  }
  return true;
}

// valid guide for Axis2
bool Guide::validAxis2(GuideAction guideAction) {
  Coordinate location = mount.getMountPosition(CR_MOUNT_ALT);
  pierSide = location.pierSide;

  if (!limits.isEnabled() || !limits.hasSoftwareLimits()) return true;

  #if AXIS2_TANGENT_ARM == ON
    location.a2 = axis2.getMotorPosition();
  #endif

  if (flt(location.a2, axis2.getLimitMin())) {
    if (guideAction == GA_REVERSE || guideAction == GA_SPIRAL) return false;
  }

  if (fgt(location.a2, axis2.getLimitMax())) {
    if (guideAction == GA_FORWARD || guideAction == GA_SPIRAL) return false;
  }

  if (guideAction == GA_SPIRAL) {
    if (fabs(location.a2) > degToRad(75.0)) return false;
  }

  return true;
}

// general validation of guide request
CommandError Guide::validate(int axis, GuideAction guideAction, bool pulseGuide) {
  if (guideAction != GA_HOME && home.state == HS_HOMING) return CE_SLEW_IN_MOTION;
  if (pulseGuide) {
    if (state >= GU_GUIDE || mount.isSlewing()) return CE_SLEW_IN_MOTION;
    #if GOTO_FEATURE == ON
      if (goTo.state != GS_NONE || home.state == HS_HOMING || park.state == PS_PARKING) return CE_SLEW_IN_MOTION;
    #endif
    if (!limits.isMotionAllowed()) return CE_SLEW_ERR_OUTSIDE_LIMITS;
  }

  if ((guideAction == GA_SPIRAL || guideAction == GA_HOME) && mount.isSlewing()) return CE_SLEW_IN_MOTION;

  #if GOTO_FEATURE == ON
    if (park.state == PS_PARKED) return CE_SLEW_ERR_IN_PARK;
    if (goTo.state != GS_NONE) return CE_SLEW_IN_MOTION;
  #endif

  if (guideAction != GA_HOME) {
    CommandError e = startupAuthority.validateManualMotion();
    if (e != CE_NONE) {
      DLF("WRN: Guide, slew rejected because startup authority/limits are not ready");
      return e;
    }
  }

  if (axis == 1 || guideAction == GA_SPIRAL) {
    if (!validAxis1(guideAction)) return CE_SLEW_ERR_OUTSIDE_LIMITS;
    if (settings.axis1RateSelect < 3) {
      if (limits.isError() || axis1.motionError(DIR_BOTH)) return CE_SLEW_ERR_OUTSIDE_LIMITS;
    }
  }

  if (axis == 2 || guideAction == GA_SPIRAL) {
    if (!validAxis2(guideAction)) return CE_SLEW_ERR_OUTSIDE_LIMITS;
    if (settings.axis2RateSelect < 3) {
      if (limits.isError() || axis2.motionError(DIR_BOTH)) return CE_SLEW_ERR_OUTSIDE_LIMITS;
    }
  }

  if (!mount.isEnabled()) {
    mount.enable(true);
    if (!mount.isEnabled()) return CE_SLEW_ERR_IN_STANDBY;
  }

  if (mount.motorFault()) return CE_SLEW_ERR_HARDWARE_FAULT;

  mountStatus.wake();

  return CE_NONE;
}

// start axis1 movement
void Guide::axis1AutoSlew(GuideAction guideAction) {
  if (guideAction == GA_REVERSE) axis1.autoSlew(DIR_REVERSE); else
    if (guideAction == GA_FORWARD) axis1.autoSlew(DIR_FORWARD);
}

// start axis2 movement
void Guide::axis2AutoSlew(GuideAction guideAction) {
  Coordinate location = mount.getMountPosition(CR_MOUNT);
  if (location.pierSide == PIER_SIDE_WEST) {
    if (guideAction == GA_REVERSE) axis2.autoSlew(DIR_FORWARD); else
      if (guideAction == GA_FORWARD) axis2.autoSlew(DIR_REVERSE);
  } else {
    if (guideAction == GA_REVERSE) axis2.autoSlew(DIR_REVERSE); else
      if (guideAction == GA_FORWARD) axis2.autoSlew(DIR_FORWARD);
  }
}

// set guide spiral rates in RA/Azm and Dec/Alt, rate is in x-sidereal, guide elapsed time is in ms 
void Guide::spiralPoll() {
  // current elapsed time in seconds
  float T = ((long)(millis() - spiralStartTime))/1000.0;

  // actual rate we'll be using (in sidereal X)
  float rate = rateSelectToRate(spiralGuideRateSelect);
  float maxRate = rateSelectToRate(GR_MAX);
  if (rate > maxRate/2.0) rate = maxRate/2.0;
  float fastestRate = rateSelectToRate(GR_MAX, 2)*((float)(AXIS2_SLEW_RATE_PERCENT)/100.0F);
  if (rate > fastestRate) rate = fastestRate;
  
  // apparaent FOV (in arc-seconds) = rate*15.0*2.0;
  // current radius assuming movement at 2 seconds per fov
  double radius = pow(T/6.28318, 1.0/1.74);

  // current angle in radians
  float angle = (radius - trunc(radius))*6.28318;

  // calculate the Axis rates for this moment (in sidereal X)
  customRateAxis1 = rate*cos(angle);
  customRateAxis2 = rate*sin(angle);

  // add the current tracking rates
  customRateAxis1 += mount.trackingRateAxis1;
  customRateAxis2 += mount.trackingRateAxis2;

  // set any new directions
  guideActionAxis1 = GA_FORWARD;
  guideActionAxis2 = GA_FORWARD;
  if (customRateAxis1 < 0) { customRateAxis1 = fabs(customRateAxis1); guideActionAxis1 = GA_REVERSE; }
  if (customRateAxis2 < 0) { customRateAxis2 = fabs(customRateAxis2); guideActionAxis2 = GA_REVERSE; }
  axis1AutoSlew(guideActionAxis1);
  axis2AutoSlew(guideActionAxis2);

  // adjust Axis1 rate due to spherical coordinates and limit it to rates we can reach.  worst case the
  // shape of the spiral will degrade to an 2:1 aspect oval at half max rate (fastest allowed) and |Axis2| = 75 deg
  customRateAxis1 /= spiralScaleAxis1;
  if (customRateAxis1 > maxRate) customRateAxis1 = maxRate;

  // set the new guide rates
  axis1.setFrequencySlew(siderealToRadF(customRateAxis1));
  axis2.setFrequencySlew(siderealToRadF(customRateAxis2));
}

void Guide::poll() {
  // just return if no guide is active, a stop of another slew (goto, limits) still has to complete
  if (state == GU_NONE && guideActionAxis1 == GA_NONE && guideActionAxis2 == GA_NONE) return;

  // check fast guide completion axis1
  if (guideActionAxis1 == GA_BREAK && rateAxis1 == 0.0F && !axis1.isSlewing()) {
    guideActionAxis1 = GA_NONE;
    mount.update();
  } else {
    if (guideActionAxis1 > GA_BREAK && (long)(millis() - guideFinishTimeAxis1) >= 0) stopAxis1();
  }

  // check fast guide completion axis2
  if (guideActionAxis2 == GA_BREAK && rateAxis2 == 0.0F && !axis2.isSlewing()) {
    guideActionAxis2 = GA_NONE;
    mount.update();
  } else {
    if (guideActionAxis2 > GA_BREAK && (long)(millis() - guideFinishTimeAxis2) >= 0) stopAxis2();
  }

  // do spiral guiding, change rates and stop both axes at once
  if (state == GU_SPIRAL_GUIDE) {
    if (guideActionAxis1 > GA_BREAK && guideActionAxis2 > GA_BREAK) spiralPoll(); else
    if (guideActionAxis1 > GA_BREAK || guideActionAxis2 > GA_BREAK) stop();
  }

  // A stopped home search must have completed normally before we accept home.
  if (state == GU_HOME_GUIDE) {
    bool failed = axis2.hasHomeSense() && !axis2.isSlewing() && !axis2.motionCompleted();
    #if AXIS1_SECTOR_GEAR == ON || AXIS2_TANGENT_ARM == OFF
      failed = failed || (axis1.hasHomeSense() && !axis1.isSlewing() && !axis1.motionCompleted());
    #endif
    if (failed) abort();
  }

  // handle end of home guiding
  if ((state == GU_HOME_GUIDE || state == GU_HOME_GUIDE_ABORT) && !mount.isSlewing()) {
    guideActionAxis1 = GA_NONE;
    guideActionAxis2 = GA_NONE;
    mountStatus.soundAlert();
    if (state == GU_HOME_GUIDE) {
      VLF("MSG: Guide, arrival at home detected");
      state = GU_NONE;
      home.guideDone(true);
    } else {
      VLF("MSG: Guide, aborted homing");
      state = GU_NONE;
      home.guideDone(false);
    }
  }

  // watch for finished guides
  if (guideActionAxis1 == GA_NONE && guideActionAxis2 == GA_NONE) state = GU_NONE;
}

// enables or disables backlash for the GUIDE_DISABLE_BACKLASH option
void Guide::backlashEnableControl(bool enable) {
  #if GUIDE_DISABLE_BACKLASH == ON
    axis1.setBacklash(enable ? mount.settings.backlash.axis1 : 0.0F);
    axis2.setBacklash(enable ? mount.settings.backlash.axis2 : 0.0F);
  #else
    UNUSED(enable);
  #endif
}

Guide guide;

#endif
