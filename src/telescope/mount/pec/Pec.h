//--------------------------------------------------------------------------------------------------
// telescope mount control
#pragma once

#include "../../../Common.h"

#ifdef MOUNT_PRESENT

#if PEC_BUFFER_SIZE_LIMIT == 0 || PEC_STEPS_PER_WORM_ROTATION == 0 
  #define AXIS1_PEC OFF
#else
  #define AXIS1_PEC ON
#endif

#include "../../../lib/nv/NvIvPartition.h"
#include "../Mount.h"

enum PecState: uint8_t {PEC_NONE, PEC_READY_PLAY, PEC_PLAY, PEC_READY_RECORD, PEC_RECORD};

#pragma pack(1)
#define PecSettingsSize 6
typedef struct PecSettings {
  bool recorded:1;
  PecState state;
  long wormRotationSteps;
} PecSettings;
#pragma pack()

class Pec {
  public:
    bool command(char *reply, char *command, char *parameter, bool *suppressFrame, bool *numericReply, CommandError *commandError);

    // tracking rate (in x) due to PEC playing
    float rate = 0.0F;

    #if AXIS1_PEC == ON
      void init();
      void poll();
      // save the current raw correction table and its recorded state
      bool saveData();

      // account for elapsed guiding before changing guide.rateAxis1, or closing a recording slot
      void accumulateGuideSteps();

      // worm position, in steps from the index plus one, or 0 if the index isn't known
      // for keeping the index across a reset of axis1's motor step count (park, unpark and home)
      long getWormPosition();
      // puts the index back so the worm is at this position, after the motor step count was reset
      void setWormPosition(long value);

      PecSettings settings = { false, PEC_NONE, PEC_STEPS_PER_WORM_ROTATION };
    #endif

  private:
    #if AXIS1_PEC == ON
      // disable PEC
      void disable();

      // smooth and remove drift for playback without modifying the raw table
      float getPlaybackSteps(long index);
    #endif
  
    double    stepsPerSiderealSecond    = 0.0L;
    int       stepsPerSiderealSecondI   = 0;
    double    stepsPerMicroSecond       = 0.0L;
    long      bufferSize                = 0;      // in bytes
    #if AXIS1_PEC == ON
      uint8_t  monitorHandle            = 0;
      uint8_t  senseHandle              = 0;

      bool     wormIndexState           = false;
      bool     wormIndexStateValid      = false;  // wormIndexState was read on the last poll, PEC wasn't paused
      bool     wormIndexSenseThisSecond = false;
      long     wormRotationSteps        = 0;      // step position in worm rotation sequence
      long     wormSenseSteps           = 0;      // step position

      bool     firstRecording           = false;
      uint32_t wormRotationStartTimeFs  = 0;      // start time of worm rotation sequence, in fracsecs or milliseconds
      long     wormRotationElapsedSeconds = 0;    // seconds counted since wormRotationStartTimeFs
      long     wormRotationSeconds      = 0;      // time for a worm rotation, in seconds
      unsigned long accGuideStartTime   = 0;
      bool     accGuideTimeValid        = false;  // micros() can legitimately be zero or wrap

      double   accGuideAxis1            = 0.0L;
      float    accBlendAxis1            = 0.0F;   // rounding left over from the weighted average, in steps
      float    playbackMean             = 0.0F;   // raw table's mean correction, in steps per second
      bool     playbackDirty            = true;   // recalculate the mean after recording or editing

      bool     bufferStart              = false;
      long     bufferIndex              = 0;      // index into the pec buffer
      long     lastBufferIndex          = 0;      // buffer index at the last once a second update
      int8_t*  buffer;                            // unsmoothed per-second corrections, also used for averaging and NV
    #endif

    IvPartition nvIv;
    uint32_t nvKey;
};

extern Pec pec;

#endif
