// Experimental compensation for repeatable encoder measurement error, RA only.
#pragma once

#include "../FilterBase.h"

#if AXIS1_SERVO_FLTR == LEARNING

#ifndef SERVO_LEARNING_HISTORY_SIZE
  #define SERVO_LEARNING_HISTORY_SIZE 240
#endif
#ifndef SERVO_LEARNING_SAMPLE_INTERVAL_MS
  #define SERVO_LEARNING_SAMPLE_INTERVAL_MS 250
#endif
#ifndef SERVO_LEARNING_CORRECTION_FRACTION
  #define SERVO_LEARNING_CORRECTION_FRACTION 0.4F
#endif
#ifndef SERVO_LEARNING_FREQUENCY_HZ
  #define SERVO_LEARNING_FREQUENCY_HZ OFF // strongest acceptable component, or Hz at sidereal tracking
#endif
#ifndef SERVO_LEARNING_MIN_QUALITY
  #define SERVO_LEARNING_MIN_QUALITY 0.8F
#endif
#ifndef SERVO_LEARNING_MIN_AMPLITUDE
  #define SERVO_LEARNING_MIN_AMPLITUDE 2.0F // encoder counts, peak
#endif

class LearningFilter : public Filter {
  public:
    // Window must be positive, history must have at least 25 samples.
    // History includes a work copy;
    // storage is 16 bytes/sample on platforms with 32-bit positions and floats.
    LearningFilter(int smoothingWindowSize, int historyLength);
    ~LearningFilter();
    LearningFilter(const LearningFilter&) = delete;
    LearningFilter& operator=(const LearningFilter&) = delete;

    // Train/apply only during stable tracking; otherwise pass encoder counts through.
    long update(long encoderCounts, long motorCounts, bool learningActive) override;
    void analyze();
    void reset() override;

    struct Status {
      bool active;
      bool learning;
      bool locked;
      int samples;
      float periodCounts;
      float amplitudeCounts;
      float quality; // fraction of detrended error explained by the sinusoid
    };
    Status getStatus() const;

  private:
    struct Sample { int32_t position; float error; };
    bool fit(float cycles, float span, uint32_t generation, float coefficients[4], float& error);
    float periodicCorrection(int32_t position) const;
    void recordSample(int32_t position, float error);

    bool active = false;
    bool initialized = false;
    bool lock = false;
    bool analysisRunning = false;
    int smoothingWindowSize;
    int historyLength;
    uint8_t analysisTaskHandle = 0;
    Sample* samples = nullptr;
    Sample* work = nullptr;
    int sampleHead = 0;
    int sampleCount = 0;
    int8_t sampleDirection = 0;
    uint32_t historyGeneration = 0;
    uint32_t sampleSequence = 0;
    uint32_t analyzedSequence = 0;
    int32_t lastSamplePosition = 0;
    int32_t sampleReference = 0;
    long long lastSampleIndex = 0;
    int32_t lastMotorPosition = 0;
    long long initialDelta = 0;
    float smoothedResidual = 0;
    float sampleSpacingCounts = 0;
    float configuredPeriodCounts = 0; // zero selects automatic frequency search

    int confirmations = 0;
    int32_t modelReference = 0;
    float periodCounts = 0;
    float modelCos = 0;
    float modelSin = 0;
    float fitQuality = 0;
};

extern LearningFilter filterAxis1;

#endif
