#include "TestHelper.h"
#include "gridpulse/algo/Connectivity.h"
#include "gridpulse/core/Grid.h"
#include "gridpulse/io/ConfigLoader.h"

using namespace std;
using namespace gp;
int main() {
    GridModel m; string err;
    CHECK(loadGrid(dataFile("case1_normal.grid"), m, err));
    GridState s = makeInitialState(m);
    vector<int> isl = computeIslands(m, s);
    CHECK(isl[6] >= 0 && isl[9] >= 0);
    CHECK(isl[0] == isl[1]);
    // cut LV1 from both HV substations
    s.lineUp[3] = 0; s.lineUp[5] = 0;
    isl = computeIslands(m, s);
    CHECK(isl[6] == isl[11]);                           // hospital shares an island with Battery1
    CHECK(isl[6] != isl[0]);
    // cut the battery too: hospital falls back to its own diesel
    s.lineUp[11] = 0;
    isl = computeIslands(m, s);
    CHECK(isl[4] == -1);
    CHECK(isl[6] == isl[12]);
    TEST_END();
}
