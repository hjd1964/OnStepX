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

          bool bufferNeedsInit = true;
          nvIv.readBytes(0, buffer, bufferSize);
          for (int i = 0; i < bufferSize; i++) { if (buffer[i] != 0) bufferNeedsInit = false; }
          if (bufferNeedsInit) {
            for (int i = 0; i < bufferSize; i++) buffer[i] = 0; 
            nvIv.writeBytes(0, buffer, bufferSize);
          }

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

    if (settings.state == PEC_NONE) { rate = 0.0F; return; }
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
      }
    } else
    // and once the PEC data is all stored, indicate that it's valid and start using it
    if (settings.state == PEC_RECORD && wormRotationElapsedSeconds >= wormRotationSeconds) {
      VLF("MSG: Mount, PEC recording complete switched to playing");
      settings.state = PEC_PLAY;
      settings.recorded = true;
      cleanup();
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

    // accumulate guide steps for PEC
    if (guide.rateAxis1 != 0.0F) {
      if (accGuideStartTime != 0) accGuideAxis1 += stepsPerMicroSecond*(micros() - accGuideStartTime)*guide.rateAxis1;
      accGuideStartTime = micros();
      if (accGuideStartTime == 0) accGuideStartTime = 1;
    } else accGuideStartTime = 0;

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
      }

      if (settings.state == PEC_PLAY) {
        // play the next second's value, one second before it was recorded, an estimate of the latency between image acquisition and response
        // if sending values directly to OnStep from PECprep, etc. be sure to account for this
        // number of steps ahead or behind for this 1 second slot, up to +/-127
        int j = bufferIndex + 1; if (j == wormRotationSeconds) j = 0;
        int i = buffer[j];
        if (i >  stepsPerSiderealSecondI) i =  stepsPerSiderealSecondI;
        if (i < -stepsPerSiderealSecondI) i = -stepsPerSiderealSecondI;
        rate = i/stepsPerSiderealSecond;
      }

      // apply the new rate now, not at the mount's next once a second update
      if (rate != lastRate) mount.update();
    }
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

  // applies low pass filter to smooth noise in PEC data and linear regression
  void Pec::cleanup() {
    VLF("MSG: Mount, applying low pass filter to PEC data");
    int i,J1,J4,J9,J17;
    for (int scc = 3; scc < wormRotationSeconds + 3; scc++) {
      i = buffer[scc % wormRotationSeconds];

      J1 = lroundf(i*0.01F);
      J4 = lroundf(i*0.04F);
      J9 = lroundf(i*0.09F);
      J17 = lroundf(i*0.17F);
      // Wrap the leftmost tap before taking the remainder; scc starts at 3.
      int j = (scc - 4 + wormRotationSeconds) % wormRotationSeconds;
      buffer[j] = buffer[j] + J1;
      buffer[(scc - 3) % wormRotationSeconds] = (buffer[(scc - 3) % wormRotationSeconds]) + J4;
      buffer[(scc - 2) % wormRotationSeconds] = (buffer[(scc - 2) % wormRotationSeconds]) + J9;
      buffer[(scc - 1) % wormRotationSeconds] = (buffer[(scc - 1) % wormRotationSeconds]) + J17;
      buffer[(scc    ) % wormRotationSeconds] = (buffer[(scc    ) % wormRotationSeconds]) - (J17+J17+J9+J9+J4+J4+J1+J1);
      buffer[(scc + 1) % wormRotationSeconds] = (buffer[(scc + 1) % wormRotationSeconds]) + J17;
      buffer[(scc + 2) % wormRotationSeconds] = (buffer[(scc + 2) % wormRotationSeconds]) + J9;
      buffer[(scc + 3) % wormRotationSeconds] = (buffer[(scc + 3) % wormRotationSeconds]) + J4;
      buffer[(scc + 4) % wormRotationSeconds] = (buffer[(scc + 4) % wormRotationSeconds]) + J1;
    }

    // linear regression
    VLF("MSG: Mount, applying linear regression to PEC data");
    // the number of steps added should equal the number of steps subtracted (from the cycle)
    // first, determine how far we've moved ahead or backward in steps
    long stepsSum = 0; for (int scc = 0; scc < wormRotationSeconds; scc++) stepsSum += buffer[scc];

    // this is the correction coefficient for a given location in the sequence
    float Ccf = (float)stepsSum/wormRotationSeconds;

    // now, apply the correction to the sequence to make the PEC adjustments null out
    // this process was simulated in a spreadsheet and the roundoff error might leave us at +/- a step which is tacked on at the beginning
    long lp2 = 0; stepsSum = 0; 
    for (int scc = 0; scc < wormRotationSeconds; scc++) {
      // the correction, "now"
      long lp1 = lroundf(-scc*Ccf);
      
      // if the correction increases or decreases then add or subtract that many steps
      buffer[scc] = buffer[scc] + (lp1 - lp2);

      // sum the values for a final adjustment, if necessary
      stepsSum += buffer[scc];
      lp2 = lp1;
    }
    buffer[0] -= stepsSum;

    // a reality check, make sure the buffer data looks good, if not forget it
    if (stepsSum < -2 || stepsSum > 2) {
      DF("ERR: Pec::cleanup(), linear regression residual "); D(stepsSum);
      if (stepsSum > 2) { DLF(" > threshold of 2"); } else { DLF(" < threshold of -2"); }
      settings.recorded = false;
      settings.state = PEC_NONE;
    }
  }

#endif

  Pec pec;

#endif
