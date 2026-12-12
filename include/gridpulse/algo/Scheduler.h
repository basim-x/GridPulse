#pragma once
#include <vector>
#include "gridpulse/core/Types.h"
#include "gridpulse/ds/Queue.h"
namespace gp {
// Rotating blackouts: a queue remembers who was shed last so everybody shares the pain.
class RotationScheduler {
public:
    explicit RotationScheduler(const std::vector<NodeId>& loads) { for (NodeId n : loads) m_q.push(n); }
    NodeId nextToShed() { if (m_q.empty()) return kNoId; NodeId n = m_q.pop(); m_q.push(n); return n; }
private:
    Queue<NodeId> m_q;
};
}
