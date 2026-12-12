#include "TestHelper.h"
#include "gridpulse/sim/Simulator.h"
#include "gridpulse/sim/Kpi.h"

using namespace std;
using namespace gp;
int main() {
    string err;
    {   // Case 1: all served, 50 MW generated
        Simulator sim;
        CHECK(sim.loadConfig(dataFile("case1_normal.grid"), err));
        const Kpi& k = sim.kpi();
        CHECK_NEAR(k.demandMW, 50, 1e-6);
        CHECK_NEAR(k.availabilityPct, 100, 1e-6);
        CHECK_NEAR(k.generationMW, 50, 1e-6);
        CHECK_NEAR(sim.state().batFlowMW[11], 0, 1e-9);
        CHECK_NEAR(sim.state().genOutputMW[12], 0, 1e-9);
    }
    {   // Case 2: transformer HV1-LV1 out -> everything still served through HV2
        Simulator sim;
        CHECK(sim.loadConfig(dataFile("case2_feeder_outage.grid"), err));
        sim.runUntil(70);
        CHECK(!sim.state().lineUp[3]);
        CHECK_NEAR(sim.kpi().availabilityPct, 100, 1e-6);
        CHECK_NEAR(sim.state().servedMW[6], 10, 1e-6);
        CHECK_NEAR(sim.state().servedMW[7], 15, 1e-6);
        CHECK(sim.state().lineFlowMW[5] > 20);
        sim.runUntil(300);
        CHECK(sim.state().lineUp[3]);
    }
    {   // Case 4: fairness inside Tier 2
        Simulator sim;
        CHECK(sim.loadConfig(dataFile("case4_fairness.grid"), err));
        const GridState& s = sim.state();
        CHECK_NEAR(s.servedMW[2], 6, 1e-6);
        CHECK_NEAR(s.servedMW[3], 6, 1e-6);
        CHECK_NEAR(s.servedMW[4], 4, 1e-6);
        CHECK_NEAR(s.servedMW[5], 4, 1e-6);
        CHECK_NEAR(tierCoveragePct(sim.model(), s, 1), 100, 1e-6);
        CHECK_NEAR(tierCoveragePct(sim.model(), s, 2), 50, 1e-6);
        // total served never exceeds the supply
        CHECK(sim.kpi().servedMW <= 20.0 + 1e-6);
    }
    TEST_END();
}
