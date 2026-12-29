//--------------------------------------------------------------------------------------------------
// telescope mount control
#pragma once

#include "../../../Common.h"

#if defined(MOUNT_PRESENT)

#include "../../../libApp/commands/ProcessCmds.h"
#include "../coordinates/Transform.h"

enum MeridianFlip: uint8_t         {MF_NEVER, MF_ALWAYS};
enum MeridianFlipHomeMode: uint8_t {MFHM_OFF, MFHM_VISIT, MFHM_PAUSE};
enum GotoState: uint8_t            {GS_NONE, GS_GOTO};
enum GotoStage: uint8_t            {GG_NONE, GG_ABORT, GG_READY_ABORT, GG_WAYPOINT_ROUTE, GG_WAYPOINT_HOME, GG_WAYPOINT_AVOID, GG_NEAR_DESTINATION_START, GG_NEAR_DESTINATION_WAIT, GG_NEAR_DESTINATION, GG_DESTINATION};
enum GotoType: uint8_t             {GT_NONE, GT_HOME, GT_PARK};
enum PierSideSelect: uint8_t       {PSS_NONE, PSS_EAST, PSS_WEST, PSS_BEST, PSS_AUTO, PSS_EAST_ONLY, PSS_WEST_ONLY, PSS_SAME_ONLY};

enum class TargetFrame: uint8_t {
  NativeSky,    // client-facing sky coordinates; convert refraction as configured
  ObservedSky,  // refraction handled; angles in mount-type coordinates, model still needed
  Mount         // mount-type angles, without a pointing-model correction
};

typedef struct MeridianFlipHome {
  bool paused;
  bool resume;
} MeridianFlipHome;

#pragma pack(1)
typedef struct GotoSettings {
  bool meridianFlipAuto;
  MeridianFlipHomeMode meridianFlipHomeMode;
  PierSideSelect preferredPierSide;
  float usPerStepCurrent;
} GotoSettings;
#pragma pack()

constexpr MeridianFlipHomeMode meridianFlipHomeModeDefault =
  MFLIP_HOME_DEFAULT == OFF ? MFHM_OFF : MFLIP_HOME_DEFAULT == VISIT ? MFHM_VISIT : MFHM_PAUSE;

typedef struct AlignState {
  uint8_t currentStar;
  uint8_t lastStar;
} AlignState;

class Goto {
  public:
    void init();

    bool command(char *reply, char *command, char *parameter, bool *suppressFrame, bool *numericReply, CommandError *commandError);

    // goto to equatorial target position (Native coordinate system) using the defaut preferredPierSide
    CommandError request();

    // goto a position in the specified coordinate frame
    CommandError request(Coordinate coords, PierSideSelect pierSideSelect, TargetFrame frame = TargetFrame::NativeSky);

    // sync to equatorial target position (Native coordinate system) using the default preferredPierSide
    CommandError requestSync();

    // sync to a position in the specified coordinate frame
    CommandError requestSync(Coordinate coords, PierSideSelect pierSideSelect, TargetFrame frame = TargetFrame::NativeSky);

    // get target equatorial position (Native coordinate system)
    inline Coordinate getGotoTarget() { return gotoTarget; }

    // set target equatorial position (Native coordinate system)
    inline void setGotoTarget(Coordinate *coords) { gotoTarget = *coords; }

    // validate an observed-sky or mount target and determine its pier side
    CommandError setTarget(Coordinate *coords, PierSideSelect pierSideSelect, bool isGoto = true, TargetFrame frame = TargetFrame::ObservedSky, Coordinate *previewTarget = nullptr);

    // abort any presently active goto
    void abort();

    // preserve the live target's clock reference when sidereal time is rebased by whole turns
    void rebaseSiderealTime(double radians);

    // general status checks ahead of sync or goto
    CommandError validate(bool preview = false);

    // add an align star (at the current position relative to target)
    CommandError alignAddStar(bool sync = false);

    // reset the alignment model
    void alignReset();

    // cancel an unfinished alignment without changing the current model
    void alignCancel();

    // Complete an alignment waiting for its prerequisite home.
    void alignHomeDone(bool success);
    void alignCancelPending() { pendingAlignmentStars = 0; }

    // check if an align is in progress
    inline bool alignActive() { return alignState.lastStar > 0 && alignState.currentStar <= alignState.lastStar; }

    // check if an align is done
    inline bool alignDone() { return alignState.lastStar > 0 && alignState.currentStar > alignState.lastStar; }

