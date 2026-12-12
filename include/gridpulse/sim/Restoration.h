#pragma once
#include "gridpulse/core/Types.h"
namespace gp {
// Safe-to-close check for a repaired line: it is down and both of its end nodes are online.
bool attemptReconnect(const GridModel& m, const GridState& s, LineId l);

// Two-stage restoration (avoids switching everything back on at once).
// Stage 1, right after a repair: Tier 2-4 loads that were not fully served are capped at what they had
// plus half of what was missing. Tier 1 loads come back in full at once.
// Stage 2, on the next tick: a cap is lifted once the load really received its stage-1 share.
// Returns the number of loads capped (stage 1) / lifted (stage 2).
int beginRestoration(const GridModel& m, GridState& s);
int finishRestoration(const GridModel& m, GridState& s);
bool restorationInProgress(const GridState& s);    // true while at least one load is still capped
}
