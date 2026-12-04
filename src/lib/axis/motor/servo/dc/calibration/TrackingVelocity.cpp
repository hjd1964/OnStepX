// -----------------------------------------------------------------------------------
// Servo breakaway/hold calibration for one selected axis (CALIBRATE_SERVO_AXIS, 1-9).
//
// Each direction searches upward from rest for u_break, then downward after a kick
// for u_hold. Commands are percentages of the driver's velocity range. Encoder
// counts determine motion; kick movement is excluded from hold measurements.
//
// Phases: IDLE -> U_BREAK -> U_HOLD -> reverse -> U_BREAK -> U_HOLD -> report/IDLE.
// Motor states: STOPPED -> SETTLING -> KICKING (hold tests) -> HOLDING -> outcome.
// Breakaway candidates stop and settle between attempts. Samples must exceed both
// the minimum velocity and count thresholds; breakaway samples have a finite cap.
// Results and forward/reverse imbalance are reported for this axis only.
// -----------------------------------------------------------------------------------

#include "TrackingVelocity.h"

#if defined(SERVO_MOTOR_PRESENT) && defined(CALIBRATE_SERVO_DC)

// ---------- Compact logging helpers (one-line logs) ----------
static inline void LOG_HDR(const char* axisPrefix) { V(axisPrefix); VF(" "); }
static inline void LOG_DIR(bool fwd){ VF(fwd ? "F " : "R "); }  // F=forward, R=reverse
static inline const char* PHASE_UB(){ return "UB"; }             // u_break
static inline const char* PHASE_UH(){ return "UH"; }             // u_hold

// Disable servo helpers during calibration (we want raw behavior)
#ifdef SERVO_HYSTERESIS_ENABLE
  #undef SERVO_HYSTERESIS_ENABLE
#endif
#ifdef SERVO_STICTION_KICK
  #undef SERVO_STICTION_KICK
#endif
#ifdef SERVO_NONLINEAR_ENABLE
  #undef SERVO_NONLINEAR_ENABLE
#endif

#ifdef TRACK_AUTOSTART
  #undef TRACK_AUTOSTART
#endif

// ------------------------ UB sampling cap (avoid infinite wait) ---------------------
// UB uses the same consecutive requirement as UH, but we also enforce a hard cap on the
// total number of samples we will take for a single UB candidate before declaring STALLED.
#ifndef SERVO_CAL_UB_MAX_SAMPLES
  #define SERVO_CAL_UB_MAX_SAMPLES 6
#endif

// ------------------------------------------------------------------------------------
// Class methods
// ------------------------------------------------------------------------------------

ServoCalibrateTrackingVelocity::ServoCalibrateTrackingVelocity(uint8_t axisNumber) {
  this->axisNumber = axisNumber;
  snprintf(axisPrefix, sizeof(axisPrefix), "Axis%d ServoCalibrate", axisNumber);
}

void ServoCalibrateTrackingVelocity::resetRunState() {
  enabled = false;
  experimentVelocity = 0.0f;
  experimentMode = false;
  calibrationState = CALIBRATION_IDLE;
  motorState = MOTOR_STOPPED;
  calibrationDirectionIsForward = true;
  calibrationVelocity = targetVelocity = 0.0f;
  currentTime = millis();

  resetCalibrationValues();

  lastStateChangeTime = lastVelocityTime = settleStartTime =
    calibrationStepStartTime = kickStartTime = 0;
  currentTicks = calibrationStepStartTicks = lastTicks = 0;
  lastVelocityMeasurement = 0.0f;
  lastDeltaCounts = 0;
  steadySinceMs = 0;
  steadyStartTicks = 0;
  lastCheckTime = 0;
  velocityMeasurementInitialized = false;

  staircaseIters = 0;
  currentSearchVelocity = 0.0f;
  foundValidMotion = false;

  hasQueuedTest = false;
  queuedState = CALIBRATION_IDLE;
  queuedVelocity = 0.0f;

  consecutiveMovingSamples = 0;
  candidateSampleCount = 0;
}

