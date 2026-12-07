#pragma once

#include "vector.hpp"

#include <functional>
#include <memory>
#include <stdexcept>
#include <utility>

namespace mystl {

// Before(a, b) is true when a should leave the queue before b.
template<class T, class Before = std::less<T>>
class BinaryHeap {
    Vector<T> values_;
    Before before_;

public:
    explicit BinaryHeap(Before before = Before{}) : before_(std::move(before)) {}

    bool empty() const noexcept { return values_.empty(); }
    std::size_t size() const noexcept { return values_.size(); }

    const T& top() const {
        if (empty()) throw std::out_of_range("empty heap");
        return values_[0];
    }

    void push(T value) {
        values_.push_back(std::move(value));
        std::size_t child = size() - 1;
        while (child > 0) {
            auto parent = (child - 1) / 2;
            if (!before_(values_[child], values_[parent])) break;
            std::swap(values_[child], values_[parent]);
            child = parent;
        }
    }

    T pop() {
        if (empty()) throw std::out_of_range("empty heap");
        T result = std::move(values_[0]);
        if (size() > 1) values_[0] = std::move(values_.back());
        values_.pop_back();

        std::size_t parent = 0;
        while (parent < size() / 2) {
            auto child = parent * 2 + 1;
            const auto right = child + 1;
            if (right < size() && before_(values_[right], values_[child])) child = right;
            if (!before_(values_[child], values_[parent])) break;
            std::swap(values_[child], values_[parent]);
            parent = child;
        }
        return result;
    }
};

template<class T, class Before = std::less<T>>
class LeftistHeap {
    struct Node;
    using Link = std::unique_ptr<Node>;

    struct Node {
        T value;
        std::size_t rank = 1;
        Link left;
        Link right;
    };

    Link root_;
    std::size_t size_ = 0;
    Before before_;

    static std::size_t rank(const Link& link) { return link ? link->rank : 0; }

    Link join(Link first, Link second) {
        if (!first) return second;
        if (!second) return first;
        if (before_(second->value, first->value)) first.swap(second);
        first->right = join(std::move(first->right), std::move(second));
        if (rank(first->left) < rank(first->right)) first->left.swap(first->right);
        first->rank = 1 + rank(first->right);
        return first;
    }

public:
    explicit LeftistHeap(Before before = Before{}) : before_(std::move(before)) {}

    bool empty() const noexcept { return !root_; }
    std::size_t size() const noexcept { return size_; }

    const T& top() const {
        if (empty()) throw std::out_of_range("empty leftist heap");
        return root_->value;
    }

    void push(T value) {
        Link leaf(new Node{std::move(value), 1, {}, {}});
        root_ = join(std::move(root_), std::move(leaf));
        ++size_;
    }

    // Both heaps must use the same ordering.
    void merge(LeftistHeap& other) {
        if (this == &other) return;
        root_ = join(std::move(root_), std::move(other.root_));
        size_ += std::exchange(other.size_, 0);
    }

    T pop() {
        if (empty()) throw std::out_of_range("empty leftist heap");
        T result = std::move(root_->value);
        auto old_root = std::move(root_);
        root_ = join(std::move(old_root->left), std::move(old_root->right));
        --size_;
        return result;
    }
};

}
