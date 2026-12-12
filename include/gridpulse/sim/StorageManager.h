#pragma once
#include <vector>
#include <string>
#include "gridpulse/core/Types.h"
#include "gridpulse/core/Policy.h"
namespace gp {
// After allocation: charge batteries from spare generation in the same island.
// (Simplification: ignores line capacity for charging flows.)
void planCharging(const GridModel& m, GridState& s, const Policy& p);
// Integrate energy over dtMin using the CURRENT allocation: generator fuel, battery SOC.
// Appends human-readable notes (e.g. "Battery1 empty") to `notes`.
void advanceEnergy(const GridModel& m, GridState& s, Minutes dtMin, std::vector<std::string>& notes);
}