void ServoCalibrateTrackingVelocity::init() {
  resetRunState();
}

void ServoCalibrateTrackingVelocity::start(float trackingFrequency, long instrumentCoordinateSteps) {
  if (axisNumber != CALIBRATE_SERVO_AXIS) return;

  resetRunState();
  currentTicks = instrumentCoordinateSteps;
  resetVelocityMeasurement();

  LOG_HDR(axisPrefix); VLF("start");

  enabled = true;
  experimentMode = true;
  calibrationDirectionIsForward = true;
  calibrationState = CALIBRATION_U_BREAK;
  motorState = MOTOR_STOPPED;
  calibrationVelocity = SERVO_CALIBRATION_START_VELOCITY_PERCENT;
  targetVelocity = trackingFrequency;
  lastStateChangeTime = currentTime;

  staircaseIters = 0;
  currentSearchVelocity = calibrationVelocity;
  foundValidMotion = false;

  // Test the initial command after settling instead of treating it as a failed test.
  queueNextTest(CALIBRATION_U_BREAK, calibrationVelocity);
  setVelocity(0);
  startSettling();
}

void ServoCalibrateTrackingVelocity::updateState(long instrumentCoordinateSteps) {
  if(!enabled || !experimentMode) return;

  currentTime = millis();
  currentTicks = instrumentCoordinateSteps;

  // An overdue transition must not start a test and refresh its own deadline.
  if (currentTime - lastStateChangeTime > SERVO_CALIBRATION_TIMEOUT) {
    LOG_HDR(axisPrefix); VLF("timeout → reset");
    handleCalibrationFailure();
    return;
  }

  handleMotorState();

  // Only run phase logic when a candidate outcome is resolvable
  if (motorState != MOTOR_RUNNING_STEADY && motorState != MOTOR_STOPPED) return;

  switch (calibrationState) {
    case CALIBRATION_U_BREAK:          processUBreak(); break;
    case CALIBRATION_U_HOLD:           processUHold();  break;
    default: break;
  }
}

