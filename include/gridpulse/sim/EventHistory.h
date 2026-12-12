#pragma once
// Failure / event history kept in a hand-written linked list (we only append and read in order).
#include <string>
#include <vector>
#include "gridpulse/core/Types.h"
#include "gridpulse/ds/LinkedList.h"
namespace gp {
struct HistoryEntry {
    Minutes timeMin = 0;
    EventType type = EventType::Tick;
    int targetId = kNoId;
    std::string text;
};

class EventHistory {
public:
    void add(const HistoryEntry& e) { m_list.push_back(e); }
    void clear() { m_list.clear(); }
    std::size_t size() const { return m_list.size(); }
    std::vector<HistoryEntry> entries() const { return m_list.toVector(); }
    int faultCount() const {
        int n = 0;
        for (const HistoryEntry& e : m_list.toVector())
            if (e.type == EventType::LineFail || e.type == EventType::GenFail || e.type == EventType::BatteryFail ||
                e.type == EventType::NodeFail || e.type == EventType::SensorLoss) ++n;
        return n;
    }
private:
    LinkedList<HistoryEntry> m_list;
};
}
