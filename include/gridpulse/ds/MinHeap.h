#pragma once

#include <vector>
#include <utility>

namespace gp {

// A binary min-heap. The smallest value is always at the top.
// Events use time as their sorting value. Dijkstra uses distance.
template <class T>
class MinHeap {
private:
    std::vector<T> items;

    void moveUp(int index) {
        while (index > 0) {
            int parent = (index - 1) / 2;

            if (!(items[index] < items[parent])) {
                break;
            }

            std::swap(items[index], items[parent]);
            index = parent;
        }
    }

    void moveDown(int index) {
        int count = (int)items.size();

        while (true) {
            int left = 2 * index + 1;
            int right = 2 * index + 2;
            int smallest = index;

            if (left < count && items[left] < items[smallest]) {
                smallest = left;
            }

            if (right < count && items[right] < items[smallest]) {
                smallest = right;
            }

            if (smallest == index) {
                break;
            }

            std::swap(items[index], items[smallest]);
            index = smallest;
        }
    }

public:
    bool empty() const {
        return items.empty();
    }

    int size() const {
        return (int)items.size();
    }

    void clear() {
        items.clear();
    }

    const T& top() const {
        return items[0]; // Call only when the heap is not empty.
    }

    void push(const T& value) {
        items.push_back(value);
        moveUp((int)items.size() - 1);
    }

    T pop() {
        T smallest = items[0]; // Call only when the heap is not empty.
        items[0] = items.back();
        items.pop_back();

        if (!items.empty()) {
            moveDown(0);
        }

        return smallest;
    }
};

} // namespace gp