// -------------------------------- Motor sub-state machine ---------------------------
void ServoCalibrateTrackingVelocity::handleMotorState() {
  switch (motorState) {
    case MOTOR_SETTLING: {
      float currentVelocity = calculateInstantaneousVelocity();
      if (currentTime - settleStartTime >= SERVO_CALIBRATION_MOTOR_SETTLE_TIME) {
        motorState = MOTOR_STOPPED;
        LOG_HDR(axisPrefix); VF("settled v="); V(currentVelocity); VLF(" sps");
        if (hasQueuedTest) {
          calibrationState = queuedState;
          hasQueuedTest = false;
          startTest(queuedVelocity);
        }
      }
      lastVelocityMeasurement = currentVelocity;
      lastVelocityTime = currentTime;
      break;
    }

    case MOTOR_KICKING:
      if (currentTime - kickStartTime >= SERVO_CALIBRATION_KICK_DURATION_MS) {
        setVelocity(calibrationVelocity);
        motorState = MOTOR_HOLDING;
        calibrationStepStartTime = currentTime;
        calibrationStepStartTicks = currentTicks;
        resetVelocityMeasurement();
        lastVelocityTime = currentTime;
        lastVelocityMeasurement = 0;
        consecutiveMovingSamples = 0;
        candidateSampleCount = 0;

        LOG_HDR(axisPrefix); LOG_DIR(calibrationDirectionIsForward);
        VF("kick→hold @"); V(calibrationVelocity); VLF("%");
      }
      break;

    case MOTOR_HOLDING:
      // Both UB and UH require N consecutive moving samples.
      // UB additionally has a hard sample cap to avoid endless waiting.
      if (currentTime - lastVelocityTime >= SERVO_CALIBRATION_VELOCITY_SETTLE_CHECK_INTERVAL) {
        float v_now = calculateInstantaneousVelocity();
        long  dCounts = lastDeltaCounts;

        const bool isUB = (calibrationState == CALIBRATION_U_BREAK);
        const int  requiredConsec = SERVO_CALIBRATION_REQUIRED_MOVING_SAMPLES;

        const bool movingNow =
          (fabsf(v_now) > SERVO_CALIBRATION_MIN_DETECTABLE_VELOCITY) &&
          (labs(dCounts) >= SERVO_CALIBRATION_MIN_COUNTS_PER_SAMPLE);

        // count total samples in this candidate (UB and UH)
        candidateSampleCount++;

        if (movingNow) {
          consecutiveMovingSamples++;
          LOG_HDR(axisPrefix); LOG_DIR(calibrationDirectionIsForward);
          VF(isUB ? PHASE_UB() : PHASE_UH());
          VF(" hold@"); V(calibrationVelocity); VF("% sps="); V(v_now);
          VF(" cnt="); V(dCounts); VF(" ok "); V(consecutiveMovingSamples);
          VF("/"); V(requiredConsec);
          if (consecutiveMovingSamples >= requiredConsec) VF(" → MOVE");
          VL("");

          if (consecutiveMovingSamples >= requiredConsec) {
            motorState = MOTOR_RUNNING_STEADY;     // accept candidate
            steadySinceMs = currentTime;
            steadyStartTicks = currentTicks;
          }
        } else {
          // failed sample → reset the consecutive counter for BOTH UB and UH
          consecutiveMovingSamples = 0;

          if (isUB) {
            // UB: keep sampling until cap, then fail if we never reached requiredConsec
            if (candidateSampleCount >= SERVO_CAL_UB_MAX_SAMPLES) {
              motorState = MOTOR_STOPPED;
              LOG_HDR(axisPrefix); VLF("HOLD_STALLED (UB: no consecutive move within cap)");
            }
            // else: keep waiting for next sample
          } else {
            // UH: strict — any failure cancels this candidate immediately
            motorState = MOTOR_STOPPED;
            LOG_HDR(axisPrefix); VLF("HOLD_STALLED");
          }
        }

        lastVelocityMeasurement = v_now;
        lastVelocityTime = currentTime;
      }
      break;

    case MOTOR_RUNNING_STEADY:
      // Nothing to do; phase logic will treat as "moved"
      break;

    case MOTOR_STOPPED:
      // Idle; phase logic will interpret as "not moved"
      break;
  }
}

void ServoCalibrateTrackingVelocity::resetVelocityMeasurement() {
  lastCheckTime = currentTime;
  lastTicks = currentTicks;
  lastDeltaCounts = 0;
  velocityMeasurementInitialized = true;
}

// Compute instantaneous velocity in steps/s using elapsed time.
float ServoCalibrateTrackingVelocity::calculateInstantaneousVelocity() {
  if (!velocityMeasurementInitialized) {
    resetVelocityMeasurement();
    return 0.0f;
  }

  float elapsed = (currentTime - lastCheckTime) / 1000.0f;
  if (elapsed <= 0) return 0.0f;

  long dCounts = (currentTicks - lastTicks);
  float velocity = dCounts / elapsed;

#ifdef SERVO_CAL_DEBUG
  VF("DBG: "); V(axisPrefix); VF(" vel%="); V(calibrationVelocity);
  VF(", dTicks="); V(dCounts); VF(", Vel="); V(velocity); VL(" steps/s");
#endif

  lastTicks = currentTicks;
  lastCheckTime = currentTime;
  lastDeltaCounts = dCounts;

  return velocity;
}

// ------------------------------- Helpers & Phase handlers ---------------------------

ServoCalibrateTrackingVelocity::DirectionData&
ServoCalibrateTrackingVelocity::currentDirectionData() {
  return calibrationDirectionIsForward ? fwdData : revData;
}

const ServoCalibrateTrackingVelocity::DirectionData&
ServoCalibrateTrackingVelocity::currentDirectionData() const {
  return calibrationDirectionIsForward ? fwdData : revData;
}

void ServoCalibrateTrackingVelocity::recordMovementData(float velocity, long counts) {
  DirectionData& data = currentDirectionData();
  if (calibrationState == CALIBRATION_U_BREAK) {
    data.breakVel    = velocity;
    data.breakCounts = counts;
  } else {
    data.holdVel     = velocity;
    data.holdCounts  = counts;
  }
}

