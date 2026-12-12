#pragma once

#include <vector>
#include <utility>

namespace gp {

// Union-Find keeps track of which nodes belong to the same connected group.
// Kruskal's algorithm uses it to avoid adding a line that creates a cycle.
class UnionFind {
private:
    std::vector<int> parent;
    std::vector<int> groupSize;
    int groupCount = 0;

public:
    explicit UnionFind(int numberOfItems = 0) {
        reset(numberOfItems);
    }

    void reset(int numberOfItems) {
        parent.resize(numberOfItems);
        groupSize.assign(numberOfItems, 1);
        groupCount = numberOfItems;

        for (int i = 0; i < numberOfItems; i++) {
            parent[i] = i;
        }
    }

    // Find the representative (root) of the group containing item.
    int find(int item) {
        if (parent[item] != item) {
            parent[item] = find(parent[item]);
        }
        return parent[item];
    }

    // Join two groups. Return false when they were already connected.
    bool unite(int first, int second) {
        int rootA = find(first);
        int rootB = find(second);

        if (rootA == rootB) {
            return false;
        }

        // Attach the smaller group below the larger group.
        if (groupSize[rootA] < groupSize[rootB]) {
            std::swap(rootA, rootB);
        }

        parent[rootB] = rootA;
        groupSize[rootA] += groupSize[rootB];
        groupCount--;
        return true;
    }

    bool connected(int first, int second) {
        return find(first) == find(second);
    }

    int components() const {
        return groupCount;
    }
};

} // namespace gp
