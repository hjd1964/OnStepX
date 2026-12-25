// -----------------------------------------------------------------------------------
// telescope mount control, parking

#include "Park.h"

#if defined(MOUNT_PRESENT)

#include "../../../lib/tasks/OnTask.h"
#include "../../../lib/nv/Nv.h"

#include "../../Telescope.h"
#include "../Mount.h"
#include "../goto/Goto.h"
#include "../guide/Guide.h"
#include "../home/Home.h"
#include "../limits/Limits.h"
#include "../pec/Pec.h"
#include "../startupAuthority/StartupAuthority.h"
#include "../../../lib/sense/Sense.h"

void parkSignalWrapper() { park.signal(); }

void Park::init() {
  nvKey = nv().kv().computeKey("PARK_SETTINGS_V2");
  nvKeyAxisPosition = nv().kv().computeKey("PARK_AXES");
  if (!nv().kv().getOrInit(nvKey, settings)) { DLF("WRN: Nv, init failed for PARK_SETTINGS_V2"); }
  state = settings.state;

  // configure any associated sense/signal pins
  #if (PARK_SENSE) != OFF && (PARK_SENSE_PIN) != OFF
    VLF("MSG: Mount, park adding sense");
    parkSenseHandle = sense.add(PARK_SENSE_PIN, PARK_SENSE_INIT, PARK_SENSE);
  #endif

  #if (PARK_SIGNAL) != OFF && (PARK_SIGNAL_PIN) != OFF
    VLF("MSG: Mount, park adding signal");
    parkSignalHandle = sense.add(PARK_SIGNAL_PIN, PARK_SIGNAL_INIT, PARK_SIGNAL);
    
    VF("MSG: Mount, start park signal monitor task (rate 1000ms priority 4)... ");
    if (tasks.add(1000, 0, true, 4, parkSignalWrapper, "ParkSgl")) { VLF("success"); } else { VLF("FAILED!"); }
  #endif
}

// sets the park position
CommandError Park::set() {
  #if ALIGN_MAX_NUM_STARS > 1
    if (transform.align.modelCalculating()) return CE_SLEW_ERR_UNSPECIFIED;
  #endif
  if (state == PS_PARK_FAILED) return CE_PARK_FAILED;
  if (state == PS_PARKED)      return CE_PARKED;
  if (state == PS_PARKING || home.state == HS_HOMING || mount.isSlewing()) return CE_SLEW_IN_MOTION;
  if (goTo.state != GS_NONE)   return CE_SLEW_IN_MOTION;
  guide.stopPulseGuides();
  if (guide.state != GU_NONE)  return CE_SLEW_IN_MOTION;
  if (mount.motorFault())      return CE_SLEW_ERR_HARDWARE_FAULT;
  if (!startupAuthority.trusted()) {
    DLF("WRN: Mount, set park rejected because startup authority is not trusted");
    startupAuthority.logStatus();
    return CE_SLEW_ERR_UNSPECIFIED;
  }

  VLF("MSG: Mount, setting park position");

  bool wasTracking = mount.isTracking();
  mount.tracking(false);

  // Park positions refer to the mount, independent of the pointing model.
  Coordinate current = mount.getMountPosition(CR_MOUNT_EQU);

  // save as the park position
  ParkSettings priorSettings = settings;
  settings.state = state;
  settings.position.h = current.h;
  settings.position.d = current.d;
  settings.position.pierSide = current.pierSide;
  if (settings.position.pierSide == PIER_SIDE_NONE) {
    if (transform.meridianFlips) {
      if (current.h < 0) settings.position.pierSide = PIER_SIDE_WEST; else settings.position.pierSide = PIER_SIDE_EAST;
    } else settings.position.pierSide = PIER_SIDE_EAST;
  }
  settings.saved = true;
  if (nv().kv().put(nvKey, settings) != KvPartition::Status::Ok) {
    settings = priorSettings;
    mount.tracking(wasTracking);
    DLF("ERR: Mount, saving park position failed");
    return CE_SLEW_ERR_UNSPECIFIED;
  }

  #if ALIGN_MAX_NUM_STARS > 1 && PARK_ALIGN_MODEL_SAVE == ON
    if (transform.align.modelReady()) transform.align.modelWrite();
  #endif
  #if AXIS1_PEC == ON && PARK_PEC_DATA_SAVE == ON
    if (pec.settings.recorded) pec.saveData();
  #endif

  mount.tracking(wasTracking);
  
  VLF("MSG: Mount, setting park done");
  return CE_NONE;
}

