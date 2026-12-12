#include "gridpulse/algo/Protection.h"
#include "gridpulse/core/Grid.h"

using namespace std;

namespace gp {

bool applyProtection(const GridModel& m, GridState& s, const Policy& /*p*/, Logger& log) {
    bool tripped = false;
    for (int l = 0; l < (int)m.lines.size(); ++l) {
        if (s.lineUp[l] && s.lineFlowMW[l] > m.lines[l].emergencyMW + 1e-9) {
            s.lineUp[l] = 0;
            log.add(s.timeMin, "PROTECTION: line " + lineLabel(m, l) + " tripped (overload)");
            tripped = true;
        }
    }
    return tripped;
}

}
