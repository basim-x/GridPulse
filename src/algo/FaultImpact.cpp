#include "gridpulse/algo/FaultImpact.h"
#include "gridpulse/core/Grid.h"
#include "gridpulse/ds/Stack.h"

using namespace std;

namespace gp {

namespace {

bool isLiveSource(const GridModel& model, const GridState& state, NodeId nodeId) {
    const Node& node = model.nodes[nodeId];

    if (!state.nodeOnline[nodeId]) {
        return false;
    }

    if (node.type == NodeType::Generator && state.genFuelMWh[nodeId] > 0.000000001) {
        return true;
    }

    if (node.type == NodeType::Battery && state.batSocMWh[nodeId] > 0.000000001) {
        return true;
    }

    return false;
}

} // namespace

vector<char> reachableFromSources(const GridModel& model, const GridState& state) {
    int nodeCount = (int)model.nodes.size();
    vector<char> reachable(nodeCount, 0);
    Stack<NodeId> nodesToVisit;

    // Put every active generator and charged battery onto the DFS stack.
    for (int n = 0; n < nodeCount; n++) {
        if (isLiveSource(model, state, n)) {
            reachable[n] = 1;
            nodesToVisit.push(n);
        }
    }

    while (!nodesToVisit.empty()) {
        NodeId current = nodesToVisit.pop();

        // Loads are end points, not paths to other equipment.
        if (model.nodes[current].type == NodeType::Load) {
            continue;
        }

        for (int i = 0; i < (int)model.adj[current].size(); i++) {
            LineId lineId = model.adj[current][i];

            if (!state.lineUp[lineId]) {
                continue;
            }

            NodeId neighbour = otherEnd(model.lines[lineId], current);

            if (!state.nodeOnline[neighbour] || reachable[neighbour]) {
                continue;
            }

            reachable[neighbour] = 1;
            nodesToVisit.push(neighbour);
        }
    }

    return reachable;
}

vector<NodeId> nodesCutOffBy(const GridModel& model, const GridState& state, LineId failedLine) {
    vector<NodeId> cutOffNodes;

    if (!state.lineUp[failedLine]) {
        return cutOffNodes;
    }

    vector<char> reachableBefore = reachableFromSources(model, state);

    GridState testState = state;
    testState.lineUp[failedLine] = 0;

    vector<char> reachableAfter = reachableFromSources(model, testState);

    // Any node reachable before but not after has lost every source path.
    for (int n = 0; n < (int)model.nodes.size(); n++) {
        if (reachableBefore[n] && !reachableAfter[n]) {
            cutOffNodes.push_back(n);
        }
    }

    return cutOffNodes;
}

} // namespace gp