void ServoCalibrateTrackingVelocity::logTestResult(const char* phase, bool moved) {
  LOG_HDR(axisPrefix); LOG_DIR(calibrationDirectionIsForward);
  V(phase); VF(": "); VF(moved ? "MOVE" : "STALL");
  VF(" @"); V(calibrationVelocity); VF("%");
  if (moved) { VF(" v≈"); V(lastVelocityMeasurement); VF(" sps"); }
  VL("");
}

// u_break: staircase upward from rest until we get a "moved" or hit limits
void ServoCalibrateTrackingVelocity::processUBreak() {
  if (++staircaseIters > SERVO_CALIBRATION_REFINE_MAX_ITERATIONS) {
    LOG_HDR(axisPrefix); VLF("UB iter-limit");
    if (!foundValidMotion) {
      currentDirectionData().u_break = SERVO_CALIBRATION_STOP_VELOCITY_PERCENT;
      LOG_HDR(axisPrefix); VF("UB none→max="); V(currentDirectionData().u_break); VLF("%");
    }
    proceedToUHold();
    return;
  }

  if (motorState != MOTOR_RUNNING_STEADY && motorState != MOTOR_STOPPED) return;

  const bool moved = (motorState == MOTOR_RUNNING_STEADY);
  const float currentAbsVelocity = fabsf(calibrationVelocity);

  LOG_HDR(axisPrefix); LOG_DIR(calibrationDirectionIsForward);
  VF("UB "); VF(moved ? "OK" : "NO"); VF(" @"); V(currentAbsVelocity); VLF("%");

  if (moved) {
    foundValidMotion = true;
    recordMovementData(lastVelocityMeasurement, lastDeltaCounts);
    currentDirectionData().u_break = currentAbsVelocity;
    currentDirectionData().everMoved = true;

    LOG_HDR(axisPrefix); LOG_DIR(calibrationDirectionIsForward);
    VF("UB set="); V(currentAbsVelocity); VF("% v≈"); V(lastVelocityMeasurement); VLF(" sps");
    proceedToUHold();
  } else {
    const float nextAbsVelocity = currentAbsVelocity + SERVO_CALIBRATION_STAIRCASE_STEP_PERCENT;

    if (nextAbsVelocity > SERVO_CALIBRATION_STOP_VELOCITY_PERCENT) {
      if (!foundValidMotion) {
        currentDirectionData().u_break = SERVO_CALIBRATION_STOP_VELOCITY_PERCENT;
        LOG_HDR(axisPrefix); VF("UB none→max="); V(currentDirectionData().u_break); VLF("%");
      }
      proceedToUHold();
    } else {
      calibrationVelocity = calibrationDirectionIsForward ? nextAbsVelocity : -nextAbsVelocity;
      // Each breakaway candidate must start from rest, without carry-over motion.
      setVelocity(0);
      startSettling();
      queueNextTest(CALIBRATION_U_BREAK, calibrationVelocity);
    }
  }
}

