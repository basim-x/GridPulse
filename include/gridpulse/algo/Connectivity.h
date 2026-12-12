#pragma once
#include <vector>
#include "gridpulse/core/Types.h"
namespace gp {
// BFS from every live source (online generator with fuel, online battery with charge).
// Returns island id per node; -1 = no source can reach it (dead island). O(V+E).
std::vector<int> computeIslands(const GridModel& m, const GridState& s);
int countIslands(const std::vector<int>& islandOf);
}

