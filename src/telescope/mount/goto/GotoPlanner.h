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
    // from holds the axis frame and a pier side only, near the pole compare positions as instrument coordinates
    // not by pier side, the axis1 target of to is its instrument coordinate plus to->a1Correction
    // stage is the goto stage the destination belongs to, returns CE_NONE or the error the goto is refused with
    virtual CommandError plan(Coordinate *from, Coordinate *to, GotoStage stage) = 0;

    // check a goto's final position before it starts, so a goto that can't end there is refused before it moves
    // returns CE_NONE or the error the goto is refused with
    virtual CommandError checkTarget(Coordinate *to) { UNUSED(to); return CE_NONE; }

    // check the straight leg between two positions planning doesn't route, the approach to the target
    // returns CE_NONE or the error the goto is refused with
    virtual CommandError checkLeg(Coordinate *from, Coordinate *to) { UNUSED(from); UNUSED(to); return CE_NONE; }

    // get the next waypoint of the planned route (Mount coordinates), false when there are none left
    virtual bool nextWaypoint(Coordinate *waypoint) = 0;
};

extern GotoPlanner& gotoPlanner;

#endif
