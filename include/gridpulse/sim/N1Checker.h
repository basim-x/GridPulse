#pragma once
#include <vector>
#include <string>
#include "gridpulse/core/Types.h"
#include "gridpulse/core/Policy.h"
namespace gp {
struct N1Row {
    std::string element;       // what was removed
    double tier1Pct = 0, tier2Pct = 0, availabilityPct = 0;
    bool passes = false;       // Tier-1 100% and Tier-2 >= policy.n1MinTier2Pct
};
// Removes each line / generator / battery / substation in turn, re-allocates, records coverage.
std::vector<N1Row> runN1(const GridModel& m, const GridState& base, const Policy& p);
}
