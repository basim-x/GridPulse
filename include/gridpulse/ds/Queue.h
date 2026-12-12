#pragma once

#include <vector>

namespace gp {

// A simple FIFO queue (First In, First Out).
// BFS adds nodes at the back and removes nodes from the front.
template <class T>
class Queue {
private:
    std::vector<T> items;
    int frontIndex = 0;

public:
    bool empty() const {
        return frontIndex >= (int)items.size();
    }

    int size() const {
        return (int)items.size() - frontIndex;
    }

    void push(const T& value) {
        items.push_back(value);
    }

    const T& front() const {
        return items[frontIndex];
    }

    T pop() {
        T value = items[frontIndex];
        frontIndex++;

        // Remove old items from the front occasionally so the vector does not grow forever.
        if (frontIndex > 32 && frontIndex * 2 >= (int)items.size()) {
            items.erase(items.begin(), items.begin() + frontIndex);
            frontIndex = 0;
        }

        return value;
    }

    void clear() {
        items.clear();
        frontIndex = 0;
    }
};

} // namespace gp
