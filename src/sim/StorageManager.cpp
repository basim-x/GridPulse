#include "gridpulse/sim/StorageManager.h"
#include <algorithm>

using namespace std;

namespace gp {

void planCharging(const GridModel& model, GridState& state, const Policy& policy) {
    double stepHours = model.stepMin / 60.0;

    // Check every battery to see whether it can store unused generator power.
    for (int batteryId = 0; batteryId < (int)model.nodes.size(); batteryId++) {
        const Node& battery = model.nodes[batteryId];

        if (battery.type != NodeType::Battery || !state.nodeOnline[batteryId]) {
            continue;
        }

        if (state.batFlowMW[batteryId] > 0 || state.islandOf[batteryId] < 0) {
            continue;
        }

        double freeStorage = battery.batEnergyMWh - state.batSocMWh[batteryId];
        if (freeStorage <= 0.000001) {
            continue;
        }

        // Add up unused generation capacity in the same connected island.
        double spareGeneration = 0.0;

        for (int generatorId = 0; generatorId < (int)model.nodes.size(); generatorId++) {
            const Node& generator = model.nodes[generatorId];

            if (generator.type != NodeType::Generator) continue;
            if (!state.nodeOnline[generatorId]) continue;
            if (state.genFuelMWh[generatorId] <= 0.000000001) continue;
            if (state.islandOf[generatorId] != state.islandOf[batteryId]) continue;

            double maximumOutput = generator.capacityMW * policy.maxGenLoadFraction;
            spareGeneration += max(0.0, maximumOutput - state.genOutputMW[generatorId]);
        }

        double powerLimitFromStorage = freeStorage / (stepHours * battery.efficiency);
        double chargePower = min(battery.batPowerMW, spareGeneration);
        chargePower = min(chargePower, powerLimitFromStorage);

        if (chargePower <= 0.000001) {
            continue;
        }

        state.batFlowMW[batteryId] = -chargePower;
        state.batMode[batteryId] = BatteryMode::Charging;

        double powerStillToBook = chargePower;

        for (int generatorId = 0;
             generatorId < (int)model.nodes.size() && powerStillToBook > 0.000000001;
             generatorId++) {

            const Node& generator = model.nodes[generatorId];

            if (generator.type != NodeType::Generator) continue;
            if (!state.nodeOnline[generatorId]) continue;
            if (state.genFuelMWh[generatorId] <= 0.000000001) continue;
            if (state.islandOf[generatorId] != state.islandOf[batteryId]) continue;

            double maximumOutput = generator.capacityMW * policy.maxGenLoadFraction;
            double freeOutput = max(0.0, maximumOutput - state.genOutputMW[generatorId]);
            double amountToAdd = min(freeOutput, powerStillToBook);

            state.genOutputMW[generatorId] += amountToAdd;
            powerStillToBook -= amountToAdd;
        }
    }
}

void advanceEnergy(const GridModel& model, GridState& state,
                   Minutes minutesPassed, vector<string>& notes) {
    if (minutesPassed <= 0) {
        return;
    }

    double hoursPassed = minutesPassed / 60.0;

    for (int n = 0; n < (int)model.nodes.size(); n++) {
        const Node& node = model.nodes[n];

        if (node.type == NodeType::Generator && state.genOutputMW[n] > 0) {
            state.genFuelMWh[n] -= state.genOutputMW[n] * hoursPassed;

            if (state.genFuelMWh[n] <= 0) {
                state.genFuelMWh[n] = 0;
                notes.push_back(node.name + " is out of fuel");
            }
        }

        // Batteries either discharge (positive flow) or charge (negative flow).
        else if (node.type == NodeType::Battery) {
            if (state.batFlowMW[n] > 0) {
                double energyUsed = state.batFlowMW[n] * hoursPassed / node.efficiency;
                state.batSocMWh[n] -= energyUsed;

                if (state.batSocMWh[n] <= 0.000000001) {
                    state.batSocMWh[n] = 0;
                    notes.push_back(node.name + " is empty");
                }
            }
            else if (state.batFlowMW[n] < 0) {
                double energyStored = -state.batFlowMW[n] * hoursPassed * node.efficiency;
                state.batSocMWh[n] += energyStored;

                if (state.batSocMWh[n] > node.batEnergyMWh) {
                    state.batSocMWh[n] = node.batEnergyMWh;
                }
            }
        }
    }
}

} // namespace gp
