#pragma once
#include "gridpulse/core/Types.h"
#include "gridpulse/core/Policy.h"
namespace gp {
// Capacity-aware, priority-based, fair load allocation.
// Fills: islandOf, servedMW, loadState, lineFlowMW, lineState, genOutputMW, batFlowMW, batMode.
// Pure function of (model, state, policy) -> easy to unit test and to reuse in the N-1 checker.
void allocate(const GridModel& m, GridState& s, const Policy& p);
}
