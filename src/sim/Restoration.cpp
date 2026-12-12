#include "gridpulse/sim/Restoration.h"
#include "gridpulse/core/Grid.h"
#include <algorithm>

using namespace std;

namespace gp {

bool attemptReconnect(const GridModel& model, const GridState& state, LineId lineId) {
    const Line& line = model.lines[lineId];


    return !state.lineUp[lineId] &&
           state.nodeOnline[line.from] &&
           state.nodeOnline[line.to];
}

int beginRestoration(const GridModel& model, GridState& state) {
    int cappedLoads = 0;

    for (int n = 0; n < (int)model.nodes.size(); n++) {
        const Node& load = model.nodes[n];

        if (load.type != NodeType::Load) continue;
        if (load.tier == 1) continue;
        if (state.restoreLimit[n] < 1.0) continue;
        if (state.loadState[n] == LoadState::Powered) continue;

        double totalDemand = loadDemandMW(load, state.demandScale[n]);
        if (totalDemand <= 0.000000001) continue;

        double oldServedShare = state.servedMW[n] / totalDemand;
        if (oldServedShare > 1.0) {
            oldServedShare = 1.0;
        }

        double newLimit = oldServedShare + 0.5 * (1.0 - oldServedShare);

        if (newLimit > 0.999) {
            continue;
        }

        state.restoreLimit[n] = newLimit;
        cappedLoads++;
    }

    return cappedLoads;
}

int finishRestoration(const GridModel& model, GridState& state) {
    int restoredLoads = 0;

    for (int n = 0; n < (int)model.nodes.size(); n++) {
        const Node& load = model.nodes[n];

        if (load.type != NodeType::Load) continue;
        if (state.restoreLimit[n] >= 1.0) continue;

        double totalDemand = loadDemandMW(load, state.demandScale[n]);
        double requiredStageOnePower = state.restoreLimit[n] * totalDemand;

        // Remove the stage-1 limit only if the grid really supplied that amount.
        if (state.servedMW[n] >= requiredStageOnePower - 0.000001) {
            state.restoreLimit[n] = 1.0;
            restoredLoads++;
        }
    }

    return restoredLoads;
}

bool restorationInProgress(const GridState& state) {
    for (int n = 0; n < (int)state.restoreLimit.size(); n++) {
        if (state.restoreLimit[n] < 1.0) {
            return true;
        }
    }

    return false;
}

} // namespace gp
