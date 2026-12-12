#pragma once
#include <vector>
#include "gridpulse/core/Types.h"
namespace gp {
constexpr double kInf = 1e300;

struct PathTree {
    std::vector<double> dist;          // per node, kInf if unreachable
    std::vector<LineId> parentLine;    // line used to reach the node
    std::vector<NodeId> parentNode;
};
// Dijkstra over live lines that still have residual capacity > 0 and online nodes.
// Does not route THROUGH load nodes (a load is only an endpoint). O((V+E) log V).
PathTree shortestPathTree(const GridModel& m, const GridState& s, const std::vector<double>& residualMW, NodeId start);
// Lines on the path start -> target (empty if unreachable).
std::vector<LineId> pathLines(const PathTree& t, NodeId target);
}
