// Experimental encoder cyclic-error compensation. Commanded position is the
// reference: it must represent actual motion accurately during training. This
// cannot distinguish encoder error from real periodic following error on its own.
#include "Learning.h"

#if AXIS1_SERVO_FLTR == LEARNING

#include <new>
#include <limits.h>
#include "../../../../../tasks/OnTask.h"

void learningAnalyze() { filterAxis1.analyze(); }

LearningFilter::LearningFilter(int smoothingWindowSize, int historyLength)
  : smoothingWindowSize(smoothingWindowSize), historyLength(historyLength) {
  if (smoothingWindowSize < 1 || historyLength < 25) return;
  if ((size_t)historyLength > ((size_t)-1)/sizeof(Sample)/2) return;
  const float fraction = SERVO_LEARNING_CORRECTION_FRACTION;
  const float quality = SERVO_LEARNING_MIN_QUALITY;
  const float amplitude = SERVO_LEARNING_MIN_AMPLITUDE;
  if (isnan(fraction) || isinf(fraction) || isnan(quality) || isinf(quality) ||
      quality < 0 || quality > 1 || isnan(amplitude) || isinf(amplitude) || amplitude < 0) return;
  const float trackingCps = (AXIS1_COUNTS_PER_DEGREE/240.0F)*SIDEREAL_RATIO_F;
  sampleSpacingCounts = trackingCps*(SERVO_LEARNING_SAMPLE_INTERVAL_MS/1000.0F);
  if (isnan(sampleSpacingCounts) || isinf(sampleSpacingCounts) || sampleSpacingCounts <= 0) return;
  if (sampleSpacingCounts < 1) sampleSpacingCounts = 1;
  const float frequency = SERVO_LEARNING_FREQUENCY_HZ;
  if (frequency != OFF) {
    if (isnan(frequency) || isinf(frequency) || frequency <= 0) return;
    configuredPeriodCounts = trackingCps/(frequency > 0 ? frequency : 1.0F);
    // A selected frequency still needs enough samples per cycle and enough
    // cycles per history. Invalid settings safely leave the filter disabled.
    if (isnan(configuredPeriodCounts) || isinf(configuredPeriodCounts) ||
        configuredPeriodCounts < 12*sampleSpacingCounts ||
        configuredPeriodCounts > (historyLength - 1)*sampleSpacingCounts/2) return;
  }
  samples = new (std::nothrow) Sample[(size_t)historyLength*2];
  if (!samples) return;
  work = samples + historyLength;
  active = true;
}

LearningFilter::~LearningFilter() { delete[] samples; }

void LearningFilter::reset() {
  ++historyGeneration; // invalidate an analysis that yielded to this reset
  initialized = false;
  lock = false;
  sampleHead = sampleCount = 0;
  sampleDirection = 0;
  sampleSequence = analyzedSequence = 0;
  confirmations = 0;
  periodCounts = modelCos = modelSin = fitQuality = 0;
  // Keep the task handle: restarting learning must not register another task.
}

void LearningFilter::recordSample(int32_t position, float error) {
  samples[sampleHead] = {position, error};
  sampleHead = (sampleHead + 1) % historyLength;
  if (sampleCount < historyLength) ++sampleCount;
  lastSamplePosition = position;
  ++sampleSequence;
}

float LearningFilter::periodicCorrection(int32_t position) const {
  if (!lock || periodCounts <= 0) return 0;
  const double turns = (double)((long long)position - modelReference)/periodCounts;
  const float phase = (float)fmod(turns, 1.0)*(float)(2.0*PI);
  float fraction = SERVO_LEARNING_CORRECTION_FRACTION;
  if (fraction < 0) fraction = 0;
  if (fraction > 1) fraction = 1;
  return fraction*(modelCos*cosf(phase) + modelSin*sinf(phase));
}

