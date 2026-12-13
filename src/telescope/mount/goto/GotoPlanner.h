//--------------------------------------------------------------------------------------------------
// telescope mount control, goto planning engine interface
#pragma once

#include "../../../Common.h"

#if defined(MOUNT_PRESENT) && GOTO_FEATURE == ON && GOTO_PLANNER == ON

#include "Goto.h"

class GotoPlanner {
  public:
    // prepare the engine at startup, after the site, limits and axes
    virtual void init() {}

    // plan the goto segment from the current position to its destination (Mount coordinates)
    // runs at background priority; yielding can service commands, including an abort
    // from holds the axis frame and a pier side only, near the pole compare positions as instrument coordinates
    // not by pier side, the axis1 target of to is its instrument coordinate plus to->a1Correction
    // stage is the goto stage the destination belongs to, returns CE_NONE or the error the goto is refused with
    virtual CommandError plan(Coordinate *from, Coordinate *to, GotoStage stage) = 0;

    // check a goto's final position before it starts, so a goto that can't end there is refused before it moves
    // allLimits also checks the horizon, meridian and axis limits, not only the zones planning avoids
    // returns CE_NONE or the error the goto is refused with
    virtual CommandError checkTarget(Coordinate *to, bool allLimits) { UNUSED(to); UNUSED(allLimits); return CE_NONE; }

    // check the straight leg between two positions planning doesn't route, the approach to the target
    // allLimits also keeps the leg clear of the horizon, meridian and axis limits
    // returns CE_NONE or the error the goto is refused with
    virtual CommandError checkLeg(Coordinate *from, Coordinate *to, bool allLimits) { UNUSED(from); UNUSED(to); UNUSED(allLimits); return CE_NONE; }

    // get the next waypoint of the planned route (Mount coordinates), false when there are none left
    virtual bool nextWaypoint(Coordinate *waypoint) = 0;
};

extern GotoPlanner& gotoPlanner;

#endif
