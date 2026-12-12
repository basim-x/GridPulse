#include "gridpulse/algo/Allocator.h"
#include "gridpulse/algo/Connectivity.h"
#include "gridpulse/algo/Routing.h"
#include "gridpulse/core/Grid.h"
#include <algorithm>

using namespace std;

namespace gp {

const double kEpsilon = 0.000000001;

// Main generators are used first, backup generators second, batteries last.
int sourcePriority(const Node& node) {
    if (node.type == NodeType::Battery) {
        return 2;
    }

    if (node.backup) {
        return 1;
    }

    return 0;
}

double sendPowerToLoad(const GridModel& model, GridState& state,
                       NodeId loadId, double requestedMW,
                       vector<double>& lineSpace,
                       vector<double>& sourcePower) {

    PathTree paths = shortestPathTree(model, state, lineSpace, loadId);

    int bestSource = kNoId;
    int bestPriority = 99;
    double bestDistance = kInf;

    // Choose a reachable source. Prefer main generators, then backup generators, then batteries.
    for (int n = 0; n < (int)model.nodes.size(); n++) {
        if (sourcePower[n] <= kEpsilon || paths.dist[n] >= kInf) {
            continue;
        }

        int priority = sourcePriority(model.nodes[n]);

        if (priority < bestPriority ||
            (priority == bestPriority && paths.dist[n] < bestDistance)) {
            bestSource = n;
            bestPriority = priority;
            bestDistance = paths.dist[n];
        }
    }

    if (bestSource == kNoId) {
        return 0.0;
    }

    vector<LineId> path = pathLines(paths, bestSource);
    if (path.empty()) {
        return 0.0;
    }

    // Find the maximum power this source can send through this path.
    double amount = min(requestedMW, sourcePower[bestSource]);

    for (int i = 0; i < (int)path.size(); i++) {
        int lineId = path[i];
        amount = min(amount, lineSpace[lineId]);
    }

    if (amount <= kEpsilon) {
        return 0.0;
    }

    // Reserve capacity on every line in the path.
    for (int i = 0; i < (int)path.size(); i++) {
        int lineId = path[i];
        lineSpace[lineId] -= amount;
        state.lineFlowMW[lineId] += amount;
    }

    // Reduce the source budget and record where the electricity came from.
    sourcePower[bestSource] -= amount;

    if (model.nodes[bestSource].type == NodeType::Generator) {
        state.genOutputMW[bestSource] += amount;
    } else {
        state.batFlowMW[bestSource] += amount;
    }

    return amount;
}

void allocate(const GridModel& model, GridState& state, const Policy& policy) {
    int nodeCount = (int)model.nodes.size();
    int lineCount = (int)model.lines.size();
    double stepHours = model.stepMin / 60.0;

    // First identify which live source can reach each node.
    state.islandOf = computeIslands(model, state);

    fill(state.servedMW.begin(), state.servedMW.end(), 0.0);
    fill(state.lineFlowMW.begin(), state.lineFlowMW.end(), 0.0);
    fill(state.genOutputMW.begin(), state.genOutputMW.end(), 0.0);
    fill(state.batFlowMW.begin(), state.batFlowMW.end(), 0.0);

    // lineSpace tells us how much unused capacity remains on each line.
    vector<double> lineSpace(lineCount, 0.0);
    for (int line = 0; line < lineCount; line++) {
        if (state.lineUp[line]) {
            lineSpace[line] = model.lines[line].capacityMW;
        }
    }

    // sourcePower is the amount of MW each generator or battery can still provide.
    vector<double> sourcePower(nodeCount, 0.0);
    double remainingHours = (model.horizonMin - state.timeMin) / 60.0;
    if (remainingHours < stepHours) {
        remainingHours = stepHours;
    }

    for (int n = 0; n < nodeCount; n++) {
        const Node& node = model.nodes[n];

        if (!state.nodeOnline[n]) {
            continue;
        }

        if (node.type == NodeType::Generator && state.genFuelMWh[n] > kEpsilon) {
            sourcePower[n] = node.capacityMW * policy.maxGenLoadFraction;
        }
        else if (node.type == NodeType::Battery && state.batSocMWh[n] > kEpsilon) {
            double hoursToUse = stepHours;

            // When rationing is enabled, spread the remaining battery energy over the outage.
            if (model.rationBattery) {
                hoursToUse = remainingHours;
            }

            double energyLimitedPower = state.batSocMWh[n] * node.efficiency / hoursToUse;
            sourcePower[n] = min(node.batPowerMW, energyLimitedPower);
        }
    }

    // Work out how much essential and deferrable demand each load can request.
    vector<double> essentialNeed(nodeCount, 0.0);
    vector<double> deferrableNeed(nodeCount, 0.0);

    for (int n = 0; n < nodeCount; n++) {
        const Node& node = model.nodes[n];

        if (node.type != NodeType::Load || !state.nodeOnline[n]) {
            continue;
        }

        double essential = node.essentialMW * state.demandScale[n];
        double deferrable = node.deferrableMW * state.demandScale[n];
        double allowedDemand = (essential + deferrable) * state.restoreLimit[n];

        essentialNeed[n] = min(essential, allowedDemand);
        deferrableNeed[n] = min(deferrable, max(0.0, allowedDemand - essentialNeed[n]));
    }

    // Two passes: essential demand first, then deferrable demand.
    for (int pass = 0; pass < 2; pass++) {
        vector<double> currentNeed(nodeCount, 0.0);

        for (int n = 0; n < nodeCount; n++) {
            if (pass == 0) {
                currentNeed[n] = essentialNeed[n];
            } else {
                currentNeed[n] = deferrableNeed[n];
            }
        }

        // Within each pass, serve Tier 1 before Tier 2, then Tier 3 and Tier 4.
        for (int tier = 1; tier <= 4; tier++) {
            vector<NodeId> loadsInTier;
            double largestNeed = 0.0;

            for (int n = 0; n < nodeCount; n++) {
                if (model.nodes[n].type == NodeType::Load &&
                    model.nodes[n].tier == tier && currentNeed[n] > kEpsilon) {
                    loadsInTier.push_back(n);
                    largestNeed = max(largestNeed, currentNeed[n]);
                }
            }

            if (loadsInTier.empty()) {
                continue;
            }

            vector<double> originalNeed = currentNeed;
            vector<char> blocked(nodeCount, 0);

            // Fair round-robin: each load gets a small amount before the next round begins.
            bool electricityWasDistributed = true;

            while (electricityWasDistributed) {
                electricityWasDistributed = false;

                for (int i = 0; i < (int)loadsInTier.size(); i++) {
                    NodeId loadId = loadsInTier[i];

                    if (blocked[loadId] || currentNeed[loadId] <= kEpsilon) {
                        continue;
                    }

                    double amountToRequest = policy.allocQuantumMW;

                    if (policy.fairness == Fairness::Proportional && largestNeed > 0) {
                        amountToRequest = policy.allocQuantumMW * originalNeed[loadId] / largestNeed;
                    }

                    amountToRequest = min(amountToRequest, currentNeed[loadId]);

                    double received = sendPowerToLoad(model, state, loadId,
                                                       amountToRequest, lineSpace, sourcePower);

                    if (received <= kEpsilon) {
                        blocked[loadId] = 1;
                    } else {
                        currentNeed[loadId] -= received;
                        state.servedMW[loadId] += received;
                        electricityWasDistributed = true;
                    }
                }
            }
        }
    }

    // Convert the delivered power into simple display states for loads, batteries and lines.
    for (int n = 0; n < nodeCount; n++) {
        const Node& node = model.nodes[n];

        if (node.type == NodeType::Load) {
            double totalDemand = loadDemandMW(node, state.demandScale[n]);

            if (totalDemand <= kEpsilon || state.servedMW[n] >= totalDemand - 0.000001) {
                state.loadState[n] = LoadState::Powered;
            }
            else if (state.servedMW[n] > kEpsilon) {
                state.loadState[n] = LoadState::Partial;
            }
            else {
                state.loadState[n] = LoadState::Disconnected;
            }
        }
        else if (node.type == NodeType::Battery) {
            if (state.batFlowMW[n] > kEpsilon) {
                state.batMode[n] = BatteryMode::Discharging;
            }
            else if (state.nodeOnline[n] && state.batSocMWh[n] <= kEpsilon) {
                state.batMode[n] = BatteryMode::Empty;
            }
            else {
                state.batMode[n] = BatteryMode::Idle;
            }
        }
    }

    for (int line = 0; line < lineCount; line++) {
        if (!state.lineUp[line]) {
            state.lineState[line] = LineState::Down;
        }
        else if (state.lineFlowMW[line] > policy.warnFraction * model.lines[line].capacityMW) {
            state.lineState[line] = LineState::Overloaded;
        }
        else {
            state.lineState[line] = LineState::Up;
        }
    }
}

} // namespace gp
