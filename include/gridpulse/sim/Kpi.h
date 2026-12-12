#pragma once
#include "gridpulse/core/Types.h"
namespace gp {
Kpi computeKpi(const GridModel& m, const GridState& s);
// % of the essential demand of loads in `tier` that is covered (100 if there is no such load).
double tierCoveragePct(const GridModel& m, const GridState& s, int tier);
}
