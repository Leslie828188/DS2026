#pragma once

#include "vector.hpp"

#include <cstdint>
#include <functional>
#include <limits>
#include <memory>
#include <stdexcept>
#include <utility>

namespace mystl {

template<class Key, class Value, class Hash = std::hash<Key>, class Equal = std::equal_to<Key>>
class HashTable {
    struct Node;
    using Link = std::unique_ptr<Node>;
    struct Node {
        Key key;
        Value value;
        std::size_t hash;
        Link next;
    };

    Vector<Link> buckets_;
    Hash hash_;
    Equal equal_;
    std::size_t size_ = 0;

    void rehash(std::size_t count) {
        Vector<Link> next;
        next.reserve(count);
        for (std::size_t i = 0; i < count; ++i) next.emplace_back();
        for (auto& bucket : buckets_) {
            while (bucket) {
                auto node = std::move(bucket);
                bucket = std::move(node->next);
                auto& target = next[node->hash % count];
                node->next = std::move(target);
                target = std::move(node);
            }
        }
        buckets_.swap(next);
    }

    Node* find_node(const Key& key, std::size_t hash) const {
        auto* node = buckets_[hash % buckets_.size()].get();
        for (; node; node = node->next.get()) {
            if (node->hash == hash && equal_(key, node->key)) return node;
        }
        return nullptr;
    }

public:
    explicit HashTable(Hash hash = Hash{}, Equal equal = Equal{})
        : hash_(std::move(hash)), equal_(std::move(equal)) {
        rehash(7);
    }

    std::size_t size() const noexcept { return size_; }

    const Value* find(const Key& key) const {
        const auto* node = find_node(key, hash_(key));
        return node ? &node->value : nullptr;
    }

    bool insert_or_assign(Key key, Value value) {
        const auto hash = hash_(key);
        if (auto* node = find_node(key, hash)) {
            node->value = std::move(value);
            return false;
        }
        Link node(new Node{std::move(key), std::move(value), hash, {}});
        if (size_ == buckets_.size()) {
            if (size_ > (std::numeric_limits<std::size_t>::max() - 1) / 2) {
                throw std::length_error("hash table capacity");
            }
            rehash(2 * size_ + 1);
        }
        auto& head = buckets_[hash % buckets_.size()];
        node->next = std::move(head);
        head = std::move(node);
        ++size_;
        return true;
    }

    bool erase(const Key& key) {
        const auto hash = hash_(key);
        auto* link = &buckets_[hash % buckets_.size()];
        while (*link) {
            auto& node = **link;
            if (node.hash == hash && equal_(key, node.key)) {
                auto old = std::move(*link);
                *link = std::move(old->next);
                --size_;
                return true;
            }
            link = &node.next;
        }
        return false;
    }

    ~HashTable() {
        for (auto& head : buckets_) {
            while (head) {
                auto node = std::move(head);
                head = std::move(node->next);
            }
        }
    }
};

template<class Key, class Value, class Less = std::less<Key>, std::size_t Levels = 20>
class SkipList {
    static_assert(Levels >= 1 && Levels <= 32, "skip-list level bound must be 1..32");

    struct Node {
        Key key;
        Value value;
        Node* next[Levels]{};
    };

    Node* head_[Levels]{};
    std::size_t size_ = 0;
    std::uint32_t random_;
    Less less_;

    std::size_t height() {
        random_ ^= random_ << 13;
        random_ ^= random_ >> 17;
        random_ ^= random_ << 5;
        auto bits = random_;
        std::size_t layers = 1;
        while (layers < Levels && (bits & 1u) == 0) {
            ++layers;
            bits >>= 1;
        }
        return layers;
    }

    Node* predecessor(const Key& key, Node*** trail = nullptr) {
        Node* previous = nullptr;
        for (auto level = Levels; level-- > 0;) {
            auto* link = previous ? &previous->next[level] : &head_[level];
            while (*link && less_((*link)->key, key)) {
                previous = *link;
                link = &previous->next[level];
            }
            if (trail) trail[level] = link;
        }
        return previous;
    }

public:
    explicit SkipList(std::uint32_t seed = 0x6d2b79f5u, Less less = Less{})
        : random_(seed ? seed : 0x6d2b79f5u), less_(std::move(less)) {}

    SkipList(const SkipList&) = delete;
    SkipList& operator=(const SkipList&) = delete;
    ~SkipList() {
        for (auto* node = head_[0]; node;) {
            auto* next = node->next[0];
            delete node;
            node = next;
        }
    }

    std::size_t size() const noexcept { return size_; }

    const Value* find(const Key& key) const {
        const Node* previous = nullptr;
        for (auto level = Levels; level-- > 0;) {
            const Node* next = previous ? previous->next[level] : head_[level];
            while (next && less_(next->key, key)) {
                previous = next;
                next = previous->next[level];
            }
        }
        const auto* candidate = previous ? previous->next[0] : head_[0];
        return candidate && !less_(key, candidate->key) ? &candidate->value : nullptr;
    }

    bool insert_or_assign(Key key, Value value) {
        Node** trail[Levels];
        predecessor(key, trail);
        auto* candidate = *trail[0];
        if (candidate && !less_(key, candidate->key)) {
            candidate->value = std::move(value);
            return false;
        }
        auto* node = new Node{std::move(key), std::move(value), {}};
        const auto layers = height();
        for (std::size_t i = 0; i < layers; ++i) {
            node->next[i] = *trail[i];
            *trail[i] = node;
        }
        ++size_;
        return true;
    }

    bool erase(const Key& key) {
        Node** trail[Levels];
        predecessor(key, trail);
        auto* node = *trail[0];
        if (!node || less_(key, node->key)) return false;
        for (std::size_t i = 0; i < Levels && *trail[i] == node; ++i) {
            *trail[i] = node->next[i];
        }
        delete node;
        --size_;
        return true;
    }
};

}
