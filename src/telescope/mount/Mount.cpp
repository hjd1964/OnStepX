//--------------------------------------------------------------------------------------------------
// telescope mount control

#include "Mount.h"

#ifdef MOUNT_PRESENT

#include "../../lib/tasks/OnTask.h"
#include "../../lib/nv/Nv.h"

#include "../Telescope.h"
#include "coordinates/Transform.h"
#include "goto/Goto.h"
#include "guide/Guide.h"
#include "home/Home.h"
#include "library/Library.h"
#include "limits/Limits.h"
#include "park/Park.h"
#include "pec/Pec.h"
#include "site/Site.h"
#include "st4/St4.h"
#include "startupAuthority/StartupAuthority.h"
#include "status/Status.h"

#if MOUNT_COORDS_MEMORY == ON && (NV_DRIVER != NV_MB85RC32 && NV_DRIVER != NV_MB85RC64 && NV_DRIVER != NV_MB85RC256)
  #error "Configuration (Config.h): Setting MOUNT_COORDS_MEMORY requires a NV storage device with very high write endurance (FRAM)"
#endif

#ifdef HAL_SLOW_PROCESSOR
  constexpr uint32_t MountTrackingPeriodMs = 1000;
#else
  constexpr uint32_t MountTrackingPeriodMs = 250;
#endif

inline void mountWrapper() {
  // Keep fault monitoring and coordinate-memory writes at their 1 Hz cadence.
  static uint8_t trackingTicks = 0;
  if (++trackingTicks >= 1000/MountTrackingPeriodMs) {
    trackingTicks = 0;
    mount.poll();
  } else mount.update();
}
inline void autostartWrapper() { mount.autostartPostponed(); }

void Mount::init() {
  #if MOUNT_BRAKE == ON
    initBrake();
  #endif

  startupAuthority.init();

  nvKey = nv().kv().computeKey("MOUNT_SETTINGS");
  if (!nv().kv().getOrInit(nvKey, settings)) { DLF("WRN: Nv, init failed for MOUNT_SETTINGS"); }
  #if MOUNT_TRACKER == ON
    trackerFailed = !initTracker();
  #else
    // Do not boot a saved Tracker selection as an ordinary powered Dec mount.
    trackerFailed = settings.mountType == TRACKER;
  #endif
  if (trackerFailed) {
    initError.driver = true;
    DLF("ERR: Tracker setup failed; mount disabled");
  }

  // get the main axes ready
  delay(100);
  if (!axis1.init(&motor1)) { initError.driver = true; DLF("ERR: Mount::init(), no motion controller for Axis1!"); } else {
    axis1.setBacklash(settings.backlash.axis1);
    axis1.setMotionLimitsCheck(false);
    if (AXIS1_POWER_DOWN == ON) axis1.setPowerDownTime(AXIS1_POWER_DOWN_TIME);
    // SerialBridge owns its reference and storage; only local encoders use these records.
    #if defined(AXIS1_ENCODER_ORIGIN) && AXIS1_ENCODER != SERIAL_BRIDGE
      if (axis1.motor->hasAbsoluteEncoder()) {
        int32_t origin = AXIS1_ENCODER_ORIGIN;
        if (origin == ENCODER_ORIGIN_UNSET) {
          if (!nv().kv().getOrInit("AXIS1_ENCODER_ORIGIN_V2", origin)) initError.nv = true;
        }
        const bool originAccepted = axis1.motor->encoderSetOrigin(origin);
        if (!originAccepted || origin == ENCODER_ORIGIN_UNSET) startupAuthority.clearAbsoluteCoordinateOriginsEstablished();
      }
    #endif
  }

  delay(100);
  if (!axis2.init(&motor2)) { initError.driver = true; DLF("ERR: Mount::init(), no motion controller for Axis2!"); } else {
    axis2.setBacklash(settings.backlash.axis2);
    axis2.setMotionLimitsCheck(false);
    if (AXIS2_POWER_DOWN == ON) axis2.setPowerDownTime(AXIS2_POWER_DOWN_TIME);
    #if defined(AXIS2_ENCODER_ORIGIN) && AXIS2_ENCODER != SERIAL_BRIDGE
      if (axis2.motor->hasAbsoluteEncoder()) {
        int32_t origin = AXIS2_ENCODER_ORIGIN;
        if (origin == ENCODER_ORIGIN_UNSET) {
          if (!nv().kv().getOrInit("AXIS2_ENCODER_ORIGIN_V2", origin)) initError.nv = true;
        }
        const bool originAccepted = axis2.motor->encoderSetOrigin(origin);
        if (!originAccepted || origin == ENCODER_ORIGIN_UNSET) startupAuthority.clearAbsoluteCoordinateOriginsEstablished();
      }
    #endif
  }
}