// move the mount to the park position
CommandError Park::request() {
    if (!settings.saved)         return CE_NO_PARK_POSITION_SET;
    if (state == PS_PARKED)      return CE_NONE;
    if (state == PS_PARKING)     return CE_NONE;
    if (state == PS_PARK_FAILED) return CE_PARK_FAILED;
    if (home.state == HS_HOMING) return CE_SLEW_IN_MOTION;
    if (!startupAuthority.trusted()) {
      DLF("WRN: Mount, park rejected because startup authority is not trusted");
      startupAuthority.logStatus();
      return CE_SLEW_ERR_UNSPECIFIED;
    }
    if (!mount.isEnabled())      return CE_SLEW_ERR_IN_STANDBY;
    if (goTo.state != GS_NONE)   return CE_SLEW_IN_MOTION;
    guide.stopPulseGuides();
    if (guide.state != GU_NONE)  return CE_SLEW_IN_MOTION;
    if (mount.motorFault())      return CE_SLEW_ERR_HARDWARE_FAULT;

    CommandError e = goTo.validate();
    if (e != CE_NONE) return e;
    
    // stop tracking
    wasTracking = mount.isTracking();
    holdServos(true);
    mount.tracking(false);
    mount.enable(true);
    goTo.firstGoto = false;

    // record our park status
    ParkState priorParkState = state;
    
    // update state to parking
    state = PS_PARKING;
    settings.state = state;
    nv().kv().put(nvKey, settings);

    // get the park coordinate ready
    backlashEnable(false);
    Coordinate parkTarget = {};
    parkTarget.h = settings.position.h;
    parkTarget.d = settings.position.d;
    parkTarget.pierSide = settings.position.pierSide;
    if (transform.mountType == ALTAZM) transform.equToHor(&parkTarget); else
    if (transform.mountType == ALTALT) transform.equToAa(&parkTarget);

    // goto the park (mount) target coordinate
    VLF("MSG: Mount, parking");
    if (parkTarget.pierSide == PIER_SIDE_EAST) e = goTo.request(parkTarget, PSS_EAST_ONLY, TargetFrame::Mount); else
    if (parkTarget.pierSide == PIER_SIDE_WEST) e = goTo.request(parkTarget, PSS_WEST_ONLY, TargetFrame::Mount);

    if (e != CE_NONE) {
      backlashEnable(true);
      mount.tracking(wasTracking);
      holdServos(false);

      state = priorParkState;
      settings.state = state;
      nv().kv().put(nvKey, settings);

      VF(": Mount::parkGoto(), Failed to start goto (CE "); V(e); VL(")");
      return e;
    }
    // Cancel only after the park goto is accepted; preserve its coordinate model.
    if (goTo.alignActive()) goTo.alignCancel();
  return CE_NONE;
}

// clear park state on abort
void Park::requestAborted() {
  state = PS_UNPARKED;
  settings.state = state;
  nv().kv().put(nvKey, settings);
  
  // restore backlash settings
  backlashEnable(true);
  holdServos(false);
  
}

// once parked save the park state
void Park::requestDone() {

  #if (PARK_SENSE) != OFF && (PARK_SENSE_PIN) != OFF
    if (sense.isOn(parkSenseHandle)) {
      VLF("MSG: Mount, park sense state indicates success.");
    } else {
      DLF("WRN: Mount, park sense state failed!");
      state = PS_PARK_FAILED;
      settings.state = state;
      nv().kv().put(nvKey, settings);
    }
  #endif

  // Keep the actual landed instrument coordinates, including Sync offsets and grid rounding.
  // Write these before the parked state so an interrupted park cannot use a partial snapshot.
  if (state != PS_PARK_FAILED && !mount.hasAbsoluteEncoders()) {
    ParkAxisPosition position = {
      axis1.getInstrumentCoordinateSteps(), axis2.getInstrumentCoordinateSteps(),
      axis1.getStepsPerMeasure(), axis2.getStepsPerMeasure()
    };
    if (nv().kv().put(nvKeyAxisPosition, position) != KvPartition::Status::Ok) {
      DLF("ERR: Mount, saving parked axis position failed");
      state = PS_PARK_FAILED;
      settings.state = state;
      nv().kv().put(nvKey, settings);
    }
  }

  if (state != PS_PARK_FAILED) {
    #if DEBUG == VERBOSE
      long index = axis1.getInstrumentCoordinateSteps() - axis1.getMotorPositionSteps();
      VF("MSG: Mount, park axis1 motor target   "); VL(axis1.getTargetCoordinateSteps() - index);
      VF("MSG: Mount, park axis1 motor position "); VL(axis1.getMotorPositionSteps());
      index = axis2.getInstrumentCoordinateSteps() - axis2.getMotorPositionSteps();
      VF("MSG: Mount, park axis2 motor target   "); VL(axis2.getTargetCoordinateSteps() - index);
      VF("MSG: Mount, park axis2 motor position "); VL(axis2.getMotorPositionSteps());
    #endif

    // save where the worm is relative to the PEC index, since unpark resets the motor step count
    #if AXIS1_PEC == ON
      settings.wormSensePositionSteps = pec.getWormPosition();
    #endif

    // save the axis state
    state = PS_PARKED;
    settings.state = state;
    nv().kv().put(nvKey, settings);

    #if ALIGN_MAX_NUM_STARS > 1 && PARK_ALIGN_MODEL_SAVE == ON
      if (transform.align.modelReady()) transform.align.modelWrite();
    #endif
    #if AXIS1_PEC == ON && PARK_PEC_DATA_SAVE == ON
      if (pec.settings.recorded) pec.saveData();
    #endif

    VLF("MSG: Mount, parking done");
  } else { DLF("ERR: Mount::parkFinish(), Parking failed"); }

  backlashEnable(true);
  if (state == PS_PARKED && servosHeldForPark) {
    // Retain the live servo reference; step/dir axes still follow standby policy.
    mount.enable(true);
    if (MOUNT_ENABLE_IN_STANDBY != ON) {
      if (axis1.motor->driverType != SERVO) axis1.enable(false);
      if (axis2.motor->driverType != SERVO) axis2.enable(false);
    }
  } else {
    holdServos(false);
    mount.enable(MOUNT_ENABLE_IN_STANDBY == ON);
  }
}

