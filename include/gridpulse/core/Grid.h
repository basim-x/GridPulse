#pragma once
#include <string>
#include "gridpulse/core/Types.h"
namespace gp {
void      buildAdjacency(GridModel& m);                       // fills m.adj from m.lines
GridState makeInitialState(const GridModel& m);               // everything healthy, batteries at initial SOC
inline NodeId otherEnd(const Line& l, NodeId u) { return l.from == u ? l.to : l.from; }
inline double loadDemandMW(const Node& n, double scale) { return (n.essentialMW + n.deferrableMW) * scale; }
std::string lineLabel(const GridModel& m, LineId l);          // "HV1-LV1"
}
