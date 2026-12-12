#pragma once
#include <vector>
#include "gridpulse/core/Types.h"
namespace gp {
// Iterative DFS with an explicit gp::Stack: marks every node a live source can reach
// (live line, online node, loads are endpoints). 1 = reachable.
std::vector<char> reachableFromSources(const GridModel& m, const GridState& s);

// "What is downstream of this fault?" Nodes that are powered NOW but would lose every
// supply path if line `l` went down. Empty = an alternative route exists. O(V+E).
std::vector<NodeId> nodesCutOffBy(const GridModel& m, const GridState& s, LineId l);
}