void Mount::begin() {
  startupAuthority.begin();
  startupAuthority.setCommissioningAllowed(!startupAuthority.absoluteCoordinateOriginsEstablished() &&
    axis1.motor->hasAbsoluteEncoder() && axis2.motor->hasAbsoluteEncoder() && !initError.nv && !motorFault());
  if (trackerFailed) return;

  axis1.calibrateDriver();
  axis1.enable(MOUNT_ENABLE_IN_STANDBY == ON);
  axis2.calibrateDriver();
  axis2.enable(MOUNT_ENABLE_IN_STANDBY == ON);

  // initialize the critical subsystems
  site.init();

  // invalid mount type, set default
  if (!isTracker() && (settings.mountType < MOUNT_SUBTYPE_FIRST || settings.mountType > MOUNT_SUBTYPE_LAST ||
                       (AXIS2_TANGENT_ARM == ON && settings.mountType != GEM && settings.mountType != FORK))) {
    settings.mountType = MOUNT_SUBTYPE;
    nv().kv().put(nvKey, settings);
    VLF("MSG: Transform, revert mount type to default");
  }

  if (MOUNT_TYPE == ALTALT) settings.mountType = MOUNT_SUBTYPE;
  transform.init(isTracker() ? FORK : settings.mountType);

  // setup compensated tracking as configured
  if (TRACK_COMPENSATION_MEMORY == OFF) settings.rc = RC_DEFAULT;
  #if AXIS2_TANGENT_ARM == ON
    // A previously saved dual-axis mode is not supported with a tangent arm.
    if (settings.rc == RC_MODEL_DUAL) settings.rc = RC_MODEL;
    if (settings.rc == RC_REFRACTION_DUAL) settings.rc = RC_REFRACTION;
  #endif
  if (!transform.isEquatorial()) {
    if (settings.rc == RC_MODEL) settings.rc = RC_MODEL_DUAL;
    if (settings.rc == RC_REFRACTION) settings.rc = RC_REFRACTION_DUAL;
  }

  // initialize the other subsystems
  // Paired mount-axis absolute position sources can establish the initial
  // coordinate basis at startup, so allow reset() to bypass sync-threshold
  // checks only in that case.
  const bool absoluteAxisAuthority = axis1.motor->hasAbsoluteEncoder() && axis2.motor->hasAbsoluteEncoder();
  const bool authoritativeReset = absoluteAxisAuthority && startupAuthority.absoluteCoordinateOriginsEstablished();
  CommandError startupResetError = home.reset(true, authoritativeReset, true);
  #ifdef HAS_ABSOLUTE_ENCODER_SERVO
    if (!absoluteAxisAuthority) {
      DLF("WRN: SA, paired absolute encoders not detected");
    }
  #endif
  if (absoluteAxisAuthority && !startupAuthority.absoluteCoordinateOriginsEstablished()) {
    DLF("WRN: SA, absolute encoder origin missing");
  }
  if (authoritativeReset && startupResetError != CE_NONE) {
    DF("WRN: SA, absolute encoder reset failed, code "); DL(startupResetError);
  }
  limits.init();
  guide.init();

  if (AXIS1_WRAP == ON) {
    axis1.coordinateWrap(Deg360);
    axis1.setLimitMin(-Deg360);
    axis1.setLimitMax(Deg360);
  }

  goTo.init();
  library.init();
  park.init();

  #if AXIS1_PEC == ON
    pec.init();
  #endif

  #if ST4_INTERFACE == ON
    st4.init();
  #endif

  tracking(false);

  // restore where we were pointing
  #if MOUNT_COORDS_MEMORY == ON
    lastPosition.a1 = (float)axis1.getInstrumentCoordinate();
    lastPosition.a2 = (float)axis2.getInstrumentCoordinate();
    lastPosition.mountType = (uint8_t)(transform.mountType & 0x0Fu);
    lastPosition.seq = 0;
    lastPosition.untrusted = true;

    nvKeyLastA = nv().kv().computeKey("MOUNT_LAST_POS_A");
    nvKeyLastB = nv().kv().computeKey("MOUNT_LAST_POS_B");

    if (!isTracker() && !hasAbsoluteEncoders() && park.state != PS_PARKED) {

      MountPositionMemory a{}, b{};
      KvPartition::Status statusA = nv().kv().get(nvKeyLastA, a);
      KvPartition::Status statusB = nv().kv().get(nvKeyLastB, b);
      const bool foundA = (statusA == KvPartition::Status::Ok);
      const bool foundB = (statusB == KvPartition::Status::Ok);
      const bool missingA = (statusA == KvPartition::Status::NotFound);
      const bool missingB = (statusB == KvPartition::Status::NotFound);
      const bool mountTypeA = foundA && (a.mountType == (uint8_t)(transform.mountType & 0x0Fu));
      const bool mountTypeB = foundB && (b.mountType == (uint8_t)(transform.mountType & 0x0Fu));

      const bool va = mountTypeA && !a.untrusted;
      const bool vb = mountTypeB && !b.untrusted;

      const bool commissioningAllowed = !va && !vb && missingA && missingB;
      startupAuthority.setCommissioningAllowed(commissioningAllowed);
      if (commissioningAllowed) {
        DLF("WRN: Mount, coordinate memory not initialized");
        if (!initError.nv && !motorFault()) {
          #if MOUNT_STARTUP_MODE == SA_PERMISSIVE
            if (startupResetError == CE_NONE) {
              DLF("MSG: Mount, initial motor counters set to zero");
            }
          #else
            DLF("MSG: Mount, at physical home [Set Origin] before use");
          #endif
          DLF("MSG: Mount, at physical home [Home/Reset] to refine");
        }
      } else {
        VF("MSG: Mount, startup authority coordinate memory verified (A=");
        if (missingA) { VF("missing"); } else
        if (mountTypeA) { VF(a.untrusted ? "untrusted" : "trusted"); } else { VF(foundA ? "wrong mount" : "read error"); }
        VF(", B=");
        if (missingB) { VF("missing"); } else
        if (mountTypeB) { VF(b.untrusted ? "untrusted" : "trusted"); } else { VF(foundB ? "wrong mount" : "read error"); }
        VLF(")");
      }

      const MountPositionMemory* best = nullptr;

      if (va && vb) {
        const uint8_t d = (uint8_t)((a.seq - b.seq) & 3u);
        best = (d == 1u) ? &a : (d == 3u) ? &b : &a;
      } else if (va) {
        best = &a;
      } else if (vb) {
        best = &b;
      }

      if (best) {
        lastPosition = *best;
        if (limits.validateInstrumentCoordinate(1, lastPosition.a1, true) == CE_NONE &&
            limits.validateInstrumentCoordinate(2, lastPosition.a2, true) == CE_NONE) {
          CommandError e = limits.setInstrumentCoordinate(1, lastPosition.a1, true);
          if (e == CE_NONE) e = limits.setInstrumentCoordinate(2, lastPosition.a2, true);
          if (e == CE_NONE) {
            captureNominalIndexPositions();
            mount.syncFromOnStepToEncoders = true;
            startupAuthority.setTrusted(true);
            if (startupAuthority.trusted()) {
              DLF("MSG: Mount, saved coordinates restored");
            } else {
              DLF("WRN: Mount, restored coordinates not trusted");
            }
          } else { DLF("WRN: Mount, coordinate memory restore failed"); }
        } else {
          DLF("WRN: Mount, coordinate memory restore failed");
        }
      } else if (!commissioningAllowed) {
        DLF("WRN: Mount, no trusted saved coordinates");
      }
    }
  #endif

  #if ALIGN_MAX_NUM_STARS > 1 && ALIGN_MODEL_MEMORY == ON
    transform.align.modelRead();
  #endif

  #if MOUNT_STARTUP_MODE == SA_PERMISSIVE
    startupAuthority.setTrusted(true);
  #elif MOUNT_STARTUP_MODE == SA_AUTO
    #if MOUNT_COORDS_MEMORY == OFF
      if (!axis1.motor->hasAbsoluteEncoder() && !axis2.motor->hasAbsoluteEncoder()) {
        startupAuthority.setTrusted(true);
      }
    #endif
  #endif
  if (isTracker()) startupAuthority.setTrusted(true);
  startupAuthority.logStatus();

  #if MOUNT_BRAKE == ON
    beginBrake();
  #endif

  VF("MSG: Mount, start tracking monitor task (rate "); V(MountTrackingPeriodMs); VF("ms priority 6)... ");
  if (tasks.add(MountTrackingPeriodMs, 0, true, 6, mountWrapper, "MtTrack")) { VLF("success"); }
  else { VLF("FAILED!"); DLF("ERR: Mount, tracking monitor task failed"); }

  update();
  autostart();
}

