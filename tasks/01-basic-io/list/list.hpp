#pragma once

#include <utility>

#include <unused.hpp>

class List {
  public:
    List(const List&) = delete;
    List& operator=(const List&) = delete;

    List(List&& other) : List() {
        Swap(other);
    }

    List& operator=(List&& other) {
        List tmp{std::move(other)};
        Swap(tmp);
        return *this;
    }

    List() {
        head_.next = &head_;
        head_.prev = &head_;
    }

    ~List() {
        Clear();
    }

    void PushBack(int value) {
        Node* n = new Node(value);
        Node* pos = &head_;
        n->next = pos;
        n->prev = pos->prev;
        pos->prev->next = n;
        pos->prev = n;
    }

    void PushFront(int value) {
        Node* n = new Node(value);
        Node* pos = head_.next;
        n->next = pos;
        n->prev = pos->prev;
        pos->prev->next = n;
        pos->prev = n;
    }

    void PopBack() {
        Node* n = head_.prev;
        n->prev->next = &head_;
        head_.prev = n->prev;
        delete n;
    }

    void PopFront() {
        Node* n = head_.next;
        n->next->prev = &head_;
        head_.next = n->next;
        delete n;
    }

    int& Back() {
        return head_.prev->value;
    }

    int& Front() {
        return head_.next->value;
    }

    bool IsEmpty() const {
        return head_.next == &head_;
    }

    void Swap(List& other) {
        if (this == &other) {
            return;
        }

        const bool a_empty = IsEmpty();
        const bool b_empty = other.IsEmpty();

        if (a_empty && b_empty) {

            return;
        } else if (a_empty && !b_empty) {
            head_.next = other.head_.next;
            head_.prev = other.head_.prev;
            head_.next->prev = &head_;
            head_.prev->next = &head_;
            other.head_.next = &other.head_;
            other.head_.prev = &other.head_;
        } else if (!a_empty && b_empty) {
            other.head_.next = head_.next;
            other.head_.prev = head_.prev;
            other.head_.next->prev = &other.head_;
            other.head_.prev->next = &other.head_;
            head_.next = &head_;
            head_.prev = &head_;
        } else {
            std::swap(head_.next, other.head_.next);
            std::swap(head_.prev, other.head_.prev);
            head_.next->prev = &head_;
            head_.prev->next = &head_;
            other.head_.next->prev = &other.head_;
            other.head_.prev->next = &other.head_;
        }
    }

    void Clear() {
        Node* cur = head_.next;
        while (cur != &head_) {
            Node* nxt = cur->next;
            delete cur;
            cur = nxt;
        }
        head_.next = &head_;
        head_.prev = &head_;
    }

    void Splice(List& other) {
        if (this == &other || other.IsEmpty()) {
            return;
        }
        Node* first = other.head_.next;
        Node* last = other.head_.prev;

        head_.prev->next = first;
        first->prev = head_.prev;

        last->next = &head_;
        head_.prev = last;

        other.head_.next = &other.head_;
        other.head_.prev = &other.head_;
    }

    template <class F>
    void ForEachElement(F&& f) const {
        for (Node* cur = head_.next; cur != &head_; cur = cur->next) {
            f(static_cast<const int&>(cur->value));
        }
    }

  private:
    struct Node {
        Node* prev = nullptr;
        Node* next = nullptr;
        int value = 0;
        Node() = default;
        Node(int v) : value(v) {};
    };

    Node head_{};
};
