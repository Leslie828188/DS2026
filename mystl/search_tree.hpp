#pragma once

#include <cstddef>
#include <functional>
#include <memory>
#include <utility>

namespace mystl {

namespace tree_detail {

template<class T, class Less, bool Balanced>
class OrderedTree {
    struct Node;
    using Link = std::unique_ptr<Node>;
    struct Node {
        T key;
        Link left;
        Link right;
        int height = 1;
    };

    Link root_;
    Less less_;
    std::size_t size_ = 0;

    static int height(const Link& node) { return node ? node->height : 0; }

    static void refresh(Node& node) {
        const auto left = height(node.left);
        const auto right = height(node.right);
        node.height = 1 + (left > right ? left : right);
    }

    static int balance(const Node& node) { return height(node.left) - height(node.right); }

    static void rotate_left(Link& node) {
        auto promoted = std::move(node->right);
        node->right = std::move(promoted->left);
        refresh(*node);
        promoted->left = std::move(node);
        refresh(*promoted);
        node = std::move(promoted);
    }

    static void rotate_right(Link& node) {
        auto promoted = std::move(node->left);
        node->left = std::move(promoted->right);
        refresh(*node);
        promoted->right = std::move(node);
        refresh(*promoted);
        node = std::move(promoted);
    }

    static void repair(Link& node) {
        if (!node) return;
        refresh(*node);
        if constexpr (Balanced) {
            if (balance(*node) > 1) {
                if (balance(*node->left) < 0) rotate_left(node->left);
                rotate_right(node);
            } else if (balance(*node) < -1) {
                if (balance(*node->right) > 0) rotate_right(node->right);
                rotate_left(node);
            }
        }
    }

    bool add(Link& node, const T& key) {
        if (!node) {
            node.reset(new Node{key, {}, {}, 1});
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
        if (!node->left) {
            auto first = std::move(node);
            node = std::move(first->right);
            return first;
        }
        auto first = take_min(node->left);
        repair(node);
        return first;
    }

    bool remove(Link& node, const T& key) {
        if (!node) return false;
        bool erased = true;
        if (less_(key, node->key)) {
            erased = remove(node->left, key);
        } else if (less_(node->key, key)) {
            erased = remove(node->right, key);
        } else {
            auto old = std::move(node);
            if (!old->right) {
                node = std::move(old->left);
            } else {
                node = take_min(old->right);
                node->left = std::move(old->left);
                node->right = std::move(old->right);
            }
        }
        repair(node);
        return erased;
    }

    int check(const Node* node, const T* lower, const T* upper,
              std::size_t& seen) const {
        if (!node) return 0;
        if ((lower && !less_(*lower, node->key)) || (upper && !less_(node->key, *upper))) {
            return -1;
        }
        ++seen;
        const int left = check(node->left.get(), lower, &node->key, seen);
        const int right = check(node->right.get(), &node->key, upper, seen);
        if (left < 0 || right < 0) return -1;
        if (Balanced && (left > right + 1 || right > left + 1)) return -1;
        const int expected = 1 + (left > right ? left : right);
        return expected == node->height ? expected : -1;
    }

public:
    explicit OrderedTree(Less less = Less{}) : less_(std::move(less)) {}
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
        ++size_;
        return true;
    }

    bool erase(const T& key) {
        if (!remove(root_, key)) return false;
        --size_;
        return true;
    }

    bool valid() const {
        std::size_t seen = 0;
        return check(root_.get(), nullptr, nullptr, seen) >= 0 && seen == size_;
    }
};

}

template<class T, class Less = std::less<T>>
using BstSet = tree_detail::OrderedTree<T, Less, false>;

template<class T, class Less = std::less<T>>
using AvlSet = tree_detail::OrderedTree<T, Less, true>;

template<class T, class Less = std::less<T>>
class SplaySet {
    struct Node {
        T key;
        Node* left = nullptr;
        Node* right = nullptr;
    };

    Node* root_ = nullptr;
    std::size_t size_ = 0;
    Less less_;

    static Node* rotate_left(Node* node) {
        auto* next = node->right;
        node->right = next->left;
        next->left = node;
        return next;
    }

    static Node* rotate_right(Node* node) {
        auto* next = node->left;
        node->left = next->right;
        next->right = node;
        return next;
    }

    // Separate keys smaller and larger than the target, then reassemble at the root.
    void splay(const T& key) {
        if (!root_) return;
        Node* smaller = nullptr;
        Node* larger = nullptr;
        Node** smaller_tail = &smaller;
        Node** larger_tail = &larger;
        auto* node = root_;
        while (true) {
            if (less_(key, node->key)) {
                if (!node->left) break;
                if (less_(key, node->left->key)) {
                    node = rotate_right(node);
                    if (!node->left) break;
                }
                *larger_tail = node;
                larger_tail = &node->left;
                node = node->left;
            } else if (less_(node->key, key)) {
                if (!node->right) break;
                if (less_(node->right->key, key)) {
                    node = rotate_left(node);
                    if (!node->right) break;
                }
                *smaller_tail = node;
                smaller_tail = &node->right;
                node = node->right;
            } else {
                break;
            }
        }
        *smaller_tail = node->left;
        *larger_tail = node->right;
        node->left = smaller;
        node->right = larger;
        root_ = node;
    }

    bool equal(const T& a, const T& b) const { return !less_(a, b) && !less_(b, a); }

public:
    explicit SplaySet(Less less = Less{}) : less_(std::move(less)) {}
    SplaySet(const SplaySet&) = delete;
    SplaySet& operator=(const SplaySet&) = delete;

    ~SplaySet() {
        while (root_) {
            if (root_->left) {
                root_ = rotate_right(root_);
            } else {
                auto* next = root_->right;
                delete root_;
                root_ = next;
            }
        }
    }

    std::size_t size() const noexcept { return size_; }
    const T* root_key() const { return root_ ? &root_->key : nullptr; }

    bool contains(const T& key) {
        splay(key);
        return root_ && equal(key, root_->key);
    }

    bool insert(const T& key) {
        if (contains(key)) return false;
        auto* node = new Node{key};
        if (root_ && less_(key, root_->key)) {
            node->left = root_->left;
            root_->left = nullptr;
            node->right = root_;
        } else if (root_) {
            node->right = root_->right;
            root_->right = nullptr;
            node->left = root_;
        }
        root_ = node;
        ++size_;
        return true;
    }

    bool erase(const T& key) {
        if (!contains(key)) return false;
        auto* old = root_;
        root_ = old->left;
        if (root_) {
            splay(key);
            root_->right = old->right;
        } else {
            root_ = old->right;
        }
        delete old;
        --size_;
        return true;
    }
};

}