long LearningFilter::update(long encoderCounts, long motorCounts, bool learningActive) {
  if (!active) return encoderCounts;
  if (!learningActive) {
    if (initialized) reset();
    return encoderCounts;
  }

  const long long delta = (long long)encoderCounts - motorCounts;
  if (initialized) {
    const long long distance = (long long)encoderCounts - lastSamplePosition;
    const long long commandedDistance = (long long)motorCounts - lastMotorPosition;
    const int8_t direction = distance > 0 ? 1 : (distance < 0 ? -1 : 0);
    // Do not stitch across a slew, coordinate jump, reversal or missing span.
    if (fabsf((float)distance) > sampleSpacingCounts*2.5F ||
        fabsf((float)commandedDistance) > sampleSpacingCounts*2.5F ||
        (fabsf((float)distance) >= sampleSpacingCounts && sampleDirection && direction != sampleDirection)) reset();
  }
  if (!initialized) {
    if (!analysisTaskHandle) {
      analysisTaskHandle = tasks.add(2000, 0, true, 7, learningAnalyze, "Learn");
      if (!analysisTaskHandle) {
        DLF("ERR: Learning filter analysis task failed; filter disabled.");
        active = false;
        return encoderCounts;
      }
    }
    initialDelta = delta;
    smoothedResidual = 0;
    sampleReference = encoderCounts;
    lastSampleIndex = 0;
    initialized = true;
    recordSample(encoderCounts, 0);
  } else {
    // Filter changes about an integer reference; large DC offsets retain precision.
    const float residual = (float)(delta - initialDelta);
    smoothedResidual += (residual - smoothedResidual)/smoothingWindowSize;
    // Sample on a fixed position grid. Measuring every interval from the last
    // recorded position biases the sample spacing whenever counts are uneven.
    const long long index = (long long)((double)((long long)encoderCounts - sampleReference)/sampleSpacingCounts);
    const long long advance = index - lastSampleIndex;
    if ((!sampleDirection && advance) || sampleDirection*advance > 0) {
      sampleDirection = advance > 0 ? 1 : -1;
      lastSampleIndex = index;
      recordSample(encoderCounts, smoothedResidual);
    }
  }
  lastMotorPosition = motorCounts;
  const float correctedResidual = smoothedResidual - periodicCorrection(encoderCounts);
  const long long result = (long long)motorCounts + initialDelta +
    (long long)((double)correctedResidual + (correctedResidual < 0 ? -0.5 : 0.5));
  if (result > LONG_MAX) return LONG_MAX;
  if (result < LONG_MIN) return LONG_MIN;
  return (long)result;
}

// Fit offset + linear trend + cosine + sine. Keeping the trend in the fit stops
// drift and constant following error from being mistaken for encoder cyclic error.
bool LearningFilter::fit(float cycles, float span, uint32_t generation,
                         float coefficients[4], float& error) {
  double normal[4][5] = {};
  double energy = 0;
  const float offset = work[0].error;
  for (int sample = 0; sample < historyLength; ++sample) {
    const float position = (float)((long long)work[sample].position - work[0].position)/span;
    const float phase = (float)(2.0*PI)*cycles*position;
    const float row[4] = {1, position - 0.5F, cosf(phase), sinf(phase)};
    const float value = work[sample].error - offset;
    energy += (double)value*value;
    for (int i = 0; i < 4; ++i) {
      normal[i][4] += (double)row[i]*value;
      for (int j = 0; j < 4; ++j) normal[i][j] += (double)row[i]*row[j];
    }
    Y;
    if (historyGeneration != generation) return false;
  }
  double rhs[4];
  for (int i = 0; i < 4; ++i) rhs[i] = normal[i][4];
  for (int col = 0; col < 4; ++col) {
    int pivot = col;
    for (int row = col + 1; row < 4; ++row)
      if (fabsf((float)normal[row][col]) > fabsf((float)normal[pivot][col])) pivot = row;
    if (fabsf((float)normal[pivot][col]) < 1.0e-9F) return false;
    if (pivot != col) for (int j = col; j < 5; ++j) {
      const double swap = normal[col][j]; normal[col][j] = normal[pivot][j]; normal[pivot][j] = swap;
    }
    const double divisor = normal[col][col];
    for (int j = col; j < 5; ++j) normal[col][j] /= divisor;
    for (int row = 0; row < 4; ++row) if (row != col) {
      const double factor = normal[row][col];
      for (int j = col; j < 5; ++j) normal[row][j] -= factor*normal[col][j];
    }
  }
  double remainder = energy;
  for (int i = 0; i < 4; ++i) {
    coefficients[i] = (float)normal[i][4];
    remainder -= normal[i][4]*rhs[i];
  }
  error = remainder > 0 ? (float)remainder : 0;
  return true;
}

