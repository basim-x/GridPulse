#include "gridpulse/algo/Connectivity.h"
#include "gridpulse/core/Grid.h"
#include "gridpulse/ds/Queue.h"

using namespace std;

namespace gp {

vector<int> computeIslands(const GridModel& model, const GridState& state) {
    int nodeCount = (int)model.nodes.size();
    vector<int> islandId(nodeCount, -1);
    Queue<NodeId> nodesToVisit;
    int nextIslandId = 0;

    // Every online generator with fuel and every online battery with charge can start an island search.
    for (int start = 0; start < nodeCount; start++) {
        const Node& node = model.nodes[start];

        bool isLiveSource = false;

        if (state.nodeOnline[start] && node.type == NodeType::Generator &&
            state.genFuelMWh[start] > 0.000000001) {
            isLiveSource = true;
        }

        if (state.nodeOnline[start] && node.type == NodeType::Battery &&
            state.batSocMWh[start] > 0.000000001) {
            isLiveSource = true;
        }

        if (!isLiveSource || islandId[start] != -1) {
            continue;
        }

        // Start BFS for this separate connected island.
        islandId[start] = nextIslandId;
        nodesToVisit.push(start);

        while (!nodesToVisit.empty()) {
            NodeId current = nodesToVisit.pop();

            // Loads are endpoints. Electricity does not travel through a load to another node.
            if (model.nodes[current].type == NodeType::Load) {
                continue;
            }

            for (int i = 0; i < (int)model.adj[current].size(); i++) {
                LineId lineId = model.adj[current][i];

                if (!state.lineUp[lineId]) {
                    continue;
                }

                NodeId neighbour = otherEnd(model.lines[lineId], current);

                if (!state.nodeOnline[neighbour] || islandId[neighbour] != -1) {
                    continue;
                }

                islandId[neighbour] = nextIslandId;
                nodesToVisit.push(neighbour);
            }
        }

        nextIslandId++;
    }

    return islandId;
}

int countIslands(const vector<int>& islandIds) {
    int largestIslandId = -1;

    for (int i = 0; i < (int)islandIds.size(); i++) {
        if (islandIds[i] > largestIslandId) {
            largestIslandId = islandIds[i];
        }
    }

    return largestIslandId + 1;
}

} // namespace gp
