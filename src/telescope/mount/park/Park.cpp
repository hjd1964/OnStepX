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
  nvKey = nv().kv().computeKey("PARK_SETTINGS");
  if (!nv().kv().getOrInit(nvKey, settings)) { DLF("WRN: Nv, init failed for PARK_SETTINGS"); }
  state = settings.state;
  if (!settings.saved) set(true);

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
CommandError Park::set(bool ignoreTrust) {
  if (state == PS_PARK_FAILED) return CE_PARK_FAILED;
  if (state == PS_PARKED)      return CE_PARKED;
  if (goTo.state != GS_NONE)   return CE_SLEW_IN_MOTION;
  if (guide.state != GU_NONE)  return CE_SLEW_IN_MOTION;
  if (mount.motorFault())      return CE_SLEW_ERR_HARDWARE_FAULT;
  if (!ignoreTrust && !startupAuthority.trusted()) {
    DLF("WRN: Mount, set park rejected because startup authority is not trusted");
    startupAuthority.logStatus();
    return CE_SLEW_ERR_UNSPECIFIED;
  }

  VLF("MSG: Mount, setting park position");

  bool wasTracking = mount.isTracking();
  mount.tracking(false);

  // get our current position in equatorial coordinates
  Coordinate current = mount.getPosition(CR_MOUNT_EQU);

  // save as the park position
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
  nv().kv().put(nvKey, settings);

  #if ALIGN_MAX_NUM_STARS > 1
    transform.align.modelWrite();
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
    if (guide.state != GU_NONE)  return CE_SLEW_IN_MOTION;
    if (mount.motorFault())      return CE_SLEW_ERR_HARDWARE_FAULT;

    CommandError e = goTo.validate();
    if (e != CE_NONE) return e;
    
    // stop tracking
    wasTracking = mount.isTracking();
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
    axis1.setBacklash(0.0L);
    axis2.setBacklash(0.0L);
    Coordinate parkTarget;
    parkTarget.h = settings.position.h;
    parkTarget.d = settings.position.d;
    parkTarget.pierSide = settings.position.pierSide;
    if (transform.mountType == ALTAZM) transform.equToHor(&parkTarget); else
    if (transform.mountType == ALTALT) transform.equToAa(&parkTarget);

    // goto the park (mount) target coordinate
    VLF("MSG: Mount, parking");
    if (parkTarget.pierSide == PIER_SIDE_EAST) e = goTo.request(parkTarget, PSS_EAST_ONLY, false); else
    if (parkTarget.pierSide == PIER_SIDE_WEST) e = goTo.request(parkTarget, PSS_WEST_ONLY, false);

    if (e != CE_NONE) {
      mount.tracking(wasTracking);
      axis1.setBacklash(mount.settings.backlash.axis1);
      axis2.setBacklash(mount.settings.backlash.axis2);

      state = priorParkState;
      settings.state = state;
      nv().kv().put(nvKey, settings);

      VF(": Mount::parkGoto(), Failed to start goto (CE "); V(e); VL(")");
      return e;
    }
  return CE_NONE;
}

// clear park state on abort
void Park::requestAborted() {
  state = PS_UNPARKED;
  settings.state = state;
  nv().kv().put(nvKey, settings);
  
  // restore backlash settings
  axis1.setBacklash(mount.settings.backlash.axis1);
  axis2.setBacklash(mount.settings.backlash.axis2);
  
}

// once parked save the park state
void Park::requestDone() {

  #if (PARK_SENSE) != OFF && (PARK_SENSE_PIN) != OFF
    if (sense.isOn(parkSenseHandle)) {
      VLF("MSG: Mount, park sense state indicates success.");
    } else {
      DLF("WRN: Mount, park sense state failed!");
      axis1.setBacklash(mount.settings.backlash.axis1);
      axis2.setBacklash(mount.settings.backlash.axis2);
      state = PS_PARK_FAILED;
      settings.state = state;
      nv().kv().put(nvKey, settings);
    }
  #endif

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

    #if ALIGN_MAX_NUM_STARS > 1  
      transform.align.modelWrite();
    #endif

    VLF("MSG: Mount, parking done");
  } else { DLF("ERR: Mount::parkFinish(), Parking failed"); }

  mount.enable(MOUNT_ENABLE_IN_STANDBY == ON);
}

// returns a parked telescope to operation
CommandError Park::restore(bool withTrackingOn) {
  if (!settings.saved) return CE_NO_PARK_POSITION_SET;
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

  if (!mount.hasAbsoluteEncoders()) {

    // reset the mount, zero backlash
    CommandError e = home.reset();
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
    Coordinate parkTarget;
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
    axis1.setInstrumentCoordinatePark(a1);
    axis2.setInstrumentCoordinatePark(a2);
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
    VLF("MSG: Mount, unparking done");
  } else {
    VLF("MSG: Mount, recovering unpark position done");
  }

  return CE_NONE;
}

void Park::reset() {
  state = PS_UNPARKED;
  settings.state = state;
  nv().kv().put(nvKey, settings);
}

// check input pin to initiate a park operation, if allowed
void Park::signal() {
  #if PARK_SIGNAL != OFF && PARK_SIGNAL_PIN != OFF
    if (sense.isOn(parkSignalHandle) && state == PS_UNPARKED && !mount.isSlewing()) {
      request();
    }
  #endif
}

Park park;

#endif
