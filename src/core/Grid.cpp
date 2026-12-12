#include "gridpulse/core/Grid.h"

using namespace std;

namespace gp {

void buildAdjacency(GridModel& m) {
    m.adj.assign(m.nodes.size(), vector<LineId>());
    for (const Line& l : m.lines) {
        m.adj[l.from].push_back(l.id);
        m.adj[l.to].push_back(l.id);
    }
}

GridState makeInitialState(const GridModel& m) {
    const size_t N = m.nodes.size(), L = m.lines.size();
    GridState s;
    s.timeMin = 0;
    s.lineUp.assign(L, 1);
    s.lineFlowMW.assign(L, 0.0);
    s.lineState.assign(L, LineState::Up);
    s.nodeOnline.assign(N, 1);
    s.genOutputMW.assign(N, 0.0);
    s.genFuelMWh.assign(N, 0.0);
    s.batSocMWh.assign(N, 0.0);
    s.batFlowMW.assign(N, 0.0);
    s.batMode.assign(N, BatteryMode::Idle);
    s.demandScale.assign(N, 1.0);
    s.restoreLimit.assign(N, 1.0);
    s.servedMW.assign(N, 0.0);
    s.loadState.assign(N, LoadState::Powered);
    s.islandOf.assign(N, -1);
    for (size_t i = 0; i < N; ++i) {
        const Node& n = m.nodes[i];
        if (n.type == NodeType::Generator) s.genFuelMWh[i] = n.fuelMWh > 0 ? n.fuelMWh : 1e12;   // 0 = unlimited
        if (n.type == NodeType::Battery)   s.batSocMWh[i] = n.initialSocMWh;
    }
    return s;
}

string lineLabel(const GridModel& m, LineId l) {
    const Line& ln = m.lines[l];
    return m.nodes[ln.from].name + "-" + m.nodes[ln.to].name;
}

}  // namespace gp