bool Mount::hasAbsoluteEncoders() const {
  return swsAbsoluteEncodersPresent ||
         (axis1.motor != nullptr && axis1.motor->hasAbsoluteEncoder()) ||
         (axis2.motor != nullptr && axis2.motor->hasAbsoluteEncoder());
}

void Mount::captureNominalIndexPositions() {
  nominalIndexAxis1Steps = axis1.getIndexPositionSteps();
  nominalIndexAxis2Steps = axis2.getIndexPositionSteps();
}

long Mount::getNominalIndexPositionSteps(uint8_t axisNumber) const {
  switch (axisNumber) {
    case 1: return nominalIndexAxis1Steps;
    case 2: return nominalIndexAxis2Steps;
    default: return 0;
  }
}

#if MOUNT_COORDS_MEMORY == ON
void Mount::saveCoordinateMemory(bool trusted) {
  if (isTracker()) return;
  if (hasAbsoluteEncoders()) return;
  if (!startupAuthority.trustEstablished()) return;
  if (nv().device().endurance() != NvDevice::Endurance::High) return;

  lastPosition.a1 = (float)axis1.getInstrumentCoordinate();
  lastPosition.a2 = (float)axis2.getInstrumentCoordinate();
  lastPosition.mountType = (uint8_t)(transform.mountType & 0x0Fu);
  lastPosition.untrusted = !trusted;
  if (lastPosition.seq == 3) lastPosition.seq = 0; else lastPosition.seq++;
  nv().kv().put((lastPosition.seq & 1)? nvKeyLastA : nvKeyLastB, lastPosition);
}
#endif

