#include "TestHelper.h"
#include "gridpulse/sim/N1Checker.h"
#include "gridpulse/sim/Simulator.h"

using namespace std;
using namespace gp;
int main() {
    string err;
    {   // Case 3: finite storage.
        Simulator sim;
        CHECK(sim.loadConfig(dataFile("case3_48h_outage.grid"), err));
        sim.runUntil(120);
        CHECK(sim.state().servedMW[6] >= 8 - 1e-6);
        CHECK(sim.kpi().availabilityPct < 50);
        CHECK(sim.state().batSocMWh[11] < 200);
        CHECK(sim.state().unservedMWh > 0);
        sim.runUntil(2000);
        CHECK(sim.state().servedMW[6] >= 8 - 1e-6);
        sim.runToEnd();
        CHECK_NEAR(sim.kpi().availabilityPct, 100, 1e-6);
    }
    {
        Simulator a, b;
        CHECK(a.loadConfig(dataFile("case3_48h_outage.grid"), err));
        CHECK(b.loadConfig(dataFile("case3_48h_outage.grid"), err));
        a.runToEnd(); b.runToEnd();
        CHECK_NEAR(a.state().unservedMWh, b.state().unservedMWh, 1e-9);
        CHECK(a.log().all().size() == b.log().all().size());
    }
    {   // N-1
        Simulator sim;
        CHECK(sim.loadConfig(dataFile("case1_normal.grid"), err));
        vector<N1Row> rows = runN1(sim.model(), sim.state(), sim.policy());
        CHECK(rows.size() > 10);
        for (const N1Row& r : rows) if (r.element == "Generator Gen1") CHECK(r.tier1Pct >= 99.99);
    }
    TEST_END();
}
