#include "TestHelper.h"
#include "gridpulse/ds/LinkedList.h"
#include "gridpulse/ds/Stack.h"
#include "gridpulse/ds/UnionFind.h"

using namespace std;
using namespace gp;
int main() {
    Stack<int> st;
    for (int i = 0; i < 5; ++i) st.push(i);
    CHECK(st.size() == 5 && st.top() == 4);
    for (int i = 4; i >= 0; --i) { CHECK(st.pop() == i); }
    CHECK(st.empty());

    LinkedList<int> a;
    for (int i = 1; i <= 4; ++i) a.push_back(i * 10);
    a.push_front(5);
    CHECK(a.size() == 5 && a.front() == 5 && a.back() == 40);

    vector<int> values = a.toVector();
    int expect[] = {5, 10, 20, 30, 40};
    for (int i = 0; i < (int)values.size(); i++) {
        CHECK(values[i] == expect[i]);
    }

    LinkedList<int> copy = a;
    CHECK(copy.size() == 5);
    CHECK(copy.front() == 5 && copy.back() == 40);

    a.clear();
    CHECK(a.empty());
    CHECK(copy.size() == 5);

    UnionFind uf(6);
    CHECK(uf.components() == 6);
    CHECK(uf.unite(0, 1)); CHECK(uf.unite(1, 2)); CHECK(uf.unite(3, 4));
    CHECK(!uf.unite(0, 2));
    CHECK(uf.connected(0, 2)); CHECK(!uf.connected(2, 3)); CHECK(!uf.connected(4, 5));
    CHECK(uf.components() == 3);
    TEST_END();
}
