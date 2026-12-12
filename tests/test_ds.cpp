#include "TestHelper.h"
#include "gridpulse/ds/MinHeap.h"
#include "gridpulse/ds/Queue.h"

using namespace std;
using namespace gp;
int main() {
    MinHeap<int> h;
    int vals[] = {9, 3, 7, 1, 8, 2, 2, 100, -4};
    for (int v : vals) h.push(v);
    int prev = -1000, count = 0;
    while (!h.empty()) { int v = h.pop(); CHECK(v >= prev); prev = v; ++count; }
    CHECK(count == 9);
    Queue<int> q;
    for (int i = 0; i < 500; ++i) q.push(i);
    for (int i = 0; i < 500; ++i) { CHECK(q.pop() == i); }
    CHECK(q.empty());
    TEST_END();
}