// u_hold: staircase downward; each candidate must meet the N-consecutive-moving rule
void ServoCalibrateTrackingVelocity::processUHold() {
  if (++staircaseIters > SERVO_CALIBRATION_REFINE_MAX_ITERATIONS) {
    LOG_HDR(axisPrefix); VLF("UH iter-limit");
    finishUHold();
    return;
  }

  if (motorState != MOTOR_RUNNING_STEADY && motorState != MOTOR_STOPPED) return;

  const bool moved = (motorState == MOTOR_RUNNING_STEADY);
  const float currentAbsVelocity = fabsf(calibrationVelocity);
  const float u_break = currentDirectionData().u_break;

  if (moved) {
    recordMovementData(lastVelocityMeasurement, lastDeltaCounts);
    currentDirectionData().u_hold = currentAbsVelocity;

    logTestResult("u_hold", true);

    const float nextAbsVelocity = currentAbsVelocity - SERVO_CALIBRATION_STAIRCASE_STEP_PERCENT;

    if (nextAbsVelocity < SERVO_CALIBRATION_START_VELOCITY_PERCENT) {
      LOG_HDR(axisPrefix); VF("UH min="); V(currentDirectionData().u_hold); VLF("%");
      finishUHold();
    } else {
      // Kick at u_break to overcome stiction, then test the next-lower candidate
      calibrationVelocity = calibrationDirectionIsForward ? nextAbsVelocity : -nextAbsVelocity;
      setVelocity(calibrationDirectionIsForward ? u_break : -u_break);
      motorState = MOTOR_KICKING;
      kickStartTime = currentTime;
      lastStateChangeTime = currentTime;
    }
  } else {
    logTestResult("u_hold", false);

    if (currentDirectionData().u_hold == 0.0f) {
      currentDirectionData().u_hold = u_break; // fall back
      LOG_HDR(axisPrefix); VF("UH use UB="); V(currentDirectionData().u_hold); VLF("%");
    }
    finishUHold();
  }
}

void ServoCalibrateTrackingVelocity::proceedToUHold() {
  // Transition to u_hold: stop, settle, then queue first test below u_break
  setVelocity(0);
  startSettling();

  calibrationState = CALIBRATION_U_HOLD;
  staircaseIters = 0;

  const float u_break = currentDirectionData().u_break;
  currentSearchVelocity = max(u_break - SERVO_CALIBRATION_STAIRCASE_STEP_PERCENT,
                              SERVO_CALIBRATION_START_VELOCITY_PERCENT);

  LOG_HDR(axisPrefix); VF("UH first="); V(currentSearchVelocity); VLF("%");

  queueNextTest(CALIBRATION_U_HOLD, calibrationDirectionIsForward ? currentSearchVelocity : -currentSearchVelocity);
}

void ServoCalibrateTrackingVelocity::finishUHold() {
  setVelocity(0);
  startSettling();
  switchDirectionOrComplete();
}

void ServoCalibrateTrackingVelocity::switchDirectionOrComplete() {
  if (calibrationDirectionIsForward) {
    calibrationDirectionIsForward = false;
    calibrationState = CALIBRATION_U_BREAK;
    staircaseIters = 0;
    calibrationVelocity = -SERVO_CALIBRATION_START_VELOCITY_PERCENT;
    currentSearchVelocity = fabsf(calibrationVelocity);
    foundValidMotion = false;

    queueNextTest(CALIBRATION_U_BREAK, calibrationVelocity);
    LOG_HDR(axisPrefix); VLF("→ REVERSE");
  } else {
    finishCalibration();
  }
}

void ServoCalibrateTrackingVelocity::finishCalibration() {
  printReport();
  motorState = MOTOR_STOPPED;
  hasQueuedTest = false;
  experimentMode = false;
  calibrationState = CALIBRATION_IDLE;
  setVelocity(0);
  LOG_HDR(axisPrefix); VLF("done");
}

void ServoCalibrateTrackingVelocity::handleCalibrationFailure() {
  LOG_HDR(axisPrefix); VLF("ERR reset");
  experimentMode = false;
  calibrationState = CALIBRATION_IDLE;
  motorState = MOTOR_STOPPED;
  setVelocity(0);
  resetCalibrationValues();
  hasQueuedTest = false;
}

void ServoCalibrateTrackingVelocity::startSettling() {
  // start() and init() can call this before updateState() refreshes currentTime.
  settleStartTime = millis();
  motorState = MOTOR_SETTLING;
}

