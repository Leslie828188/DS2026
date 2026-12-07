#pragma once

#include <memory>
#include <utility>

namespace mystl {

template<class T>
class BinaryTree {
public:
    struct Node;
    using Link = std::unique_ptr<Node>;

    struct Node {
        T value;
        Link left;
        Link right;

        bool leaf() const noexcept { return !left && !right; }
    };

    static Link make_node(T value, Link left = {}, Link right = {}) {
        return Link(new Node{std::move(value), std::move(left), std::move(right)});
    }

    template<class Visit>
    static void inorder(const Node* node, const Visit& visit) {
        if (!node) return;
        inorder(node->left.get(), visit);
        visit(node->value);
        inorder(node->right.get(), visit);
    }
};

}
