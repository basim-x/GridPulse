#include "gridpulse/sim/N1Checker.h"
#include "gridpulse/algo/Allocator.h"
#include "gridpulse/core/Grid.h"
#include "gridpulse/sim/Kpi.h"

using namespace std;

namespace gp {

namespace {

N1Row evaluateFailure(const GridModel& model, GridState testState,
                      const Policy& policy, const string& elementName) {

    allocate(model, testState, policy);

    N1Row result;
    result.element = elementName;
    result.tier1Pct = tierCoveragePct(model, testState, 1);
    result.tier2Pct = tierCoveragePct(model, testState, 2);
    result.availabilityPct = computeKpi(model, testState).availabilityPct;

    result.passes = result.tier1Pct >= 99.99 &&
                    result.tier2Pct >= policy.n1MinTier2Pct;

    return result;
}

} // namespace

vector<N1Row> runN1(const GridModel& model, const GridState& baseState,
                    const Policy& policy) {
    vector<N1Row> results;

    // Test every line that is currently working.
    for (int lineId = 0; lineId < (int)model.lines.size(); lineId++) {
        if (!baseState.lineUp[lineId]) {
            continue;
        }

        GridState testState = baseState;
        testState.lineUp[lineId] = 0;

        string elementName = "Line " + lineLabel(model, lineId);
        results.push_back(evaluateFailure(model, testState, policy, elementName));
    }

    // Test every online generator, battery and substation.
    for (int nodeId = 0; nodeId < (int)model.nodes.size(); nodeId++) {
        const Node& node = model.nodes[nodeId];

        if (node.type == NodeType::Load || !baseState.nodeOnline[nodeId]) {
            continue;
        }

        GridState testState = baseState;
        testState.nodeOnline[nodeId] = 0;

        string typeName;
        if (node.type == NodeType::Generator) {
            typeName = "Generator ";
        }
        else if (node.type == NodeType::Battery) {
            typeName = "Battery ";
        }
        else {
            typeName = "Substation ";
        }

        results.push_back(evaluateFailure(model, testState, policy, typeName + node.name));
    }

    return results;
}

} // namespace gp
