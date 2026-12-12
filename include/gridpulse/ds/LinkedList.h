#pragma once

#include <vector>

namespace gp {

template <class T>
class LinkedList {
private:
    struct Node {
        T value;
        Node* next;

        Node(const T& newValue) : value(newValue), next(nullptr) {}
    };

    Node* head = nullptr;
    Node* tail = nullptr;
    int listSize = 0;

public:
    LinkedList() {}

    // Make a separate copy of every node in the other list.
    LinkedList(const LinkedList& other) {
        Node* current = other.head;
        while (current != nullptr) {
            push_back(current->value);
            current = current->next;
        }
    }

    // Replace this list's contents with a separate copy of the other list.
    LinkedList& operator=(const LinkedList& other) {
        if (this == &other) {
            return *this;
        }

        clear();
        Node* current = other.head;
        while (current != nullptr) {
            push_back(current->value);
            current = current->next;
        }
        return *this;
    }

    ~LinkedList() {
        clear();
    }

    bool empty() const {
        return head == nullptr;
    }

    int size() const {
        return listSize;
    }

    void push_back(const T& value) {
        Node* newNode = new Node(value);

        if (head == nullptr) {
            head = newNode;
            tail = newNode;
        } else {
            tail->next = newNode;
            tail = newNode;
        }

        listSize++;
    }

    void push_front(const T& value) {
        Node* newNode = new Node(value);
        newNode->next = head;
        head = newNode;

        if (tail == nullptr) {
            tail = newNode;
        }

        listSize++;
    }

    const T& front() const {
        return head->value;
    }

    const T& back() const {
        return tail->value;
    }

    // Return the stored values in order for simple display and reporting.
    std::vector<T> toVector() const {
        std::vector<T> values;
        Node* current = head;

        while (current != nullptr) {
            values.push_back(current->value);
            current = current->next;
        }

        return values;
    }

    void clear() {
        Node* current = head;

        while (current != nullptr) {
            Node* nextNode = current->next;
            delete current;
            current = nextNode;
        }

        head = nullptr;
        tail = nullptr;
        listSize = 0;
    }
};

} // namespace gp