void Park::holdServos(bool hold) {
  if (hold == servosHeldForPark) return;
  bool hasServo = false;
  if (axis1.motor->driverType == SERVO) {
    axis1.setPowerDownTime(hold || AXIS1_POWER_DOWN != ON ? 0 : AXIS1_POWER_DOWN_TIME);
    hasServo = true;
  }
  if (axis2.motor->driverType == SERVO) {
    axis2.setPowerDownTime(hold || AXIS2_POWER_DOWN != ON ? 0 : AXIS2_POWER_DOWN_TIME);
    hasServo = true;
  }
  servosHeldForPark = hold && hasServo;
}

void Park::backlashEnable(bool enable) {
  if ((enable && !backlashDisabled) || (!enable && backlashDisabled)) return;

  Axis* axes[2] = {&axis1, &axis2};
  for (Axis* axis : axes) {
    if (axis->motor->driverType != STEP_DIR) {
      axis->setBacklash(enable ? (axis == &axis1 ? mount.settings.backlash.axis1 : mount.settings.backlash.axis2) : 0.0F);
      continue;
    }
    // Stop any remaining takeup before changing the bookkeeping.
    axis->motor->inBacklash = false;
    axis->motor->setFrequencySteps(0.0F);
    long coordinate = axis->getInstrumentCoordinateSteps();
    if (enable) axis->motor->enableBacklash(); else axis->motor->disableBacklash();
    axis->setInstrumentCoordinateSteps(coordinate);
    axis->motor->resetTargetToMotorPosition();
    if (enable) axis->setBacklash(axis == &axis1 ? mount.settings.backlash.axis1 : mount.settings.backlash.axis2);
  }
  backlashDisabled = !enable;
}