// get current equatorial position (Native coordinate system)
Coordinate Mount::getPosition(CoordReturn coordReturn) {
  updatePosition(coordReturn);
  return transform.mountToNative(&current, false);
}

// get current equatorial position (Mount coordinate system)
Coordinate Mount::getMountPosition(CoordReturn coordReturn) {
  updatePosition(coordReturn);
  return current;
}

// handle all autostart tasks
void Mount::autostart() {
  tasks.setDurationComplete(tasks.getHandleByName("MtAuto"));
  tasks.add(2000, 0, true, 7, autostartWrapper, "MtAuto");
}

void Mount::autostartPostponed() {
  // wait until OnStepX is fully up and running
  if (!telescope.ready) return;

  // stop this task if already completed
  static bool autoStartDone = false;
  if (autoStartDone) {
    tasks.setDurationComplete(tasks.getHandleByName("MtAuto"));
    return;
  }

  // handle the one case where this completes without the date/time available
  static bool autoTrackDone = false;
  if (!autoTrackDone && TRACK_AUTOSTART == ON && transform.isEquatorial() && park.state != PS_PARKED && !home.settings.automaticAtBoot) {
    VLF("MSG: Mount, autostart tracking");
    tracking(true);
    autoStartDone = true;
    return;
  }

  // wait for the date/time to be set
  if (!site.isDateTimeReady()) return;

  // auto unpark
  static bool autoUnparkDone = false;
  if (!autoUnparkDone && park.state == PS_PARKED) {
    #if GOTO_FEATURE == ON
      VLF("MSG: Mount, autostart park restore");
      CommandError e = park.restore(TRACK_AUTOSTART == ON);
      if (e != CE_NONE) {
        DF("WRN: Mount, autostart park restore failed with code "); DL(e);
        autoStartDone = true;
        return;
      }
    #endif
  }
  autoUnparkDone = true;

  // auto home
  static bool autoHomeDone = false;
  if (!autoHomeDone && home.settings.automaticAtBoot) {
    VLF("MSG: Mount, autostart home");
    CommandError e = home.request();
    if (e != CE_NONE) {
      DF("WRN: Mount, autostart home request failed with code "); DL(e);
      autoStartDone = true;
      return;
    }
  }
  autoHomeDone = true;

  // wait for any homing operation to complete
  if (home.state == HS_HOMING) return;
  if (home.failed) {
    DLF("WRN: Mount, autostart home failed");
    autoStartDone = true;
    return;
  }

  // auto tracking
  if (!autoTrackDone && TRACK_AUTOSTART == ON) {
    VLF("MSG: Mount, autostart tracking");
    tracking(true);
  }
  autoTrackDone = true;

  autoStartDone = true;
}

