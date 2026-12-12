#pragma once

#include <vector>

namespace gp {

// A simple LIFO stack (Last In, First Out).
// DFS pushes a node and processes the most recently added node first.
template <class T>
class Stack {
private:
    std::vector<T> items;

public:
    bool empty() const {
        return items.empty();
    }

    int size() const {
        return (int)items.size();
    }

    void push(const T& value) {
        items.push_back(value);
    }

    const T& top() const {
        return items.back();
    }

    T pop() {
        T value = items.back();
        items.pop_back();
        return value;
    }

    void clear() {
        items.clear();
    }
};

} // namespace gp
