#pragma once

#include <cstddef>
#include <functional>
#include <memory>
#include <utility>

namespace mystl {

// A left-leaning red-black tree represents each 3-node by a left red link.
template<class T, class Less = std::less<T>>
class RedBlackSet {
    struct Node;
    using Link = std::unique_ptr<Node>;
    struct Node {
        T key;
        Link left;
        Link right;
        bool red = true;
    };

    Link root_;
    Less less_;
    std::size_t size_ = 0;

    static bool red(const Link& node) { return node && node->red; }

    static void rotate_left(Link& node) {
        auto next = std::move(node->right);
        node->right = std::move(next->left);
        next->red = node->red;
        node->red = true;
        next->left = std::move(node);
        node = std::move(next);
    }

    static void rotate_right(Link& node) {
        auto next = std::move(node->left);
        node->left = std::move(next->right);
        next->red = node->red;
        node->red = true;
        next->right = std::move(node);
        node = std::move(next);
    }

    static void flip(Link& node) {
        node->red = !node->red;
        node->left->red = !node->left->red;
        node->right->red = !node->right->red;
    }

    static void repair(Link& node) {
        if (red(node->right) && !red(node->left)) rotate_left(node);
        if (red(node->left) && red(node->left->left)) rotate_right(node);
        if (red(node->left) && red(node->right)) flip(node);
    }

    static void give_left(Link& node) {
        flip(node);
        if (red(node->right->left)) {
            rotate_right(node->right);
            rotate_left(node);
            flip(node);
        }
    }

    static void give_right(Link& node) {
        flip(node);
        if (red(node->left->left)) {
            rotate_right(node);
            flip(node);
        }
    }

    bool equal(const T& a, const T& b) const { return !less_(a, b) && !less_(b, a); }

    bool add(Link& node, const T& key) {
        if (!node) {
            node.reset(new Node{key, {}, {}, true});
            return true;
        }
        bool inserted;
        if (less_(key, node->key)) inserted = add(node->left, key);
        else if (less_(node->key, key)) inserted = add(node->right, key);
        else return false;
        repair(node);
        return inserted;
    }

    static Link take_min(Link& node) {
        if (!node->left) return std::move(node);
        if (!red(node->left) && !red(node->left->left)) give_left(node);
        auto first = take_min(node->left);
        repair(node);
        return first;
    }

    void remove(Link& node, const T& key) {
        if (less_(key, node->key)) {
            if (!red(node->left) && !red(node->left->left)) give_left(node);
            remove(node->left, key);
        } else {
            if (red(node->left)) rotate_right(node);
            if (equal(key, node->key) && !node->right) {
                node.reset();
                return;
            }
            if (!red(node->right) && !red(node->right->left)) give_right(node);
            if (equal(key, node->key)) {
                auto successor = take_min(node->right);
                successor->left = std::move(node->left);
                successor->right = std::move(node->right);
                successor->red = node->red;
                node = std::move(successor);
            } else {
                remove(node->right, key);
            }
        }
        repair(node);
    }

    int check(const Link& node, const T* lower, const T* upper, std::size_t& seen) const {
        if (!node) return 0;
        if ((lower && !less_(*lower, node->key)) || (upper && !less_(node->key, *upper)) ||
            red(node->right) || (node->red && red(node->left))) return -1;
        ++seen;
        const int left = check(node->left, lower, &node->key, seen);
        const int right = check(node->right, &node->key, upper, seen);
        return left >= 0 && left == right ? left + (node->red ? 0 : 1) : -1;
    }

public:
    explicit RedBlackSet(Less less = Less{}) : less_(std::move(less)) {}
    std::size_t size() const noexcept { return size_; }

    bool contains(const T& key) const {
        auto* node = root_.get();
        while (node) {
            if (less_(key, node->key)) node = node->left.get();
            else if (less_(node->key, key)) node = node->right.get();
            else return true;
        }
        return false;
    }

    bool insert(const T& key) {
        if (!add(root_, key)) return false;
        root_->red = false;
        ++size_;
        return true;
    }

    bool erase(const T& key) {
        if (!contains(key)) return false;
        if (!red(root_->left) && !red(root_->right)) root_->red = true;
        remove(root_, key);
        if (root_) root_->red = false;
        --size_;
        return true;
    }

    bool valid() const {
        std::size_t seen = 0;
        return !red(root_) && check(root_, nullptr, nullptr, seen) >= 0 && seen == size_;
    }
};

}