    // returns true if the pause at home mode is selected
    inline bool isHomePauseEnabled() { return settings.meridianFlipHomeMode == MFHM_PAUSE; }

    // returns the meridian flip home behavior
    inline MeridianFlipHomeMode getHomeMode() { return settings.meridianFlipHomeMode; }

    // returns true if paused at the home position, waiting to continue, during a goto
    inline bool isHomePaused() { return meridianFlipHome.paused; }

    // if paused at the home position, continue the goto
    inline void homeContinue() { meridianFlipHome.resume = true; }

    // returns true if the automatic meridian flip feature is enabled
    inline bool isAutoFlipEnabled() { return settings.meridianFlipAuto && transform.isEquatorial() && transform.meridianFlips; }

    // return selected slew rate
    inline float getRadsPerSecond() { return radsPerSecondCurrent; }

    // monitor goto
    void poll();

    // for determining goto state
    GotoState state = GS_NONE;
    GotoStage stage = GG_NONE;

    // current goto rate in radians per second
    float rate;

    // flag to start tracking if this is the first goto
    bool firstGoto = true;

    // flag to indicate that encoders are present
    bool encodersPresent = false;

    #if GOTO_FEATURE == ON && GOTO_PLANNER == ON
    // true if background planning refused an initial or later segment, until the next goto
    inline bool isRouteRefused() { return routeRefused; }
    #endif

  private:

    #if GOTO_FEATURE == ON
    // set any additional destinations required for a goto
    void waypoint(Coordinate *current);

    // start slews with approach correction and parking/homing support
    CommandError startAutoSlew();

    // start the next segment of a goto in progress, false (and the goto aborted) if it fails to start
    bool startSegment();

    #if GOTO_PLANNER == ON
    // plan in the background, then start the segment on a normal-priority monitor pass
    void queuePlan(bool initial = false);

    // ask the planning engine for a route to the destination, the first waypoint becomes the destination
    CommandError planSegment();

    // the position a segment to this destination aims at: the approach point (GOTO_OFFSET) while tracking to the target
    Coordinate aimPoint(Coordinate destination, GotoStage stage);

    // refuse a goto whose target isn't clear of the goto zones, before it moves; an approach point or approach leg
    // that isn't clear of every zone and limit is dropped, the goto then goes to the target without it
    CommandError checkApproach();
    #endif
    #endif

    // update acceleration rates for goto and guiding
    void updateAccelerationRates();

    // estimate average microseconds per step lower limit
    float usPerStepLowerLimit();

    // get least distance between coordinates
    inline double dist(double a, double b) { if (a > b) return a - b; else return b - a; }

    // requested goto/sync destination Native coordinate (eq or hor)
    Coordinate gotoTarget = {0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, PIER_SIDE_NONE};
    // goto starts from this Mount coordinate (eq or hor)
    Coordinate start;
    // goto next destination Mount coordinate (eq or hor)
    Coordinate destination;
    // goto final destination Mount coordinate (eq or hor)
    Coordinate target = {0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, PIER_SIDE_NONE};
    // last align (goto) target Mount coordinate (eq or hor)
    Coordinate lastAlignTarget = {0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, PIER_SIDE_NONE};
    GotoState  stateAbort           = GS_NONE;
    GotoState  stateLast            = GS_NONE;
    uint8_t    taskHandle           = 0;
    int        nearDestinationRefineStages;
    unsigned long nearTargetTimeout = 0;
    unsigned long nearTargetTimeoutAxis1 = 0;
    unsigned long nearTargetTimeoutAxis2 = 0;
    unsigned long nearDestinationTimeout = 0;

    MeridianFlipHome meridianFlipHome = {false, false};

    AlignState alignState = {0, 0};
    uint8_t pendingAlignmentStars = 0;

    float      usPerStepBase        = 128.0F;
    float      radsPerSecondCurrent;

    double slewDestinationDistHA = 0.0;
    double slewDestinationDistDec = 0.0;

    #if GOTO_FEATURE == ON && GOTO_PLANNER == ON
    // the stage and destination a planned route ends at
    GotoStage  routeStage           = GG_NONE;
    Coordinate routeDestination;
    bool       routeRefused         = false;
    bool       planPending          = false;
    bool       slewPending          = false;
    bool       initialPlan          = false;
    #endif

    GotoSettings settings = {MFLIP_AUTOMATIC_DEFAULT == ON, meridianFlipHomeModeDefault, (PierSideSelect)PIER_SIDE_PREFERRED_DEFAULT, 1000001.0F};

    uint32_t nvKey;
};

extern Goto goTo;

#endif
