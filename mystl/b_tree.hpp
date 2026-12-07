#pragma once

#include <cstddef>
#include <functional>
#include <memory>
#include <utility>

namespace mystl {

template<class T, std::size_t Degree = 3, class Less = std::less<T>>
class BTreeSet {
    static_assert(Degree >= 2, "B-tree minimum degree must be at least two");
    static constexpr std::size_t capacity = 2 * Degree - 1;
    struct Node;
    using Link = std::unique_ptr<Node>;

    struct Node {
        bool leaf;
        std::size_t used = 0;
        T keys[capacity]{};
        Link children[capacity + 1];

        explicit Node(bool is_leaf) : leaf(is_leaf) {}
    };

    Link root_;
    Less less_;
    std::size_t size_ = 0;

    std::size_t slot(const Node& node, const T& key) const {
        std::size_t i = 0;
        while (i < node.used && less_(node.keys[i], key)) ++i;
        return i;
    }

    bool matches(const Node& node, std::size_t i, const T& key) const {
        return i < node.used && !less_(key, node.keys[i]);
    }

    static void split(Node& parent, std::size_t i) {
        auto& left = *parent.children[i];
        auto right = std::make_unique<Node>(left.leaf);
        right->used = Degree - 1;
        for (std::size_t j = 0; j < right->used; ++j) {
            right->keys[j] = std::move(left.keys[Degree + j]);
        }
        if (!left.leaf) {
            for (std::size_t j = 0; j < Degree; ++j) {
                right->children[j] = std::move(left.children[Degree + j]);
            }
        }
        for (auto j = parent.used; j > i; --j) {
            parent.keys[j] = std::move(parent.keys[j - 1]);
            parent.children[j + 1] = std::move(parent.children[j]);
        }
        parent.keys[i] = std::move(left.keys[Degree - 1]);
        parent.children[i + 1] = std::move(right);
        left.used = Degree - 1;
        ++parent.used;
    }

    void add(Node& node, const T& key) {
        auto i = slot(node, key);
        if (node.leaf) {
            for (auto j = node.used; j > i; --j) node.keys[j] = std::move(node.keys[j - 1]);
            node.keys[i] = key;
            ++node.used;
        } else {
            if (node.children[i]->used == capacity) {
                split(node, i);
                if (less_(node.keys[i], key)) ++i;
            }
            add(*node.children[i], key);
        }
    }

    static void borrow_left(Node& parent, std::size_t i) {
        auto& child = *parent.children[i];
        auto& left = *parent.children[i - 1];
        for (auto j = child.used; j > 0; --j) child.keys[j] = std::move(child.keys[j - 1]);
        if (!child.leaf) {
            for (auto j = child.used + 1; j > 0; --j) {
                child.children[j] = std::move(child.children[j - 1]);
            }
            child.children[0] = std::move(left.children[left.used]);
        }
        child.keys[0] = std::move(parent.keys[i - 1]);
        parent.keys[i - 1] = std::move(left.keys[--left.used]);
        ++child.used;
    }

    static void borrow_right(Node& parent, std::size_t i) {
        auto& child = *parent.children[i];
        auto& right = *parent.children[i + 1];
        child.keys[child.used] = std::move(parent.keys[i]);
        parent.keys[i] = std::move(right.keys[0]);
        for (std::size_t j = 1; j < right.used; ++j) {
            right.keys[j - 1] = std::move(right.keys[j]);
        }
        if (!child.leaf) {
            child.children[child.used + 1] = std::move(right.children[0]);
            for (std::size_t j = 1; j <= right.used; ++j) {
                right.children[j - 1] = std::move(right.children[j]);
            }
        }
        ++child.used;
        --right.used;
    }

    static Node& combine(Node& parent, std::size_t i) {
        auto& left = *parent.children[i];
        auto right = std::move(parent.children[i + 1]);
        left.keys[left.used] = std::move(parent.keys[i]);
        for (std::size_t j = 0; j < right->used; ++j) {
            left.keys[left.used + 1 + j] = std::move(right->keys[j]);
        }
        if (!left.leaf) {
            for (std::size_t j = 0; j <= right->used; ++j) {
                left.children[left.used + 1 + j] = std::move(right->children[j]);
            }
        }
        left.used += 1 + right->used;
        for (auto j = i + 1; j < parent.used; ++j) {
            parent.keys[j - 1] = std::move(parent.keys[j]);
            parent.children[j] = std::move(parent.children[j + 1]);
        }
        --parent.used;
        return left;
    }

