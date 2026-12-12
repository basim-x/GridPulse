#include "gridpulse/algo/ReconnectPlan.h"
#include "gridpulse/ds/UnionFind.h"

using namespace std;

namespace gp {
bool lineShouldComeFirst(const GridModel& model, LineId firstId, LineId secondId) {
    const Line& first = model.lines[firstId];
    const Line& second = model.lines[secondId];

    if (first.cost != second.cost) {
        return first.cost < second.cost;
    }

    if (first.capacityMW != second.capacityMW) {
        return first.capacityMW > second.capacityMW;
    }

    return firstId < secondId;
}

void sortRepairLines(const GridModel& model, vector<LineId>& lineIds) {
    // Insertion sort keeps this small list easy to understand.
    for (int i = 1; i < (int)lineIds.size(); i++) {
        LineId currentLine = lineIds[i];
        int j = i - 1;

        while (j >= 0 && lineShouldComeFirst(model, currentLine, lineIds[j])) {
            lineIds[j + 1] = lineIds[j];
            j--;
        }

        lineIds[j + 1] = currentLine;
    }
}

vector<LineId> planReconnection(const GridModel& model, const GridState& state) {
    UnionFind groups((int)model.nodes.size());

    // First join all nodes that are already connected by healthy lines.
    for (const Line& line : model.lines) {
        if (state.lineUp[line.id] &&
            state.nodeOnline[line.from] && state.nodeOnline[line.to]) {
            groups.unite(line.from, line.to);
        }
    }

    // Collect failed lines that could be repaired because both endpoint nodes are online.
    vector<LineId> repairCandidates;

    for (const Line& line : model.lines) {
        if (!state.lineUp[line.id] &&
            state.nodeOnline[line.from] && state.nodeOnline[line.to]) {
            repairCandidates.push_back(line.id);
        }
    }

    sortRepairLines(model, repairCandidates);

    // Add a repair only when it joins two different groups (avoids a cycle).
    vector<LineId> repairOrder;

    for (int i = 0; i < (int)repairCandidates.size(); i++) {
        LineId lineId = repairCandidates[i];
        const Line& line = model.lines[lineId];

        if (groups.unite(line.from, line.to)) {
            repairOrder.push_back(lineId);
        }
    }

    return repairOrder;
}

int countComponents(const GridModel& model, const GridState& state) {
    int nodeCount = (int)model.nodes.size();
    UnionFind groups(nodeCount);

    for (const Line& line : model.lines) {
        if (state.lineUp[line.id] &&
            state.nodeOnline[line.from] && state.nodeOnline[line.to]) {
            groups.unite(line.from, line.to);
        }
    }

    vector<char> rootAlreadyCounted(nodeCount, 0);
    int count = 0;

    for (int node = 0; node < nodeCount; node++) {
        if (!state.nodeOnline[node]) {
            continue;
        }

        int root = groups.find(node);
        if (!rootAlreadyCounted[root]) {
            rootAlreadyCounted[root] = 1;
            count++;
        }
    }

    return count;
}

} // namespace gp
