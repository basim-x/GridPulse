#include "gridpulse/sim/Kpi.h"
#include "gridpulse/core/Grid.h"
#include <algorithm>

using namespace std;

namespace gp {

double tierCoveragePct(const GridModel& model, const GridState& state, int tier) {
    double essentialDemand = 0.0;
    double essentialServed = 0.0;

    for (int n = 0; n < (int)model.nodes.size(); n++) {
        const Node& load = model.nodes[n];

        if (load.type != NodeType::Load || load.tier != tier) {
            continue;
        }

        double demand = load.essentialMW * state.demandScale[n];
        essentialDemand += demand;
        essentialServed += min(state.servedMW[n], demand);
    }

    if (essentialDemand <= 0.000000001) {
        return 100.0;
    }

    return 100.0 * essentialServed / essentialDemand;
}

Kpi computeKpi(const GridModel& model, const GridState& state) {
    Kpi result;

    double totalBatteryEnergy = 0.0;
    double totalBatteryCapacity = 0.0;
    double batteryDischargeMW = 0.0;
    double batteryEfficiency = 0.8;
    double criticalDemand = 0.0;
    double criticalServed = 0.0;

    for (int n = 0; n < (int)model.nodes.size(); n++) {
        const Node& node = model.nodes[n];

        if (node.type == NodeType::Generator) {
            result.generationMW += state.genOutputMW[n];

            if (state.nodeOnline[n] && state.genFuelMWh[n] > 0.000000001) {
                result.reserveMW += node.capacityMW - state.genOutputMW[n];
            }

            if (!state.nodeOnline[n]) {
                result.activeFaults++;
            }
        }
        else if (node.type == NodeType::Load) {
            result.demandMW += loadDemandMW(node, state.demandScale[n]);
            result.servedMW += state.servedMW[n];

            if (node.tier <= 2) {
                double essentialDemand = node.essentialMW * state.demandScale[n];
                criticalDemand += essentialDemand;
                criticalServed += min(state.servedMW[n], essentialDemand);
            }
        }
        else if (node.type == NodeType::Battery) {
            totalBatteryEnergy += state.batSocMWh[n];
            totalBatteryCapacity += node.batEnergyMWh;
            batteryEfficiency = node.efficiency;

            if (state.batFlowMW[n] > 0) {
                batteryDischargeMW += state.batFlowMW[n];
            }

            if (!state.nodeOnline[n]) {
                result.activeFaults++;
            }
        }
        else if (node.type == NodeType::Substation) {
            if (!state.nodeOnline[n]) {
                result.activeFaults++;
            }
        }
    }

    // Count failed lines and lines that are above the warning threshold.
    for (int lineId = 0; lineId < (int)model.lines.size(); lineId++) {
        if (!state.lineUp[lineId]) {
            result.activeFaults++;
        }
        else if (state.lineState[lineId] == LineState::Overloaded) {
            result.overloadWarnings++;
        }
    }

    if (result.demandMW > 0.000000001) {
        result.availabilityPct = 100.0 * result.servedMW / result.demandMW;
    } else {
        result.availabilityPct = 100.0;
    }

    result.unservedMWh = state.unservedMWh;

    if (totalBatteryCapacity > 0.000000001) {
        result.socPct = 100.0 * totalBatteryEnergy / totalBatteryCapacity;
    }

    if (batteryDischargeMW > 0.000000001) {
        result.batteryHoursLeft = totalBatteryEnergy * batteryEfficiency / batteryDischargeMW;
    } else {
        result.batteryHoursLeft = -1.0;
    }

    if (criticalDemand > 0.000000001) {
        result.criticalCoveragePct = 100.0 * criticalServed / criticalDemand;
    } else {
        result.criticalCoveragePct = 100.0;
    }

    return result;
}

} // namespace gp
