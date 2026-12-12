#include "gridpulse/sim/Logger.h"
#include <cstdio>

using namespace std;

namespace gp {
string Logger::formatTime(Minutes t) {
    char buf[32];
    snprintf(buf, sizeof buf, "%02d:%02d", t / 60, t % 60);
    return buf;
}
}
