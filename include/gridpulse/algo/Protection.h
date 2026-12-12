#pragma once
#include "gridpulse/core/Types.h"
#include "gridpulse/core/Policy.h"
#include "gridpulse/sim/Logger.h"
namespace gp {
// Trips every line whose flow exceeds its emergency rating. Returns true if anything tripped
// (the simulator then re-runs allocation: that is the cascade loop).
bool applyProtection(const GridModel& m, GridState& s, const Policy& p, Logger& log);
}
