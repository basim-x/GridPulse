#pragma once
#include <vector>
// The only engine class the GUI talks to.
#include <string>
#include "gridpulse/core/Types.h"
#include "gridpulse/core/Policy.h"
#include "gridpulse/ds/MinHeap.h"
#include "gridpulse/sim/EventHistory.h"
#include "gridpulse/sim/Logger.h"
namespace gp {
class Simulator {
public:
    explicit Simulator(const Policy& p = Policy()) : m_policy(p) {}

    bool loadConfig(const std::string& path, std::string& err);
    void reset();                              // back to t=0 with the loaded model

    bool hasMoreEvents() const { return !m_heap.empty(); }
    Snapshot step();                           // process the next scheduled event
    Snapshot runUntil(Minutes t);              // process all events with time <= t
    Snapshot runToEnd();
    Snapshot applyNow(const Event& e);         // GUI buttons: apply an event at the current time

    const GridModel& model() const { return m_model; }
    const GridState& state() const { return m_state; }
    const Kpi&       kpi()   const { return m_kpi; }
    Policy&          policy()      { return m_policy; }
    const Logger&    log()   const { return m_log; }
    const EventHistory& history() const { return m_history; }
    Snapshot         snapshot();

private:
    void advanceTo(Minutes t);
    void apply(const Event& e);
    void recompute();
    void logChanges();
    void pushTick(Minutes t);

    GridModel m_model;
    GridState m_state;
    Policy    m_policy;
    MinHeap<Event> m_heap;
    Logger    m_log;
    EventHistory m_history;
    Kpi       m_kpi;
    int       m_seq = 0;
    Minutes   m_restoreStartMin = -1;          // time of the latest stage 1 (stage 2 needs time to pass)
    bool      m_restoreWaitLogged = false;     // log "stage 2 waiting" only once per restoration
    std::vector<LoadState>   m_prevLoad;
    std::vector<BatteryMode> m_prevBat;
};
}