void LearningFilter::analyze() {
  if (!active || !initialized || analysisRunning || sampleCount < historyLength) return;
  const uint32_t stride = (uint32_t)max(1, historyLength/8);
  if (analyzedSequence && sampleSequence - analyzedSequence < stride) return;
  analyzedSequence = sampleSequence;
  analysisRunning = true;
  const uint32_t generation = historyGeneration;
  // No yield during this small copy: update() runs cooperatively, never in an ISR.
  for (int i = 0; i < historyLength; ++i) work[i] = samples[(sampleHead + i) % historyLength];
  const float span = (float)((long long)work[historyLength - 1].position - work[0].position);
  if (span == 0) { analysisRunning = false; return; }
  double sx = 0, sy = 0, sxx = 0, sxy = 0, syy = 0;
  for (int i = 0; i < historyLength; ++i) {
    const double x = (double)((long long)work[i].position - work[0].position)/span - 0.5;
    const double y = work[i].error - work[0].error;
    sx += x; sy += y; sxx += x*x; sxy += x*y; syy += y*y;
  }
  const double denominator = historyLength*sxx - sx*sx;
  if (denominator <= 0) { analysisRunning = false; return; }
  const double slope = (historyLength*sxy - sx*sy)/denominator;
  const double intercept = (sy - slope*sx)/historyLength;
  const double baseline = syy - intercept*sy - slope*sxy;
  if (baseline < 0.01*historyLength) {
    lock = false; confirmations = 0; fitQuality = 0; analysisRunning = false; return;
  }

  float bestError = (float)baseline;
  float bestCycles = 0;
  float best[4] = {};
  if (configuredPeriodCounts > 0) {
    // Fit only the selected physical frequency; never substitute a stronger one.
    const float cycles = fabsf(span)/configuredPeriodCounts;
    if (cycles < 2 || cycles > (historyLength - 1)/12.0F) {
      lock = false; confirmations = 0; fitQuality = 0; analysisRunning = false; return;
    }
    float coefficients[4], error;
    const bool fitted = fit(cycles, span, generation, coefficients, error);
    if (historyGeneration != generation) { analysisRunning = false; return; }
    if (fitted && error < bestError) {
      bestError = error; bestCycles = cycles;
      for (int i = 0; i < 4; ++i) best[i] = coefficients[i];
    }
  } else {
    // Automatic search requires at least two cycles and caps the search at ten.
    const float maxCycles = historyLength < 121 ? (historyLength - 1)/12.0F : 10.0F;
    for (int step = 40; step*0.05F <= maxCycles; ++step) {
      float coefficients[4], error;
      const bool fitted = fit(step*0.05F, span, generation, coefficients, error);
      if (historyGeneration != generation) { analysisRunning = false; return; }
      if (fitted && error < bestError) {
        bestError = error; bestCycles = step*0.05F;
        for (int i = 0; i < 4; ++i) best[i] = coefficients[i];
      }
    }
    const float center = bestCycles;
    for (int step = -10; center > 0 && step <= 10; ++step) {
      const float cycles = center + step*0.005F;
      if (cycles < 2 || cycles > maxCycles) continue;
      float coefficients[4], error;
      const bool fitted = fit(cycles, span, generation, coefficients, error);
      if (historyGeneration != generation) { analysisRunning = false; return; }
      if (fitted && error < bestError) {
        bestError = error; bestCycles = cycles;
        for (int i = 0; i < 4; ++i) best[i] = coefficients[i];
      }
    }
  }
  fitQuality = 1.0F - bestError/(float)baseline;
  const float amplitude = sqrtf(best[2]*best[2] + best[3]*best[3]);
  if (!bestCycles || fitQuality < SERVO_LEARNING_MIN_QUALITY || amplitude < SERVO_LEARNING_MIN_AMPLITUDE) {
    lock = false; confirmations = 0; analysisRunning = false; return;
  }
  const float candidatePeriod = configuredPeriodCounts > 0 ? configuredPeriodCounts : fabsf(span)/bestCycles;
  const int32_t reference = work[historyLength - 1].position;
  const float phase = (float)(2.0*PI)*bestCycles*(span > 0 ? 1.0F : -1.0F);
  const float sineCoefficient = span > 0 ? best[3] : -best[3];
  const float cosine = best[2]*cosf(phase) + sineCoefficient*sinf(phase);
  const float sine = -best[2]*sinf(phase) + sineCoefficient*cosf(phase);
  bool consistent = false;
  if (confirmations && periodCounts > 0) {
    const double turns = (double)((long long)reference - modelReference)/periodCounts;
    const float previousPhase = (float)fmod(turns, 1.0)*(float)(2.0*PI);
    const float previousCos = modelCos*cosf(previousPhase) + modelSin*sinf(previousPhase);
    const float previousSin = -modelCos*sinf(previousPhase) + modelSin*cosf(previousPhase);
    const float dc = cosine - previousCos, ds = sine - previousSin;
    consistent = fabsf(candidatePeriod/periodCounts - 1.0F) < 0.02F &&
      dc*dc + ds*ds < amplitude*amplitude*0.09F;
  }
  confirmations = consistent ? (confirmations < 3 ? confirmations + 1 : 3) : 1;
  // Reference phase to encoder position, never to a circular-buffer slot.
  modelReference = reference;
  modelCos = cosine; modelSin = sine; periodCounts = candidatePeriod;
  lock = confirmations >= 3;
  analysisRunning = false;
  D("Learning: lock="); D(lock); D(", quality="); D(fitQuality);
  D(", period counts="); D(periodCounts); D(", amplitude counts="); DL(amplitude);
}

LearningFilter::Status LearningFilter::getStatus() const {
  return {active, initialized, lock, sampleCount, periodCounts,
          sqrtf(modelCos*modelCos + modelSin*modelSin), fitQuality};
}

LearningFilter filterAxis1(AXIS1_SERVO_FLTR_WSIZE, SERVO_LEARNING_HISTORY_SIZE);

#endif