void ServoCalibrateTrackingVelocity::startTest(float velocity) {
  calibrationVelocity = velocity;
  resetVelocityMeasurement();
  lastVelocityTime = currentTime;
  lastVelocityMeasurement = 0;
  lastStateChangeTime = currentTime;

  consecutiveMovingSamples = 0;
  candidateSampleCount = 0;

  if (calibrationState == CALIBRATION_U_BREAK) {
    setVelocity(calibrationVelocity);
    motorState = MOTOR_HOLDING;
    calibrationStepStartTime = currentTime;
    calibrationStepStartTicks = currentTicks;

    LOG_HDR(axisPrefix); LOG_DIR(calibrationDirectionIsForward);
    VF(PHASE_UB()); VF(" test @"); V(velocity); VLF("%");
  } else {
    float u_break = currentDirectionData().u_break;
    setVelocity(calibrationDirectionIsForward ? u_break : -u_break);
    motorState = MOTOR_KICKING;
    kickStartTime = currentTime;

    LOG_HDR(axisPrefix); LOG_DIR(calibrationDirectionIsForward);
    VF(PHASE_UH()); VF(" kick@"); V(u_break); VF("% → hold@"); V(velocity); VLF("%");
  }
}

void ServoCalibrateTrackingVelocity::setVelocity(float velocityPercent) {
  experimentVelocity = constrain(velocityPercent,
                                 -SERVO_CALIBRATION_STOP_VELOCITY_PERCENT,
                                 +SERVO_CALIBRATION_STOP_VELOCITY_PERCENT);
}

// -------- Getters -------------------------------------------------------------------
float ServoCalibrateTrackingVelocity::getU_break(bool forward) {
  return forward ? fwdData.u_break : revData.u_break;
}

float ServoCalibrateTrackingVelocity::getU_hold(bool forward) {
  return forward ? fwdData.u_hold : revData.u_hold;
}

// -------- Reports -------------------------------------------------------------------
void ServoCalibrateTrackingVelocity::printReport(const char* prefix,
                                                 const DirectionData& fwd,
                                                 const DirectionData& rev) {
  VF("\n=== Calibration Report: "); V(prefix); VLF(" ===");
  VLF("Dir  | u_break                         | u_hold");
  VLF("-----+---------------------------------+---------------------------------");

  auto printRow = [&](const char* dir, const DirectionData& data) {
    VF(dir); VF("  | ");
    VF("pct "); V(data.u_break); VF("%, v "); V(data.breakVel); VF(" steps/s, cnt "); V(data.breakCounts); VF("  | ");
    VF("pct "); V(data.u_hold);  VF("%, v "); V(data.holdVel);  VF(" steps/s, cnt "); V(data.holdCounts);  VL("");
  };

  printRow("FWD", fwd);
  printRow("REV", rev);

  float breakDeltaAbs = fabsf(fwd.u_break - rev.u_break);
  float holdDeltaAbs  = fabsf(rev.u_hold - fwd.u_hold);

  VF("Δ u_break: "); V(breakDeltaAbs); VF("%, ");
  VF("Δ u_hold: ");  V(holdDeltaAbs);  VLF("%");

  if (fwd.u_hold > 0.0f && rev.u_hold > 0.0f) {
    float avgTracking = (fwd.u_hold + rev.u_hold) / 2.0f;
    float holdImbalancePct = (avgTracking > 0.0f)
      ? (fabsf(fwd.u_hold - rev.u_hold) / avgTracking * 100.0f)
      : 0.0f;

    VF("u_hold imbalance vs avg: "); V(holdImbalancePct); VLF("%");

    if (holdImbalancePct > SERVO_CALIBRATION_IMBALANCE_ERROR_THRESHOLD) {
      VF("WARN: "); V(prefix); VF(" Imbalance: "); V(holdImbalancePct); VL("%");
    }
  }

  if (fwd.u_hold >= SERVO_CALIBRATION_STOP_VELOCITY_PERCENT - 0.1f) VLF("WARN: FWD velocity at calibration limit");
  if (rev.u_hold >= SERVO_CALIBRATION_STOP_VELOCITY_PERCENT - 0.1f) VLF("WARN: REV velocity at calibration limit");

  VF("=== End Report ===\n");
}

void ServoCalibrateTrackingVelocity::printReport() {
  printReport(axisPrefix, fwdData, revData);
}

void ServoCalibrateTrackingVelocity::resetCalibrationValues() {
  fwdData = DirectionData();
  revData = DirectionData();
}

#endif  // SERVO_MOTOR_PRESENT && CALIBRATE_SERVO_DC
