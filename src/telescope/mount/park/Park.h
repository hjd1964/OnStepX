//--------------------------------------------------------------------------------------------------
// telescope mount control
#pragma once

#include "../../../Common.h"

#if defined(MOUNT_PRESENT)

#include "../../Telescope.h"
#include "../coordinates/Transform.h"

#pragma pack(1)
typedef struct ParkPosition {
  float h;
  float d;
  PierSide pierSide;
} ParkPosition;

#define ParkSettingsSize 15
typedef struct ParkSettings {
  ParkPosition position;
  bool         saved;
  ParkState    state;
  long         wormSensePositionSteps; // worm position from the PEC index at park, plus one; 0 if not known
} ParkSettings;

// Saved separately so existing PARK_SETTINGS records and the configured destination stay intact.
typedef struct ParkAxisPosition {
  long axis1Steps;
  long axis2Steps;
  double axis1StepsPerMeasure;
  double axis2StepsPerMeasure;
} ParkAxisPosition;
#pragma pack()

class Park {
  public:
    void init();

    bool command(char *reply, char *command, char *parameter, bool *suppressFrame, bool *numericReply, CommandError *commandError);

    // sets a park position
    CommandError set(bool ignoreTrust = false);

    // move the mount to the park position
    CommandError request();

    // clear park state on abort
    void requestAborted();

    // once parked save the park state
    void requestDone();

    // returns a parked telescope to operation
    CommandError restore(bool withTrackingOn);

    // resets park state, clears any errors but does not erase the park position
    void reset();

    // check input pin to initiate park operation
    void signal();

    ParkState state = PS_UNPARKED;

    ParkSettings settings = {{0, 0, PIER_SIDE_NONE}, false, PS_UNPARKED, 0};

  private:
    // Keep servo power and feedback active throughout parking and while parked.
    void holdServos(bool hold);
    bool servosHeldForPark = false;

    // A servo disabled after parking needs startup initialization before unpark.
    bool unparkRequiresRestart();
    bool unparkRestartRequired = false;

    // Fold backlash into the pulse count during parking without changing coordinates.
    void backlashEnable(bool enable);
    bool backlashDisabled = false;

    uint8_t parkSenseHandle = 0;
    uint8_t parkSignalHandle = 0;
    bool wasTracking = false;
    
    uint32_t nvKey;
    uint32_t nvKeyAxisPosition;
};

extern Park park;

#endif
