#include "gridpulse/sim/Simulator.h"
#include "gridpulse/algo/Allocator.h"
#include "gridpulse/algo/FaultImpact.h"
#include "gridpulse/algo/ReconnectPlan.h"
#include "gridpulse/algo/Protection.h"
#include "gridpulse/core/Grid.h"
#include "gridpulse/core/Names.h"
#include "gridpulse/io/ConfigLoader.h"
#include "gridpulse/sim/Kpi.h"
#include "gridpulse/sim/Restoration.h"
#include "gridpulse/sim/StorageManager.h"
#include <cstdio>

using namespace std;

namespace gp {

namespace {

string formatOneDecimal(double value) {
    char buffer[32];
    snprintf(buffer, sizeof(buffer), "%.1f", value);
    return buffer;
}

} // namespace

bool Simulator::loadConfig(const string& path, string& error) {
    GridModel loadedModel;

    if (!loadGrid(path, loadedModel, error)) {
        return false;
    }

    m_model = loadedModel;
    reset();
    return true;
}

void Simulator::pushTick(Minutes time) {
    if (time > m_model.horizonMin) {
        return;
    }

    Event tick;
    tick.timeMin = time;
    tick.seq = m_seq;
    tick.type = EventType::Tick;
    m_seq++;

    m_heap.push(tick);
}

void Simulator::reset() {
    m_state = makeInitialState(m_model);
    m_heap.clear();
    m_log = Logger();
    m_history.clear();

    m_restoreWaitLogged = false;
    m_restoreStartMin = -1;
    m_seq = 0;

    // Put every event from the scenario file into the event heap.
    for (const Event& scenarioEvent : m_model.script) {
        Event event = scenarioEvent;
        event.seq = m_seq;
        m_seq++;
        m_heap.push(event);
    }

    pushTick(m_model.stepMin);

    m_prevLoad.assign(m_model.nodes.size(), LoadState::Powered);
    m_prevBat.assign(m_model.nodes.size(), BatteryMode::Idle);

    m_log.add(0, "System start: " + m_model.name);
    recompute();
}

void Simulator::advanceTo(Minutes newTime) {
    int minutesPassed = newTime - m_state.timeMin;

    if (minutesPassed <= 0) {
        return;
    }

    double hoursPassed = minutesPassed / 60.0;
    double unservedPower = m_kpi.demandMW - m_kpi.servedMW;
    m_state.unservedMWh += unservedPower * hoursPassed;

    vector<string> energyNotes;
    advanceEnergy(m_model, m_state, minutesPassed, energyNotes);

    m_state.timeMin = newTime;

    for (const string& note : energyNotes) {
        m_log.add(newTime, note);
    }
}

void Simulator::apply(const Event& event) {
    Minutes currentTime = m_state.timeMin;
    string description;
    vector<NodeId> cutOffNodes;
    bool lineWasFailed = false;
    bool somethingWasRepaired = false;

    switch (event.type) {

    case EventType::LineFail:
    case EventType::MaintStart:
    case EventType::SensorLoss: {
        // Check the impact before taking the line down.
        cutOffNodes = nodesCutOffBy(m_model, m_state, event.targetId);
        lineWasFailed = (m_state.lineUp[event.targetId] != 0);
        m_state.lineUp[event.targetId] = 0;

        if (event.type == EventType::MaintStart) {
            description = "MAINTENANCE start: line ";
        }
        else if (event.type == EventType::SensorLoss) {
            description = "SENSOR LOSS (treated as fault): line ";
        }
        else {
            description = "FAULT: line ";
        }

        description += lineLabel(m_model, event.targetId);
        break;
    }

    case EventType::LineRepair:
    case EventType::MaintEnd:
    case EventType::ReconnectAttempt: {
        if (attemptReconnect(m_model, m_state, event.targetId)) {
            m_state.lineUp[event.targetId] = 1;
            somethingWasRepaired = true;
            description = "RESTORED: line " + lineLabel(m_model, event.targetId);
        }
        else {
            description = "Reconnect of line " + lineLabel(m_model, event.targetId) + " not possible yet";
        }
        break;
    }

    case EventType::GenFail:
    case EventType::BatteryFail:
    case EventType::NodeFail: {
        m_state.nodeOnline[event.targetId] = 0;
        description = "FAULT: " + m_model.nodes[event.targetId].name + " is offline";
        break;
    }

    case EventType::GenRepair:
    case EventType::BatteryRepair:
    case EventType::NodeRepair: {
        m_state.nodeOnline[event.targetId] = 1;
        somethingWasRepaired = true;
        description = "RESTORED: " + m_model.nodes[event.targetId].name + " is online";
        break;
    }

    case EventType::DemandChange: {
        if (event.targetId < 0) {

            for (int n = 0; n < (int)m_state.demandScale.size(); n++) {
                m_state.demandScale[n] = event.value;
            }
            description = "Demand of ALL loads x" + formatOneDecimal(event.value);
        }
        else {
            m_state.demandScale[event.targetId] = event.value;
            description = "Demand of " + m_model.nodes[event.targetId].name + " x" + formatOneDecimal(event.value);
        }
        break;
    }

    case EventType::Tick: {
        // A tick schedules the next tick at the configured interval.
        pushTick(currentTime + m_model.stepMin);

        // Stage 2 of restoration is only checked after time has passed since stage 1.
        if (restorationInProgress(m_state) && currentTime > m_restoreStartMin) {
            int restoredLoads = finishRestoration(m_model, m_state);

            if (restoredLoads > 0) {
                m_log.add(currentTime, "Restoration stage 2: " + to_string(restoredLoads) +
                          " load(s) restored to full demand");
            }
            else if (!m_restoreWaitLogged) {
                m_log.add(currentTime,
                          "Restoration stage 2 waiting: not enough capacity yet for the remaining load");
                m_restoreWaitLogged = true;
            }
        }

        return;
    }
    }

    // Save the event in both the visible log and the linked-list history.
    m_log.add(currentTime, description);
    m_history.add({currentTime, event.type, event.targetId, description});

    if (somethingWasRepaired) {
        // Begin gradual restoration for loads that were not fully supplied.
        int cappedLoads = beginRestoration(m_model, m_state);

        if (cappedLoads > 0) {
            m_restoreWaitLogged = false;
            m_restoreStartMin = currentTime;

            m_log.add(currentTime, "Restoration stage 1: " + to_string(cappedLoads) +
                      " load(s) restored to 50% of their missing demand (Tier 1 is restored in full at once)");
        }
    }

    if (lineWasFailed) {
        // Explain whether a line failure disconnected any nodes.
        if (cutOffNodes.empty()) {
            m_log.add(currentTime,
                      "Fault impact (DFS): no node loses its supply path - an alternative route exists");
        }
        else {
            string nodeNames;

            for (int i = 0; i < (int)cutOffNodes.size(); i++) {
                if (!nodeNames.empty()) {
                    nodeNames += ", ";
                }
                nodeNames += m_model.nodes[cutOffNodes[i]].name;
            }

            m_log.add(currentTime, "Fault impact (DFS): no alternative path for: " + nodeNames);

            vector<LineId> repairPlan = planReconnection(m_model, m_state);

            if (!repairPlan.empty()) {
                string repairNames;

                for (int i = 0; i < (int)repairPlan.size(); i++) {
                    if (!repairNames.empty()) {
                        repairNames += ", ";
                    }
                    repairNames += lineLabel(m_model, repairPlan[i]);
                }

                m_log.add(currentTime, "Repair order (Kruskal MST): " + repairNames);
            }
        }
    }
}

void Simulator::recompute() {
    // Allocate power, then check protection. If a line trips, allocate again.
    for (int attempt = 0; attempt < 10; attempt++) {
        allocate(m_model, m_state, m_policy);

        if (!applyProtection(m_model, m_state, m_policy, m_log)) {
            break;
        }
    }

    planCharging(m_model, m_state, m_policy);
    m_kpi = computeKpi(m_model, m_state);
    logChanges();
}

void Simulator::logChanges() {
    Minutes currentTime = m_state.timeMin;

    for (int n = 0; n < (int)m_model.nodes.size(); n++) {
        const Node& node = m_model.nodes[n];

        if (node.type == NodeType::Load && m_state.loadState[n] != m_prevLoad[n]) {
            string message = "Tier-" + to_string(node.tier) + " " + node.name + ": ";
            message += toString(m_prevLoad[n]);
            message += " -> ";
            message += toString(m_state.loadState[n]);
            message += " (" + formatOneDecimal(m_state.servedMW[n]);
            message += "/" + formatOneDecimal(loadDemandMW(node, m_state.demandScale[n])) + " MW)";

            m_log.add(currentTime, message);
            m_prevLoad[n] = m_state.loadState[n];
        }

        if (node.type == NodeType::Battery && m_state.batMode[n] != m_prevBat[n]) {
            string message = node.name + ": ";
            message += toString(m_prevBat[n]);
            message += " -> ";
            message += toString(m_state.batMode[n]);

            m_log.add(currentTime, message);
            m_prevBat[n] = m_state.batMode[n];
        }
    }
}

Snapshot Simulator::snapshot() {
    Snapshot result;
    result.state = m_state;
    result.kpi = m_kpi;
    result.newLogs = m_log.takeNew();
    return result;
}

Snapshot Simulator::step() {
    if (m_heap.empty()) {
        return snapshot();
    }

    Event nextEvent = m_heap.pop();
    advanceTo(nextEvent.timeMin);
    apply(nextEvent);
    recompute();

    return snapshot();
}

Snapshot Simulator::runUntil(Minutes targetTime) {
    while (!m_heap.empty() && m_heap.top().timeMin <= targetTime) {
        step();
    }

    advanceTo(targetTime);
    return snapshot();
}

Snapshot Simulator::runToEnd() {
    return runUntil(m_model.horizonMin);
}

Snapshot Simulator::applyNow(const Event& event) {
    apply(event);
    recompute();
    return snapshot();
}

} // namespace gp
