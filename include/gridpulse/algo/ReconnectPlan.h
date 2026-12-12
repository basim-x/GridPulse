#pragma once
#include <vector>
#include "gridpulse/core/Types.h"
namespace gp {
// Kruskal's minimum spanning tree + Union-Find used as a REPAIR PLANNER:
// first union every part already joined by live lines, then walk the DOWN lines from cheapest to most expensive
// (ties: higher capacity first) and keep each line that joins two different parts.
// Result = the cheapest set of lines to repair/close so the grid is in one piece again, in repair order.
std::vector<LineId> planReconnection(const GridModel& m, const GridState& s);

// Number of separate parts (connected components) among the ONLINE nodes, using live lines only.
int countComponents(const GridModel& m, const GridState& s);
}