// enables or disables tracking, enabling tracking powers on the motors if necessary
void Mount::tracking(bool state) {
  if (hasAbsoluteEncoders() && !startupAuthority.absoluteCoordinateOriginsEstablished()) state = false;
  if (state == true) {
    enable(state);
    if (isEnabled()) {
      mountStatus.wake();
      trackingState = TS_SIDEREAL;
    }
  } else

  if (state == false) {
    trackingState = TS_NONE;
  }

  update();
}

// enables or disables power to the mount motors
void Mount::enable(bool state) {
  if (trackerFailed || encoderOriginRestartRequired) state = false;
  #if MOUNT_BRAKE == ON
    // Brake release is a startup-only operation. A fault or explicit disable requires a reboot.
    if (state && brakeMonitoring && (!brakeReleased || brakeFaultLatched)) state = false;
    if (!state) engageBrake();
  #endif

  if (state == false) {
    trackingState = TS_NONE;
    update();
  }

  axis1.enable(state);
  axis2.enable(state);
}

// updates the tracking rates, etc. as appropriate for the mount state
// called by the tracking task but available here for immediate action
void Mount::update() {
  calculateTrackingRates();

  static int lastStatusFlashMs = 0;
  int statusFlashMs = 0;

  #if GOTO_FEATURE == ON
  if (goTo.state == GS_NONE && guide.state < GU_GUIDE) {
  #else
  if (guide.state < GU_GUIDE) {
  #endif

    if (trackingState != TS_SIDEREAL) {
      trackingRateAxis1 = 0.0F;
      trackingRateAxis2 = 0.0F;
    }

    float f1 = 0, f2 = 0;
    if (!guide.activeAxis1() || guide.state == GU_PULSE_GUIDE) {
      f1 = trackingRateAxis1;
      if (transform.mountType != ALTAZM && transform.mountType != ALTALT) {
        f1 += guide.rateAxis1;
        #if AXIS1_PEC == ON
          f1 += pec.rate;
        #endif
      }
      axis1.setSynchronizedFrequency(siderealToRadF(f1)*SIDEREAL_RATIO_F*site.getSiderealRatio());
    }

    if (!guide.activeAxis2() || guide.state == GU_PULSE_GUIDE) {
      f2 = trackingRateAxis2;
      if (transform.mountType != ALTAZM && transform.mountType != ALTALT)  f2 += guide.rateAxis2;
      axis2.setSynchronizedFrequency(siderealToRadF(f2)*SIDEREAL_RATIO_F*site.getSiderealRatio());
    }

    f1 = fabs(f1);
    f2 = fabs(f2);
    if (f2 > f1) f1 = f2;
    if (f1 < 0.20F) statusFlashMs = SF_STOPPED; else
    if (f1 > 3.0F) statusFlashMs = SF_SLEWING; else statusFlashMs = 500.0F/f1;
  } else {
    statusFlashMs = SF_SLEWING;
    axis2.setSynchronizedFrequency(0.0F);
  }

  if (statusFlashMs != lastStatusFlashMs || statusFlashMs == SF_STOPPED) {
    lastStatusFlashMs = statusFlashMs;
    mountStatus.flashRate(statusFlashMs);
    xBusy = statusFlashMs == SF_SLEWING;
  }
}

void Mount::poll() {
  #if NV_INIT_ERROR_REVOKES_AUTHORITY == ON
    if (initError.nv) {
      if (startupAuthority.trusted()) DLF("WRN: Mount, startup authority trust cleared due to NV fault");
      startupAuthority.setTrusted(false, StartupAuthority::Reason::NvFault);
    }
  #endif

  // stop any movement then disable on motor hardware fault
  if (mount.motorFault()) {
    if (startupAuthority.trusted()) {
      DLF("WRN: SA, trust cleared: motor/encoder fault");
    }
    startupAuthority.setTrusted(false, StartupAuthority::Reason::MotorFault);
    if (goTo.state > GS_NONE) goTo.abort(); else
    if (guide.state > GU_NONE) guide.abort(); else
    if (axis1.isEnabled() || axis2.isEnabled()) enable(false);
  }

  // keep track of where we are pointing
  #if MOUNT_COORDS_MEMORY == ON
    saveCoordinateMemory(startupAuthority.trusted() && home.state != HS_HOMING);
  #endif

  update();
}

// calculate tracking and transformed pulse-guide rates in sidereal units
void Mount::calculateTrackingRates() {
  #ifdef HAL_NO_DOUBLE_PRECISION
    #define DiffRange  0.0087266463F         // 30 arc-minutes in radians
    #define DiffRange2 0.017453292F          // 60 arc-minutes in radians
  #else
    #define DiffRange  2.908882086657216e-4L // 1 arc-minute in radians
    #define DiffRange2 5.817764173314432e-4L // 2 arc-minutes in radians
  #endif
  #define DegenerateRange (DiffRange*1.5)    // we were using Deg85

  bool useCorrections = true;
  while (true) {
    if (trackingState == TS_NONE) {
      trackingRateAxis1 = 0.0F;
      trackingRateAxis2 = 0.0F;
      lastTrackingOffsetHA = lastTrackingOffsetDec = NAN;
      return;
    }

    if (transform.isEquatorial() && settings.rc == RC_NONE && trackingRateOffsetRA == 0.0F && trackingRateOffsetDec == 0.0F) {
      trackingRateAxis1 = trackingRate;
      trackingRateAxis2 = 0.0F;
      lastTrackingOffsetHA = lastTrackingOffsetDec = 0.0F;
      return;
    }

    // use one consistent set of rate inputs across task yields
    const TrackingState trackingStateSnapshot = trackingState;
    const float trackingRateSnapshot = trackingRate;
    const float trackingRateOffsetRASnapshot = trackingRateOffsetRA;
    const float trackingRateOffsetDecSnapshot = trackingRateOffsetDec;
    const RateCompensation compensationSnapshot = settings.rc;
    const float guideRateAxis1 = guide.state == GU_PULSE_GUIDE ? guide.rateAxis1 : 0.0F;
    const float guideRateAxis2 = guide.state == GU_PULSE_GUIDE ? guide.rateAxis2 : 0.0F;

    // get positions 1 (or 30) arc-min ahead and behind the current
    updatePosition(CR_MOUNT_ALL);
    // Instrument coordinates include the axis index; no backlash counter is added.
    // Guard this mount frame before pointing-model or refraction corrections.
    double altitude = current.a;
    double declination = current.d;
    double altitude2 = current.aa2;
    PierSide pierSide = current.pierSide;

    // on fast processors calculate true coordinate for a little more accuracy
    #ifndef HAL_SLOW_PROCESSOR
      if (useCorrections) {
        bool modelFallback;
        transform.mountToTopocentric(&current, &modelFallback);
        if (modelFallback) { useCorrections = false; continue; }
        if (transform.mountType == ALTAZM) transform.horToEqu(&current); else
        if (transform.mountType == ALTALT) transform.aaToEqu(&current);
      }
    #endif

    Coordinate ahead = current;
    Coordinate behind = current;
    Y;
    double trackingRange = DiffRange*trackingRateSnapshot;
    ahead.h += trackingRange;
    behind.h -= trackingRange;

    // convert rate offsets to the angular displacement of each endpoint
    float timeInSeconds = radToHrs(DiffRange)*3600.0F;
    float rateOffsetRadsHA = -siderealToRad(trackingRateOffsetRASnapshot)*timeInSeconds;
    float rateOffsetRadsDec = siderealToRad(trackingRateOffsetDecSnapshot)*timeInSeconds;

    // non-equatorial offsets must precede conversion and compensation of both endpoints
    if (!transform.isEquatorial()) {
      rateOffsetRadsHA += siderealToRad(guideRateAxis1)*timeInSeconds;
      rateOffsetRadsDec += siderealToRad(guideRateAxis2)*timeInSeconds;
      ahead.h += rateOffsetRadsHA;
      behind.h -= rateOffsetRadsHA;
      ahead.d += rateOffsetRadsDec;
      behind.d -= rateOffsetRadsDec;
    }

    // Alt/Az refraction and pointing corrections operate on horizon coordinates
    if (transform.mountType == ALTAZM) { transform.equToHor(&ahead); transform.equToHor(&behind); Y; }

    // apply (optional) refraction to both endpoints
    if (useCorrections && (compensationSnapshot == RC_MODEL || compensationSnapshot == RC_MODEL_DUAL ||
        compensationSnapshot == RC_REFRACTION || compensationSnapshot == RC_REFRACTION_DUAL)) {
      transform.topocentricToObservedPlace(&ahead); Y;
      transform.topocentricToObservedPlace(&behind); Y;
    }

    // Alt/Alt refraction updates h/d, so derive both axis coordinates afterward
    if (transform.mountType == ALTALT) { transform.equToAa(&ahead); transform.equToAa(&behind); Y; }

    // apply (optional) pointing model without overwriting the resulting mount coordinates
    bool modelFallback = false;
    if (useCorrections && (compensationSnapshot == RC_MODEL || compensationSnapshot == RC_MODEL_DUAL)) {
      bool aheadFallback;
      transform.observedPlaceToMount(&ahead, &aheadFallback); Y;
      modelFallback = aheadFallback;
      if (!modelFallback) {
        transform.observedPlaceToMount(&behind, &modelFallback); Y;
      }
    }

    // retry before publishing rates if any input changed during a yield
    if (trackingState != trackingStateSnapshot || trackingRate != trackingRateSnapshot ||
        trackingRateOffsetRA != trackingRateOffsetRASnapshot ||
        trackingRateOffsetDec != trackingRateOffsetDecSnapshot || settings.rc != compensationSnapshot ||
        (!transform.isEquatorial() &&
         (guideRateAxis1 != (guide.state == GU_PULSE_GUIDE ? guide.rateAxis1 : 0.0F) ||
          guideRateAxis2 != (guide.state == GU_PULSE_GUIDE ? guide.rateAxis2 : 0.0F)))) {
      useCorrections = true;
      continue;
    }

    // Never difference a full-model endpoint against an index-only endpoint.
    // Rebuild the entire window in the instrument frame if any model step falls back.
    if (modelFallback) { useCorrections = false; continue; }

    // preserve equatorial compensation and tracking-offset ordering
    if (transform.isEquatorial()) {
      if (compensationSnapshot != RC_REFRACTION_DUAL && compensationSnapshot != RC_MODEL_DUAL) { behind.d = ahead.d; }
      ahead.h += rateOffsetRadsHA;
      behind.h -= rateOffsetRadsHA;
      ahead.d += rateOffsetRadsDec;
      behind.d -= rateOffsetRadsDec;
    }

    // transfer to variables named appropriately for mount coordinates
    // these stay double, the differences below are ~5.8e-4 rad from ~1 rad coordinates
    double aheadAxis1, aheadAxis2, behindAxis1, behindAxis2;
    if (transform.mountType == ALTAZM) {
      aheadAxis1 = ahead.z;
      aheadAxis2 = ahead.a;
      behindAxis1 = behind.z;
      behindAxis2 = behind.a;
    } else
    if (transform.mountType == ALTALT) {
      aheadAxis1 = ahead.aa1;
      aheadAxis2 = ahead.aa2;
      behindAxis1 = behind.aa1;
      behindAxis2 = behind.aa2;
    } else {
      aheadAxis1 = ahead.h;
      aheadAxis2 = ahead.d;
      behindAxis1 = behind.h;
      behindAxis2 = behind.d;
    }

    // calculate the Axis1 tracking rate
    // Client offsets and transformed pulse-guide corrections apply without easing.
    // Blend 25% of each small computed change to suppress numerical jitter with less lag.
    const bool offsetsChanged = rateOffsetRadsHA != lastTrackingOffsetHA || rateOffsetRadsDec != lastTrackingOffsetDec;
    if (aheadAxis1 < -Deg90 && behindAxis1 > Deg90) aheadAxis1 += Deg360;
    if (behindAxis1 < -Deg90 && aheadAxis1 > Deg90) behindAxis1 += Deg360;
    float rate1 = (aheadAxis1 - behindAxis1)/DiffRange2;
    if (!offsetsChanged && fabs(trackingRateAxis1 - rate1) <= 0.005F) trackingRateAxis1 = (trackingRateAxis1*3.0F + rate1)/4.0F; else trackingRateAxis1 = rate1;

    // calculate the Axis2 Dec/Alt tracking rate
    float rate2 = (aheadAxis2 - behindAxis2)/DiffRange2;
    if (pierSide == PIER_SIDE_WEST) rate2 = -rate2;
    if (!offsetsChanged && fabs(trackingRateAxis2 - rate2) <= 0.005F) trackingRateAxis2 = (trackingRateAxis2*3.0F + rate2)/4.0F; else trackingRateAxis2 = rate2;

    // override for special case of near a celestial pole
    if (fabs(declination) > Deg90 - DegenerateRange) {
      if (transform.isEquatorial()) trackingRateAxis1 = trackingRateSnapshot; else
      if (transform.mountType == ALTAZM) trackingRateAxis1 = 0.0F; else
      if (transform.mountType == ALTALT) trackingRateAxis1 = 0.0F;
      trackingRateAxis2 = 0.0F;
    }

    // override for both rates for special case near the Azm axis of rotation (Zenith)
    if (altitude > Deg90 - DegenerateRange) {
      // if (transform.isEquatorial()) trackingRateAxis1 = ztr(current.a); else
      // if (transform.mountType == ALTALT) trackingRateAxis1 = ztr(current.a); else
      if (transform.mountType == ALTAZM) trackingRateAxis1 = 0.0F;
      trackingRateAxis2 = 0.0F;
    }

    // override for both rates for special case near the aa1 axis of rotation
    if (transform.mountType == ALTALT && fabs(altitude2) > Deg90 - DegenerateRange) { trackingRateAxis1 = 0.0F; }
    lastTrackingOffsetHA = rateOffsetRadsHA;
    lastTrackingOffsetDec = rateOffsetRadsDec;
    return;
  }
}

// alternate tracking rate calculation method
float Mount::ztr(float a) {
  if (a > degToRadF(89.8F)) return 0.99998667F; else if (a > degToRadF(89.5F)) return 0.99996667F;

  float altH = a + degToRadF(0.25F); if (altH < 0.0F) altH = 0.0F;
  float altL = a - degToRadF(0.25F); if (altL < 0.0F) altL = 0.0F;

  float altHr = altH - transform.trueRefrac(altH);
  float altLr = altL - transform.trueRefrac(altL);

  float r = (altH - altL)/(altHr - altLr); if (r > 1.0F) r = 1.0F;
  return r;
}

// update where we are pointing *now*
void Mount::updatePosition(CoordReturn coordReturn) {
  #if AXIS2_TANGENT_ARM_CORRECTION == ON
    const double poleTolerance = 0.0;
  #else
    // A rounded pole target must not change orientation while the other axis is moving.
    const double poleTolerance = 0.5/axis2.getStepsPerMeasure();
  #endif
  current = transform.instrumentToMount(axis1.getInstrumentCoordinate(), axis2.getInstrumentCoordinate(), current.pierSide, poleTolerance);
  if (isHome()) {
    transform.mountToInstrument(&current, &current.a1, &current.a2);
    current.pierSide = PIER_SIDE_NONE;
  }

  if (transform.mountType == ALTAZM) {
    if (coordReturn == CR_MOUNT_EQU || coordReturn == CR_MOUNT_ALL) transform.horToEqu(&current);
  } else
  if (transform.mountType == ALTALT) {
    transform.aaToEqu(&current);
  } else {
    if (coordReturn == CR_MOUNT_ALT) transform.equToAlt(&current); else
    if (coordReturn == CR_MOUNT_HOR || coordReturn == CR_MOUNT_ALL) transform.equToHor(&current);
  }
}

Mount mount;

#endif
