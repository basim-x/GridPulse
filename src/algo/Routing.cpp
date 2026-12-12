#include "gridpulse/algo/Routing.h"
#include "gridpulse/core/Grid.h"
#include "gridpulse/ds/MinHeap.h"

using namespace std;

namespace gp {

namespace {

struct DistanceItem {
    double distance;
    NodeId node;

    bool operator<(const DistanceItem& other) const {
        return distance < other.distance;
    }
};

} // namespace

PathTree shortestPathTree(const GridModel& model, const GridState& state,
                           const vector<double>& remainingLineCapacity, NodeId start) {
    int nodeCount = (int)model.nodes.size();

    PathTree result;
    result.dist.assign(nodeCount, kInf);
    result.parentLine.assign(nodeCount, kNoId);
    result.parentNode.assign(nodeCount, kNoId);

    MinHeap<DistanceItem> waiting;

    result.dist[start] = 0;
    waiting.push({0, start});

    while (!waiting.empty()) {
        DistanceItem current = waiting.pop();

        // Ignore an old heap entry if a shorter route has already been found.
        if (current.distance > result.dist[current.node]) {
            continue;
        }
        if (current.node != start && model.nodes[current.node].type == NodeType::Load) {
            continue;
        }

        for (int i = 0; i < (int)model.adj[current.node].size(); i++) {
            LineId lineId = model.adj[current.node][i];

            if (!state.lineUp[lineId]) {
                continue;
            }

            if (remainingLineCapacity[lineId] <= 0.000000001) {
                continue;
            }

            NodeId nextNode = otherEnd(model.lines[lineId], current.node);

            if (!state.nodeOnline[nextNode]) {
                continue;
            }

            double newDistance = current.distance + model.lines[lineId].cost;

            if (newDistance < result.dist[nextNode]) {
                result.dist[nextNode] = newDistance;
                result.parentLine[nextNode] = lineId;
                result.parentNode[nextNode] = current.node;

                waiting.push({newDistance, nextNode});
            }
        }
    }

    return result;
}

vector<LineId> pathLines(const PathTree& tree, NodeId target) {
    vector<LineId> result;

    if (tree.dist[target] >= kInf) {
        return result;
    }

    // Follow parent links from the target back to the starting node.
    NodeId current = target;

    while (tree.parentNode[current] != kNoId) {
        result.push_back(tree.parentLine[current]);
        current = tree.parentNode[current];
    }

    return result;
}

} // namespace gp
