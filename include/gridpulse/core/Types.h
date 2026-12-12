#pragma once
#include <vector>
// Shared data types used by every module.
#include <string>
#include "gridpulse/core/Vec.h"

namespace gp {

using NodeId  = int;     // index into GridModel::nodes
using LineId  = int;     // index into GridModel::lines
using Minutes = int;     // simulation time
constexpr int kNoId = -1;

enum class NodeType     { Generator, Substation, Load, Battery };
enum class LineKind     { Transmission, Feeder, Transformer, Tie };
enum class LoadCategory { Hospital, Emergency, Water, Telecom, University, Industry, Commercial, Residential };
enum class LoadState    { Powered, Partial, Disconnected };
enum class LineState    { Up, Overloaded, Down };
enum class BatteryMode  { Idle, Charging, Discharging, Empty };
enum class EventType    { LineFail, LineRepair, GenFail, GenRepair, BatteryFail, BatteryRepair,
                          NodeFail, NodeRepair, DemandChange, MaintStart, MaintEnd,
                          Tick, ReconnectAttempt, SensorLoss };

// ---------------- STATIC DATA (loaded from the .grid file, never changed in a run) ----------------
struct Node {
    NodeId id = kNoId;
    NodeType type = NodeType::Substation;
    std::string name;
    double x = 0, y = 0;                       // GUI layout position
    // Generator
    double capacityMW = 0;
    double fuelMWh = 0;                        // 0 = unlimited
    bool   backup = false;                     // backup (e.g. hospital diesel) generators are used after main ones
    // Load
    int    tier = 4;                           // 1 (life-safety) .. 4 (residential)
    LoadCategory category = LoadCategory::Residential;
    double essentialMW = 0, deferrableMW = 0;
    // Battery
    double batPowerMW = 0, batEnergyMWh = 0, initialSocMWh = 0, efficiency = 0.8;
};

struct Line {
    LineId id = kNoId;
    NodeId from = kNoId, to = kNoId;
    LineKind kind = LineKind::Feeder;
    double capacityMW = 0;                     // normal rating (allocator never exceeds it)
    double emergencyMW = 0;                    // protection trips the line above this
    double cost = 1.0;                         // Dijkstra weight (hops by default)
};

struct Event {
    Minutes   timeMin = 0;
    int       seq = 0;                         // tie-breaker -> deterministic order
    EventType type = EventType::Tick;
    int       targetId = kNoId;                // line id or node id depending on type
    double    value = 0;                       // e.g. demand multiplier
};
inline bool operator<(const Event& a, const Event& b) {
    if (a.timeMin != b.timeMin) return a.timeMin < b.timeMin;
    return a.seq < b.seq;
}

struct GridModel {
    std::string name = "unnamed";
    std::vector<Node> nodes;
    std::vector<Line> lines;
    std::vector<std::vector<LineId>> adj;                      // adj[nodeId] = incident line ids (adjacency list)
    std::vector<Event> script;                         // scheduled events from the file
    Minutes stepMin = 60;                      // periodic Tick interval
    Minutes horizonMin = 1440;                 // simulation length
    bool rationBattery = false;                // spread battery energy over the remaining horizon
};

// ---------------- DYNAMIC STATE (changes at every event). All vectors are indexed by NodeId / LineId ----------------
struct GridState {
    Minutes timeMin = 0;
    std::vector<char>       lineUp;                    // per line
    std::vector<double>     lineFlowMW;                // per line
    std::vector<LineState>  lineState;                 // per line
    std::vector<char>       nodeOnline;                // per node
    std::vector<double>     genOutputMW;               // per node (generators)
    std::vector<double>     genFuelMWh;                // per node (generators)
    std::vector<double>     batSocMWh;                 // per node (batteries)
    std::vector<double>     batFlowMW;                 // per node: +discharge, -charge
    std::vector<BatteryMode> batMode;                  // per node
    std::vector<double>     demandScale;               // per node (loads), 1.0 = normal
    std::vector<double>     restoreLimit;              // per node (loads): max share of demand allowed while being restored (1.0 = no limit)
    std::vector<double>     servedMW;                  // per node (loads)
    std::vector<LoadState>  loadState;                 // per node (loads)
    std::vector<int>        islandOf;                  // per node, -1 = not reached by any source
    double          unservedMWh = 0;
};

// ---------------- OUTPUTS (engine -> GUI / tests) ----------------
struct Kpi {
    double generationMW = 0, demandMW = 0, servedMW = 0, availabilityPct = 100, unservedMWh = 0;
    double reserveMW = 0, socPct = 0, batteryHoursLeft = -1;       // -1 = not discharging
    double criticalCoveragePct = 100;                              // Tier 1 + Tier 2 essential demand covered
    int activeFaults = 0, overloadWarnings = 0;
};

struct LogEntry { Minutes timeMin = 0; std::string text; };

struct Snapshot {
    GridState state;
    Kpi kpi;
    std::vector<LogEntry> newLogs;
};

}  // namespace gp
