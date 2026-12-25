//--------------------------------------------------------------------------------------------------
// telescope mount control, PEC

#include "Pec.h"

#ifdef MOUNT_PRESENT 

#if AXIS1_PEC == ON
  #include "../../../lib/tasks/OnTask.h"
  #include "../../../lib/nv/Nv.h"

  #include "../../../lib/sense/Sense.h"
  #include "../../Telescope.h"
  #include "../goto/Goto.h"
  #include "../guide/Guide.h"
  #include "../park/Park.h"

  #if (PEC_SENSE) == OFF
    bool wormSenseFirst = true;
  #else
    bool wormSenseFirst = false;
  #endif

  inline void pecWrapper() { pec.poll(); }

  bool Pec::saveData() {
    if (!buffer || bufferSize <= 0 || !nvIv.isReady()) {
      DLF("WRN: Pec::saveData(), PEC data or NV partition unavailable");
      return false;
    }
    if (nvIv.writeBytes(0, buffer, bufferSize) != NvVolume::Status::Ok) {
      DLF("WRN: Nv, write failed for PEC data");
      return false;
    }
    settings.recorded = true;
    if (nv().kv().put(nvKey, settings) != KvPartition::Status::Ok) {
      DLF("WRN: Nv, write failed for PEC_SETTINGS");
      return false;
    }
    return true;
  }

  void Pec::init() {
    nvKey = nv().kv().computeKey("PEC_SETTINGS");
    if (!nv().kv().getOrInit(nvKey, settings)) { DLF("WRN: Nv, init failed for PEC_SETTINGS"); }

    settings.recorded = constrain(settings.recorded, false, true);
    settings.state = constrain(settings.state, PEC_NONE, PEC_RECORD);
    settings.wormRotationSteps = constrain(settings.wormRotationSteps, 0, 129600000);

    NvVolume& nvVolume = nv().volume();
    if (!nvVolume.isMounted()) {
      DLF("WRN: Pec::init(); NV volume not mounted");
      return;
    }

    // Bind IvPartition to the PEC partition by name.
    if (nvIv.init(nvVolume, "PEC")) {
      VLF("MSG: Nv, partition 'PEC' mounted");
    } else {
      DLF("WRN: Pec::init(); can't find PEC partition!");
      return;
    }

    stepsPerSiderealSecond = (axis1.getStepsPerMeasure()/RAD_DEG_RATIO)/240.0L;
    stepsPerSiderealSecondI = lroundf(stepsPerSiderealSecond);
    stepsPerMicroSecond = (stepsPerSiderealSecond*SIDEREAL_RATIO)/1000000.0L;

    wormRotationSeconds = round(settings.wormRotationSteps/stepsPerSiderealSecond);
    bufferSize = wormRotationSeconds;

    if (bufferSize > 0) {
      if (bufferSize < 61) {
        DLF("WRN: Pec::init(), invalid bufferSize (minimum worm rotation 61 seconds)");
        bufferSize = 0;
        initError.value = true;
      } else
      if (bufferSize > nvIv.sizeBytes()) {
        DLF("WRN: Pec::init(), bufferSize exceeds PEC partition size - PEC disabled");
        bufferSize = 0;
        initError.value = true;
      } else {
        buffer = (int8_t*)malloc(bufferSize * sizeof(*buffer));
        if (buffer == NULL) {
          bufferSize = 0;
          initError.value = true;
          DLF("WRN: Pec::init(), bufferSize exceeds available RAM - PEC disabled");
        } else {
          VF("MSG: Mount, PEC allocated buffer "); V(bufferSize * (long)sizeof(*buffer)); VLF(" bytes");

          if (nvIv.readBytes(0, buffer, bufferSize) != NvVolume::Status::Ok) {
            free(buffer);
            buffer = nullptr;
            bufferSize = 0;
            settings.state = PEC_NONE;
            settings.recorded = false;
            initError.value = true;
            DLF("ERR: Pec::init(), reading PEC data failed - PEC disabled");
            return;
          }
          playbackDirty = true;

          if (settings.state > PEC_RECORD) {
            settings.state = PEC_NONE;
            initError.value = true;
            DLF("ERR: Pec::init(), bad NV settings.state");
          }

          if (!settings.recorded) settings.state = PEC_NONE;

          #if (PEC_SENSE) == OFF
            settings.state = PEC_NONE;
          #else
            VLF("MSG: Mount, PEC adding sense");
            senseHandle = sense.add(PEC_SENSE_PIN, PEC_SENSE_INIT, PEC_SENSE);
          #endif

          VF("MSG: Mount, PEC start monitor task (rate 10ms priority 3)... ");
          monitorHandle = tasks.add(10, 0, true, 3, pecWrapper, "MntPec");
          if (monitorHandle) { VLF("success"); } else { VLF("FAILED!"); }
        }
      }
    }
    if (bufferSize <= 0) { bufferSize = 0; settings.state = PEC_NONE; settings.recorded = false; }
    if (wormRotationSeconds > bufferSize) wormRotationSeconds = bufferSize;
  }

  void Pec::poll() {
    // PEC is only active when we're tracking at the sidereal rate with a guide rate that makes sense
    #if GOTO_FEATURE == ON
      if (park.state > PS_UNPARKED || goTo.state != GS_NONE) { disable(); return; }
    #endif
    if (!mount.isTracking() || guide.state > GU_PULSE_GUIDE) { disable(); return; }

    // keep track of our current step position, and when the step position on the worm wraps during playback
    long axis1Steps = axis1.getMotorPositionSteps();

    #if (PEC_SENSE) == OFF
      wormSenseFirst = true;
    #else
      bool lastState = wormIndexState;
      wormIndexState = sense.isOn(senseHandle);

      // after a pause there's no earlier reading, so a sensor that is already on isn't an edge
      if (!wormIndexStateValid) { lastState = wormIndexState; wormIndexStateValid = true; }

      // digital or analog pec sense, with 60 second delay before redetect
      long dist;
      if (wormSenseSteps > axis1Steps) dist = wormSenseSteps - axis1Steps; else dist = axis1Steps - wormSenseSteps;

      if (wormIndexSenseThisSecond && dist > stepsPerSiderealSecond*2.0) wormIndexSenseThisSecond = false;

      // the 60 second delay only applies once an index has been found, the first one is taken wherever it is
      if ((!wormSenseFirst || dist > stepsPerSiderealSecond*60.0) && wormIndexState != lastState && wormIndexState == true) {
        VLF("MSG: Mount, PEC index detected");
        wormSenseSteps = axis1Steps;
        wormSenseFirst = true;
        bufferStart = true;
        wormIndexSenseThisSecond = true;
      } else bufferStart = false;

    #endif

    if (settings.state == PEC_NONE) {
      accGuideTimeValid = false;
      accGuideStartTime = 0;
      rate = 0.0F;
      return;
    }
    if (!wormSenseFirst) return;

    // worm step position corrected for any index found
    #if (PEC_SENSE) == OFF
      long lastWormRotationSteps = wormRotationSteps;
    #endif
    wormRotationSteps = axis1Steps - wormSenseSteps;
    while (wormRotationSteps >= settings.wormRotationSteps) wormRotationSteps -= settings.wormRotationSteps;
    while (wormRotationSteps < 0) wormRotationSteps += settings.wormRotationSteps;

    #if (PEC_SENSE) == OFF
      if (lastWormRotationSteps - wormRotationSteps > settings.wormRotationSteps/2) {
        VLF("MSG: Mount, PEC virtual index detected");
        bufferStart = true;
      } else bufferStart = false;
    #endif

    // handle playing back and recording PEC
    noInterrupts();
    unsigned long lastFs = fracLAST;
    interrupts();

    // start playing PEC
    if (settings.state == PEC_READY_PLAY) {
      // makes sure the index is at the start of a second before resuming play
      if ((long)fmod(wormRotationSteps, stepsPerSiderealSecond) == 0) {
        VLF("MSG: Mount, PEC started playing");
        settings.state = PEC_PLAY;
        bufferIndex = lroundf(wormRotationSteps/stepsPerSiderealSecond) % wormRotationSeconds;
        // Load the correction immediately, even if playback resumes in the same slot.
        lastBufferIndex = -1;
        wormRotationStartTimeFs = lastFs;
        wormRotationElapsedSeconds = 0;
        bufferStart = false;
      }
    } else
    // start recording PEC
    if (settings.state == PEC_READY_RECORD) {
      if ((long)fmod(wormRotationSteps, stepsPerSiderealSecond) == 0) {
        VLF("MSG: Mount, PEC started recording");
        settings.state = PEC_RECORD;
        bufferIndex = lroundf(wormRotationSteps/stepsPerSiderealSecond) % wormRotationSeconds;
        firstRecording = !settings.recorded;
        lastBufferIndex = bufferIndex;
        wormRotationStartTimeFs = lastFs;
        wormRotationElapsedSeconds = 0;
        accGuideAxis1 = 0.0L;
        accBlendAxis1 = 0.0F;
        accGuideStartTime = micros();
        accGuideTimeValid = true;
      }
    } else
    // and once the PEC data is all stored, indicate that it's valid and start using it
    if (settings.state == PEC_RECORD && wormRotationElapsedSeconds >= wormRotationSeconds) {
      VLF("MSG: Mount, PEC recording complete switched to playing");
      settings.state = PEC_PLAY;
      settings.recorded = true;
      // Apply the first playback correction now, even though the slot hasn't changed.
      lastBufferIndex = -1;
    }

    // reset the buffer index to match the worm index
    if (bufferStart && settings.state != PEC_RECORD) {
      bufferIndex = 0;
      wormRotationStartTimeFs = lastFs;
      wormRotationElapsedSeconds = 0;
    }

    // Increment the PEC index once a second and make it go back to zero when the
    // worm finishes a rotation, this code works when crossing zero
    // seconds are counted from the start time so the fractional part of FRACTIONAL_SEC doesn't accumulate
    if ((long)(lastFs - wormRotationStartTimeFs) >= lroundf((wormRotationElapsedSeconds + 1)*FRACTIONAL_SEC)) { wormRotationElapsedSeconds++; bufferIndex++; }
    bufferIndex = ((bufferIndex % wormRotationSeconds) + wormRotationSeconds) % wormRotationSeconds;

    // Flush the current guide interval before storing the second that just ended.
    accumulateGuideSteps();

    // falls in whenever the pecIndex changes, which is once a sidereal second
    if (bufferIndex != lastBufferIndex) {
      // the slot for the second that has just ended
      long endedIndex = lastBufferIndex;
      lastBufferIndex = bufferIndex;

      // assume no change to tracking rate
      float lastRate = rate;
      rate = 0.0F;

      if (settings.state == PEC_RECORD) {
        // get guide steps taken from the accumulator, during the second that has just ended
        int i = round(accGuideAxis1);

        // stay within +/- one sidereal rate for corrections
        if (i < -stepsPerSiderealSecondI) i = -stepsPerSiderealSecondI;
        if (i >  stepsPerSiderealSecondI) i =  stepsPerSiderealSecondI;

        // restrict to valid range
        if (i < -127) i = -127; else if (i >  127) i = 127;

        // remove steps from the accumulator, before averaging so only the rounding and range limits carry over
        accGuideAxis1 -= i;

        // apply weighted average, carrying its rounding over to the next second so no steps are lost
        if (!firstRecording) {
          float blend = (i + buffer[endedIndex]*2)/3.0F + accBlendAxis1;
          i = lroundf(blend);
          if (i < -127) i = -127; else if (i >  127) i = 127;
          accBlendAxis1 = blend - i;
        }

        buffer[endedIndex] = i;
        playbackDirty = true;
      }

      if (settings.state == PEC_PLAY) {
        // play the next second's value, one second before it was recorded, an estimate of the latency between image acquisition and response
        // if sending values directly to OnStep from PECprep, etc. be sure to account for this
        // filtered, drift-corrected steps ahead or behind for this one-second slot
        int j = bufferIndex + 1; if (j == wormRotationSeconds) j = 0;
        float i = getPlaybackSteps(j);
        if (i >  stepsPerSiderealSecondI) i =  stepsPerSiderealSecondI;
        if (i < -stepsPerSiderealSecondI) i = -stepsPerSiderealSecondI;
        rate = i/stepsPerSiderealSecond;
      }

      // apply the new rate now, not at the mount's next once a second update
      if (rate != lastRate) mount.update();
    }
  }

  // Integrate the old requested rate before Guide changes it. Polling also flushes
  // this interval, so guide starts/stops/reversals between polls aren't lost.
  void Pec::accumulateGuideSteps() {
    bool recording = settings.state == PEC_RECORD && mount.isTracking() && guide.state <= GU_PULSE_GUIDE;
    #if GOTO_FEATURE == ON
      recording = recording && park.state == PS_UNPARKED && goTo.state == GS_NONE;
    #endif
    if (!recording) {
      accGuideTimeValid = false;
      accGuideStartTime = 0;
      return;
    }

    unsigned long now = micros();
    if (accGuideTimeValid) {
      accGuideAxis1 += stepsPerMicroSecond*(unsigned long)(now - accGuideStartTime)*guide.rateAxis1;
    }
    accGuideStartTime = now;
    accGuideTimeValid = true;
  }

  // worm position, in steps from the index plus one, or 0 if the index isn't known
  long Pec::getWormPosition() {
    if (!wormSenseFirst || settings.wormRotationSteps <= 0) return 0;
    long steps = (axis1.getMotorPositionSteps() - wormSenseSteps) % settings.wormRotationSteps;
    if (steps < 0) steps += settings.wormRotationSteps;
    return steps + 1;
  }

  // puts the index back so the worm is at this position, after the motor step count was reset
  void Pec::setWormPosition(long value) {
    if (value <= 0 || value > settings.wormRotationSteps) return;
    wormSenseSteps = axis1.getMotorPositionSteps() - (value - 1);
    wormSenseFirst = true;
    VLF("MSG: Mount, PEC index position restored");
  }

  // disable PEC
  void Pec::disable() {
    accGuideTimeValid = false;
    accGuideStartTime = 0;
    #if (PEC_SENSE) != OFF
      // the index sensor isn't read while paused
      wormIndexStateValid = false;
    #endif

    // give up recording if we stop tracking at the sidereal rate
    // don't zero the PEC offset, we don't want things moving and it really doesn't matter 
    if (settings.state == PEC_RECORD || settings.state == PEC_READY_RECORD) {
      VLF("MSG: Mount, PEC recording stopped");
      settings.state = PEC_NONE;
      rate = 0.0F;
    } 
    // get ready to re-index when tracking comes back
    if (settings.state == PEC_PLAY) {
      VLF("MSG: Mount, PEC playing paused");
      settings.state = PEC_READY_PLAY;
      rate = 0.0F;
    } 
  }

  // Optional circular, symmetric binomial filter, spanning +/-PEC_FILTER seconds.
  // Neither smoothing nor drift removal feeds back into recording.
  float Pec::getPlaybackSteps(long index) {
    if (wormRotationSeconds <= 0) return 0.0F;
    if (playbackDirty) {
      long sum = 0;
      for (long i = 0; i < wormRotationSeconds; i++) sum += buffer[i];
      playbackMean = (float)sum/wormRotationSeconds;
      playbackDirty = false;
    }

    #if PEC_FILTER > 0
      long weightedSteps = 0;
      int weight = 1;
      for (int tap = 0; tap <= 2*PEC_FILTER; tap++) {
        long slot = (index + tap - PEC_FILTER + wormRotationSeconds) % wormRotationSeconds;
        weightedSteps += (long)weight*buffer[slot];
        // Generate row 2*PEC_FILTER of Pascal's triangle without a coefficient buffer.
        weight = weight*(2*PEC_FILTER - tap)/(tap + 1);
      }
      // Binomial weights sum to 2^(2*radius). Normalize before removing cycle drift.
      return weightedSteps/(float)(1UL << (2*PEC_FILTER)) - playbackMean;
    #else
      return buffer[index] - playbackMean;
    #endif
  }

#endif

  Pec pec;

#endif