// returns a parked telescope to operation
CommandError Park::restore(bool withTrackingOn) {
  #if ALIGN_MAX_NUM_STARS > 1
    if (transform.align.modelCalculating()) return CE_SLEW_ERR_UNSPECIFIED;
  #endif
  if (!settings.saved) return CE_NO_PARK_POSITION_SET;
  if (state == PS_PARKING || home.state == HS_HOMING || goTo.state != GS_NONE || mount.isSlewing()) return CE_SLEW_IN_MOTION;
  if (!startupAuthority.trusted()) {
    DLF("WRN: Mount, unpark rejected because startup authority is not trusted");
    startupAuthority.logStatus();
    return CE_SLEW_ERR_UNSPECIFIED;
  }
  if (state != PS_PARKED) {
    #if MOUNT_STARTUP_MODE == SA_STRICT || MOUNT_COORDS_MEMORY == ON
      VLF("MSG: Mount, unpark from home disabled by startup authority policy");
      return CE_NOT_PARKED;
    #else
      if (mount.hasAbsoluteEncoders()) {
        VLF("MSG: Mount, unpark from home disabled when absolute position sources are present");
        return CE_NOT_PARKED;
      }
      if (!mount.isHome()) {
        VLF("MSG: Mount, unpark when not parked allowed at home only");
        return CE_NOT_PARKED;
      }
    #endif
  }
  if (!site.isDateTimeReady()) {
    VLF("MSG: Mount, unpark postponed no date/time");
    return CE_PARKED;
  }
  if (mount.motorFault()) return CE_SLEW_ERR_HARDWARE_FAULT;

  if (withTrackingOn) {
    VLF("MSG: Mount, unparking");
  } else {
    VLF("MSG: Mount, recovering unpark position");
  }

  // Same-session servo parks retain their live counters, feedback and coordinate basis.
  if (!mount.hasAbsoluteEncoders() && !servosHeldForPark) {

    ParkAxisPosition position = {};
    KvPartition::Status positionStatus = KvPartition::Status::NotFound;
    if (state == PS_PARKED) positionStatus = nv().kv().get(nvKeyAxisPosition, position);
    if (positionStatus != KvPartition::Status::Ok && positionStatus != KvPartition::Status::NotFound) {
      DLF("ERR: Mount, reading parked axis position failed");
      return CE_SLEW_ERR_UNSPECIFIED;
    }

    // Restoring a successfully parked mount reestablishes its saved coordinate
    // basis; the intermediate home reset is not a user Sync to home. Trust was
    // checked above. Keep sync thresholds for the legacy unpark-from-home path.
    CommandError e = home.reset(true, state == PS_PARKED);
    if (e != CE_NONE) {
      DF("WRN: Mount, unpark reset failed (code "); D(e); DLF(")");
      return e;
    }
    axis1.setBacklashSteps(0);
    axis2.setBacklashSteps(0);

    // load the pointing model
    #if ALIGN_MAX_NUM_STARS > 1  
      transform.align.modelRead();
    #endif

    // get the park coordinate ready
    Coordinate parkTarget = {};
    parkTarget.h = settings.position.h;
    parkTarget.d = settings.position.d;
    parkTarget.pierSide = settings.position.pierSide;
    if (transform.mountType == GEM) {
      if (parkTarget.pierSide == PIER_SIDE_EAST && parkTarget.h < -limits.settings.pastMeridianE) parkTarget.h += PI*2.0;
      if (parkTarget.pierSide == PIER_SIDE_WEST && parkTarget.h > limits.settings.pastMeridianW) parkTarget.h -= PI*2.0;
    }

    // set the mount target
    double a1, a2;
    if (transform.mountType == ALTAZM) transform.equToHor(&parkTarget); else
    if (transform.mountType == ALTALT) transform.equToAa(&parkTarget);

    transform.mountToInstrument(&parkTarget, &a1, &a2);
    if (positionStatus == KvPartition::Status::Ok &&
        position.axis1StepsPerMeasure > 0.0 && position.axis2StepsPerMeasure > 0.0) {
      // Do not round the landed position onto a new grid after resetting the counters.
      long steps1 = position.axis1Steps;
      long steps2 = position.axis2Steps;
      if (position.axis1StepsPerMeasure != axis1.getStepsPerMeasure()) {
        steps1 = lround((position.axis1Steps/position.axis1StepsPerMeasure)*axis1.getStepsPerMeasure());
      }
      if (position.axis2StepsPerMeasure != axis2.getStepsPerMeasure()) {
        steps2 = lround((position.axis2Steps/position.axis2StepsPerMeasure)*axis2.getStepsPerMeasure());
      }
      axis1.setInstrumentCoordinateSteps(steps1);
      axis2.setInstrumentCoordinateSteps(steps2);
    } else {
      // Compatibility for parks saved before the landed-position record was introduced.
      axis1.setInstrumentCoordinatePark(a1);
      axis2.setInstrumentCoordinatePark(a2);
    }
    mount.captureNominalIndexPositions();

    // restore the saved PEC index only when the mount was actually parked
    #if AXIS1_PEC == ON
      if (state == PS_PARKED) pec.setWormPosition(settings.wormSensePositionSteps);
    #endif

    VF("MSG: Mount, unpark axis1 motor position "); VL(axis1.getMotorPositionSteps());
    VF("MSG: Mount, unpark axis2 motor position "); VL(axis2.getMotorPositionSteps());

    // restore backlash settings
    axis1.setBacklash(mount.settings.backlash.axis1);
    axis2.setBacklash(mount.settings.backlash.axis2);
  }
  
  limits.enabled(true);
  if (!mount.hasAbsoluteEncoders()) mount.syncFromOnStepToEncoders = true;

  if (withTrackingOn) {
    state = PS_UNPARKED;
    settings.state = state;
    nv().kv().put(nvKey, settings);
    mount.tracking(true);
    holdServos(false);
    VLF("MSG: Mount, unparking done");
  } else {
    VLF("MSG: Mount, recovering unpark position done");
  }

  return CE_NONE;
}

void Park::reset() {
  holdServos(false);
  state = PS_UNPARKED;
  settings.state = state;
  nv().kv().put(nvKey, settings);
}

// check input pin to initiate a park operation, if allowed
void Park::signal() {
  #if PARK_SIGNAL != OFF && PARK_SIGNAL_PIN != OFF
    if (sense.isOn(parkSignalHandle) && state == PS_UNPARKED && !mount.isSlewing()) {
      CommandError e = request();
      if (e != CE_NONE) {
        DF("WRN: Mount, park signal request failed (code "); D(e); DLF(")");
      }
    }
  #endif
}

Park park;

#endif