    static const T& extreme(const Node& node, bool last) {
        const auto* cursor = &node;
        while (!cursor->leaf) cursor = cursor->children[last ? cursor->used : 0].get();
        return cursor->keys[last ? cursor->used - 1 : 0];
    }

    void remove(Node& node, const T& key) {
        auto i = slot(node, key);
        if (matches(node, i, key)) {
            if (node.leaf) {
                for (auto j = i + 1; j < node.used; ++j) node.keys[j - 1] = std::move(node.keys[j]);
                --node.used;
            } else if (node.children[i]->used >= Degree) {
                node.keys[i] = extreme(*node.children[i], true);
                remove(*node.children[i], node.keys[i]);
            } else if (node.children[i + 1]->used >= Degree) {
                node.keys[i] = extreme(*node.children[i + 1], false);
                remove(*node.children[i + 1], node.keys[i]);
            } else {
                remove(combine(node, i), key);
            }
            return;
        }

        // Before descending, give a minimum-occupancy child one more key.
        if (node.children[i]->used < Degree) {
            if (i > 0 && node.children[i - 1]->used >= Degree) {
                borrow_left(node, i);
            } else if (i < node.used && node.children[i + 1]->used >= Degree) {
                borrow_right(node, i);
            } else {
                if (i == node.used) --i;
                combine(node, i);
            }
        }
        remove(*node.children[i], key);
    }

    bool check(const Node& node, const T* lower, const T* upper, std::size_t depth,
               std::size_t& leaf_depth, std::size_t& seen) const {
        if (node.used > capacity || node.used < (depth ? Degree - 1 : 1)) return false;
        for (std::size_t i = 0; i < node.used; ++i) {
            const T* before = i > 0 ? &node.keys[i - 1] : lower;
            if (before && !less_(*before, node.keys[i])) return false;
        }
        if (upper && !less_(node.keys[node.used - 1], *upper)) return false;
        seen += node.used;
        for (std::size_t i = 0; i <= capacity; ++i) {
            const bool active = !node.leaf && i <= node.used;
            if (active != static_cast<bool>(node.children[i])) return false;
            if (active && !check(*node.children[i], i ? &node.keys[i - 1] : lower,
                                 i < node.used ? &node.keys[i] : upper,
                                 depth + 1, leaf_depth, seen)) return false;
        }
        if (!node.leaf) return true;
        if (!leaf_depth) leaf_depth = depth + 1;
        return leaf_depth == depth + 1;
    }

public:
    explicit BTreeSet(Less less = Less{}) : less_(std::move(less)) {}
    std::size_t size() const noexcept { return size_; }

    bool contains(const T& key) const {
        auto* node = root_.get();
        while (node) {
            const auto i = slot(*node, key);
            if (matches(*node, i, key)) return true;
            node = node->children[i].get();
        }
        return false;
    }

    bool insert(const T& key) {
        if (contains(key)) return false;
        if (!root_) root_ = std::make_unique<Node>(true);
        if (root_->used == capacity) {
            auto next = std::make_unique<Node>(false);
            next->children[0] = std::move(root_);
            split(*next, 0);
            root_ = std::move(next);
        }
        add(*root_, key);
        ++size_;
        return true;
    }

    bool erase(const T& key) {
        if (!contains(key)) return false;
        remove(*root_, key);
        if (root_->used == 0) {
            auto old = std::move(root_);
            root_ = std::move(old->children[0]);
        }
        --size_;
        return true;
    }

    bool valid() const {
        if (!root_) return size_ == 0;
        std::size_t leaf_depth = 0;
        std::size_t seen = 0;
        return check(*root_, nullptr, nullptr, 0, leaf_depth, seen) && seen == size_;
    }
};

}
