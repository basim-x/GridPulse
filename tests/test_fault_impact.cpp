#include "TestHelper.h"
#include "gridpulse/algo/FaultImpact.h"
#include "gridpulse/algo/ReconnectPlan.h"
#include "gridpulse/core/Grid.h"
#include "gridpulse/io/ConfigLoader.h"
#include "gridpulse/sim/Simulator.h"

using namespace std;
using namespace gp;

static bool contains(const vector<NodeId>& v, NodeId n) { for (NodeId x : v) if (x == n) return true; return false; }

int main() {
    GridModel m; string err;
    CHECK(loadGrid(dataFile("case1_normal.grid"), m, err));
    GridState s = makeInitialState(m);

    // DFS impact analysis
    vector<NodeId> cut = nodesCutOffBy(m, s, 7);
    CHECK(cut.size() == 1 && contains(cut, 7));
    CHECK(nodesCutOffBy(m, s, 3).empty());
    CHECK(nodesCutOffBy(m, s, 6).empty());
    vector<char> reach = reachableFromSources(m, s);
    for (char c : reach) CHECK(c == 1);

    // Kruskal repair planner
    CHECK(countComponents(m, s) == 1);
    s.lineUp[7] = 0;
    CHECK(countComponents(m, s) == 2);
    vector<LineId> plan = planReconnection(m, s);
    CHECK(plan.size() == 1 && plan[0] == 7);
    s.lineUp[3] = 0; s.lineUp[5] = 0; s.lineUp[11] = 0;
    plan = planReconnection(m, s);
    CHECK((int)plan.size() == countComponents(m, s) - 1);

    // integration
    Simulator sim;
    CHECK(sim.loadConfig(dataFile("case1_normal.grid"), err));
    Event e; e.type = EventType::LineFail; e.targetId = 7;
    Snapshot snap = sim.applyNow(e);
    bool impact = false, repair = false;
    for (const LogEntry& l : snap.newLogs) {
        if (l.text.find("Industry") != string::npos && l.text.find("no alternative path") != string::npos) impact = true;
        if (l.text.find("Repair order") != string::npos) repair = true;
    }
    CHECK(impact); CHECK(repair);
    CHECK(sim.history().size() == 1 && sim.history().faultCount() == 1);
    e.type = EventType::LineRepair;
    sim.applyNow(e);
    CHECK(sim.history().size() == 2 && sim.history().faultCount() == 1);
    TEST_END();
}
