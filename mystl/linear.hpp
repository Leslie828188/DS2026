#pragma once

#include "vector.hpp"

#include <cstdint>
#include <stdexcept>
#include <utility>

namespace mystl {

template<class T>
class List {
    struct Node {
        T value;
        Node* prev;
        Node* next;
    };

    Node* head_ = nullptr;
    Node* tail_ = nullptr;
    std::size_t size_ = 0;

    void insert(T value, bool at_front) {
        auto* node = new Node{std::move(value), at_front ? nullptr : tail_,
                             at_front ? head_ : nullptr};
        if (node->next) node->next->prev = node;
        else tail_ = node;
        if (node->prev) node->prev->next = node;
        else head_ = node;
        ++size_;
    }

    void remove(Node* node) {
        if (node->next) node->next->prev = node->prev;
        else tail_ = node->prev;
        if (node->prev) node->prev->next = node->next;
        else head_ = node->next;
        delete node;
        --size_;
    }

public:
    List() = default;
    List(const List&) = delete;
    List& operator=(const List&) = delete;
    ~List() { while (head_) remove(head_); }

    bool empty() const noexcept { return head_ == nullptr; }
    std::size_t size() const noexcept { return size_; }

    const T& front() const {
        if (empty()) throw std::out_of_range("empty list");
        return head_->value;
    }

    const T& back() const {
        if (empty()) throw std::out_of_range("empty list");
        return tail_->value;
    }

    void push_front(T value) { insert(std::move(value), true); }
    void push_back(T value) { insert(std::move(value), false); }

    T pop_front() {
        if (empty()) throw std::out_of_range("empty list");
        T value = std::move(head_->value);
        remove(head_);
        return value;
    }

    T pop_back() {
        if (empty()) throw std::out_of_range("empty list");
        T value = std::move(tail_->value);
        remove(tail_);
        return value;
    }
};

template<class T>
class Stack {
    Vector<T> values_;

public:
    bool empty() const noexcept { return values_.empty(); }
    std::size_t size() const noexcept { return values_.size(); }
    void push(T value) { values_.push_back(std::move(value)); }

    const T& top() const {
        if (empty()) throw std::out_of_range("empty stack");
        return values_.back();
    }

    T pop() {
        if (empty()) throw std::out_of_range("empty stack");
        T value = std::move(values_.back());
        values_.pop_back();
        return value;
    }
};

template<class T>
class Queue {
    List<T> values_;

public:
    bool empty() const noexcept { return values_.empty(); }
    std::size_t size() const noexcept { return values_.size(); }
    const T& front() const { return values_.front(); }
    void push(T value) { values_.push_back(std::move(value)); }
    T pop() { return values_.pop_front(); }
};

class Bitmap {
    Vector<std::uint8_t> bytes_;
    std::size_t size_ = 0;

public:
    std::size_t size() const noexcept { return size_; }
    std::size_t byte_size() const noexcept { return bytes_.size(); }

    void push(bool bit) {
        const auto offset = size_ % 8;
        if (offset == 0) bytes_.push_back(0);
        if (bit) bytes_.back() |= static_cast<std::uint8_t>(1u << (7 - offset));
        ++size_;
    }

    bool test(std::size_t i) const {
        if (i >= size_) throw std::out_of_range("bitmap bit index");
        return (bytes_[i / 8] & (1u << (7 - i % 8))) != 0;
    }
};

}
