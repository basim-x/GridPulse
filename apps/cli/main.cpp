#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include "gridpulse/core/Grid.h"
#include "gridpulse/core/Names.h"
#include "gridpulse/sim/Logger.h"
#include "gridpulse/sim/N1Checker.h"
#include "gridpulse/sim/Simulator.h"

using namespace std;

using namespace gp;

static void printLoads(const Simulator& sim) {
    const GridModel& m = sim.model(); const GridState& s = sim.state();
    printf("\n%-14s %-5s %-9s %-9s %-13s\n", "Load", "Tier", "Served MW", "Demand MW", "State");
    for (const Node& n : m.nodes)
        if (n.type == NodeType::Load)
            printf("%-14s %-5d %-9.2f %-9.2f %-13s\n", n.name.c_str(), n.tier, s.servedMW[n.id],
                        loadDemandMW(n, s.demandScale[n.id]), toString(s.loadState[n.id]));
}

int main(int argc, char** argv) {
    if (argc < 2) { printf("usage: %s <file.grid> [--until MIN] [--n1] [--quiet]\n", argv[0]); return 2; }
    int until = -1; bool n1 = false, quiet = false;
    for (int i = 2; i < argc; ++i) {
        if (!strcmp(argv[i], "--until") && i + 1 < argc) until = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--n1")) n1 = true;
        else if (!strcmp(argv[i], "--quiet")) quiet = true;
    }
    Simulator sim;
    string err;
    if (!sim.loadConfig(argv[1], err)) { fprintf(stderr, "ERROR: %s\n", err.c_str()); return 1; }
    const Minutes end = until >= 0 ? until : sim.model().horizonMin;

    for (const LogEntry& l : sim.snapshot().newLogs) printf("[%s] %s\n", Logger::formatTime(l.timeMin).c_str(), l.text.c_str());
    while (sim.hasMoreEvents()) {
        Snapshot snap = sim.step();
        if (sim.state().timeMin > end) break;
        for (const LogEntry& l : snap.newLogs) printf("[%s] %s\n", Logger::formatTime(l.timeMin).c_str(), l.text.c_str());
        if (!quiet) {
            const Kpi& k = snap.kpi;
            printf("      gen %.1f MW | demand %.1f | served %.1f | avail %.0f%% | SOC %.0f%% | unserved %.1f MWh\n",
                        k.generationMW, k.demandMW, k.servedMW, k.availabilityPct, k.socPct, k.unservedMWh);
        }
    }
    printLoads(sim);
    printf("\nEvent history (%zu events, %d faults):\n", sim.history().size(), sim.history().faultCount());
    for (const HistoryEntry& h : sim.history().entries())
        printf("  [%s] %s\n", Logger::formatTime(h.timeMin).c_str(), h.text.c_str());
    if (n1) {
        printf("\nN-1 analysis (state at the end of the run):\n%-34s %-8s %-8s %-8s %s\n", "Element removed", "Tier1%", "Tier2%", "Avail%", "Result");
        for (const N1Row& r : runN1(sim.model(), sim.state(), sim.policy()))
            printf("%-34s %-8.0f %-8.0f %-8.0f %s\n", r.element.c_str(), r.tier1Pct, r.tier2Pct, r.availabilityPct, r.passes ? "PASS" : "FAIL");
    }
    return 0;
}
