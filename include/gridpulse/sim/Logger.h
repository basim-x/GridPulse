#pragma once
#include <vector>
#include <string>
#include "gridpulse/core/Types.h"
namespace gp {
// Audit log: every decision with a timestamp.
class Logger {
public:
    void add(Minutes t, const std::string& text) { m_all.push_back({t, text}); m_fresh.push_back({t, text}); }
    std::vector<LogEntry> takeNew() { std::vector<LogEntry> r = m_fresh; m_fresh.clear(); return r; }
    const std::vector<LogEntry>& all() const { return m_all; }
    static std::string formatTime(Minutes t);          // "05:12" (hours can exceed 24)
private:
    std::vector<LogEntry> m_all, m_fresh;
};
}
