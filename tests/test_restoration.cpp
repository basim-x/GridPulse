#include "TestHelper.h"
#include "gridpulse/sim/Restoration.h"
#include "gridpulse/sim/Simulator.h"

using namespace std;
using namespace gp;

static Event ev(EventType t, int target) { Event e; e.type = t; e.targetId = target; return e; }

int main() {
    string err;
    {   // Stage 1 / stage 2 for a Tier-3 load: Industry is cut off, then its line is repaired
        Simulator sim;
        CHECK(sim.loadConfig(dataFile("case1_normal.grid"), err));
        sim.applyNow(ev(EventType::LineFail, 7));                       // LV1-Industry
        CHECK_NEAR(sim.state().servedMW[7], 0, 1e-9);
        sim.applyNow(ev(EventType::LineRepair, 7));
        CHECK_NEAR(sim.state().servedMW[7], 7.5, 1e-6);                 // stage 1: 50% of 15 MW
        CHECK(sim.state().loadState[7] == LoadState::Partial);
        CHECK(restorationInProgress(sim.state()));
        sim.runUntil(60);                                               // next tick -> stage 2
        CHECK_NEAR(sim.state().servedMW[7], 15, 1e-6);
        CHECK(sim.state().loadState[7] == LoadState::Powered);
        CHECK(!restorationInProgress(sim.state()));
    }
    {   // Tier 1 is never out
        Simulator sim;
        CHECK(sim.loadConfig(dataFile("case1_normal.grid"), err));
        sim.applyNow(ev(EventType::LineFail, 6));                       // LV1-Hospital
        CHECK_NEAR(sim.state().servedMW[6], 5, 1e-6);
        sim.applyNow(ev(EventType::LineRepair, 6));
        CHECK_NEAR(sim.state().servedMW[6], 10, 1e-6);
        CHECK(!restorationInProgress(sim.state()));
    }
    {   // Case 3:
        Simulator sim;
        CHECK(sim.loadConfig(dataFile("case3_48h_outage.grid"), err));
        sim.runUntil(2640);
        double before = sim.kpi().availabilityPct;
        CHECK(before < 30);
        sim.runUntil(2700);                                             // repairs processed: stage 1
        double stage1 = sim.kpi().availabilityPct;
        CHECK(stage1 > before + 10 && stage1 < 99.0);
        sim.runUntil(2760);                                             // tick: stage 2
        CHECK_NEAR(sim.kpi().availabilityPct, 100, 1e-6);
    }
    TEST_END();
}
