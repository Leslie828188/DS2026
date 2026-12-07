#include "b_tree.hpp"
#include "binary_tree.hpp"
#include "dictionary.hpp"
#include "linear.hpp"
#include "matrix_graph.hpp"
#include "priority_queue.hpp"
#include "red_black_tree.hpp"
#include "search_tree.hpp"
#include "sort.hpp"

#include <algorithm>
#include <array>
#include <cassert>
#include <iostream>
#include <map>
#include <random>
#include <set>
#include <string>
#include <vector>

namespace {

void linear() {
    mystl::Vector<std::string> words;
    words.push_back("alpha");
    words.push_back(words[0]);
    assert(words.size() == 2 && words[1] == "alpha");
    auto copy = words;
    copy[0] = "beta";
    auto moved = std::move(copy);
    assert(moved[0] == "beta" && words[0] == "alpha" && copy.empty());

    mystl::List<int> list;
    list.push_back(2);
    list.push_front(1);
    list.push_back(3);
    assert(list.front() == 1 && list.back() == 3 && list.size() == 3);
    assert(list.pop_back() == 3 && list.pop_front() == 1 && list.pop_front() == 2);
    assert(list.empty());
    mystl::Queue<int> queue;
    mystl::Stack<int> stack;
    for (int i = 0; i < 32; ++i) {
        queue.push(i);
        stack.push(i);
    }
    for (int i = 0; i < 32; ++i) {
        assert(queue.pop() == i);
        assert(stack.pop() == 31 - i);
    }
    assert(queue.empty() && stack.empty());

    mystl::Bitmap bits;
    for (unsigned i = 0; i < 35; ++i) bits.push(i % 3 == 0);
    assert(bits.size() == 35 && bits.byte_size() == 5);
    for (unsigned i = 0; i < 35; ++i) assert(bits.test(i) == (i % 3 == 0));
    try {
        bits.test(35);
        assert(false);
    } catch (const std::out_of_range&) {
    }
}

void trees_and_heaps() {
    using Tree = mystl::BinaryTree<int>;
    auto tree = Tree::make_node(2, Tree::make_node(1), Tree::make_node(3));
    std::vector<int> order;
    Tree::inorder(tree.get(), [&order](int val) { order.push_back(val); });
    assert((order == std::vector<int>{1, 2, 3}));

    std::mt19937 random(2026);
    mystl::BinaryHeap<int> binary;
    mystl::LeftistHeap<int> first, second;
    std::multiset<int> expected;
    for (std::size_t i = 0; i < 2000; ++i) {
        const int value = static_cast<int>(random() % 512);
        binary.push(value);
        (i % 2 ? first : second).push(value);
        expected.insert(value);
    }
    first.merge(second);
    assert(first.size() == expected.size() && second.empty());
    for (int val : expected) {
        assert(binary.top() == val && first.top() == val);
        assert(binary.pop() == val && first.pop() == val);
    }
    assert(binary.empty() && first.empty());
}

template<class Tree>
void search_tree(Tree& tree) {
    std::set<int> expected;
    for (int round = 0; round < 4; ++round) {
        for (int i = -100; i < 100; ++i) {
            const int key = round % 2 ? i : -i;
            assert(tree.insert(key) == expected.insert(key).second);
        }
        std::mt19937 random(2026 + round);
        for (unsigned i = 0; i < 5000; ++i) {
            const int key = static_cast<int>(random() % 401) - 200;
            switch (random() % 3) {
                case 0: assert(tree.insert(key) == expected.insert(key).second); break;
                case 1: assert(tree.erase(key) == (expected.erase(key) == 1)); break;
                case 2: assert(tree.contains(key) == (expected.count(key) == 1)); break;
            }
            assert(tree.size() == expected.size());
        }
        for (int i = -200; i <= 200; ++i) {
            assert(tree.contains(i) == (expected.count(i) == 1));
        }
        for (const auto key : expected) assert(tree.erase(key));
        expected.clear();
        assert(tree.size() == 0);
    }
}

template<class Tree>
void balanced_tree() {
    Tree tree;
    search_tree(tree);
    assert(tree.valid());
    std::mt19937 random(173);
    for (unsigned i = 0; i < 6000; ++i) {
        const int key = static_cast<int>(random() % 1000);
        if (random() & 1u) tree.insert(key);
        else tree.erase(key);
        assert(tree.valid());
    }
}

template<class Dictionary>
void check_dictionary(Dictionary& dictionary) {
    std::map<int, std::string> expected;
    std::mt19937 random(1207);
    for (unsigned i = 0; i < 8000; ++i) {
        const int key = static_cast<int>(random() % 1001) - 500;
        const auto value = std::to_string(i);
        switch (random() % 3) {
            case 0: assert(dictionary.insert_or_assign(key, value) ==
                           expected.insert_or_assign(key, value).second); break;
            case 1: assert(dictionary.erase(key) == (expected.erase(key) == 1)); break;
            case 2: {
                const auto* actual = dictionary.find(key);
                const auto wanted = expected.find(key);
                assert(actual ? wanted != expected.end() && *actual == wanted->second
                              : wanted == expected.end());
                break;
            }
        }
        assert(dictionary.size() == expected.size());
    }
    for (const auto& entry : expected) {
        const auto* actual = dictionary.find(entry.first);
        assert(actual && *actual == entry.second);
    }
}

void dictionary() {
    auto collisions = [](int) { return std::size_t{8}; };
    mystl::HashTable<int, std::string, decltype(collisions)> table(collisions);
    mystl::SkipList<int, std::string> skip;
    check_dictionary(table);
    check_dictionary(skip);
}

void graph() {
    mystl::MatrixGraph graph(5);
    graph.add_road(0, 1, 5);
    graph.add_road(0, 3, 1);
    graph.add_road(3, 1, 1);
    graph.add_road(1, 2, 1);
    const auto bfs = graph.bfs(0, 2);
    assert(bfs.distance == 6 && bfs.vertices.size() == 3 && bfs.vertices[1] == 1);
    const auto shortest = graph.dijkstra(0, 2);
    assert(shortest.distance == 3 && shortest.vertices.size() == 4 && shortest.vertices[1] == 3);
    graph.set_open(1, 3, false);
    assert(graph.dijkstra(0, 2).distance == 6 && graph.dijkstra(2, 0).distance == 6);
    graph.set_open(3, 1, true);
    assert(graph.dijkstra(2, 0).distance == 3);
    assert(graph.dijkstra(4, 4).vertices.size() == 1 && !graph.bfs(4, 0).reachable());
}

void sorting() {
    using V = mystl::Vector<int>;
    using L = std::less<int>;
    using Sort = mystl::SortCounts (*)(V&, L);
    const std::array<Sort, 5> sorts{
        mystl::insertion_sort<int, L>, mystl::shell_sort<int, L>, mystl::quick_sort<int, L>,
        mystl::merge_sort<int, L>, mystl::heap_sort<int, L>
    };
    std::mt19937 random(42);
    for (std::size_t count = 0; count < 180; ++count) {
        V values;
        std::vector<int> expected;
        for (std::size_t i = 0; i < count; ++i) {
            const int value = static_cast<int>(random() % 101) - 50;
            values.push_back(value);
            expected.push_back(value);
        }
        std::sort(expected.begin(), expected.end());
        for (const auto algorithm : sorts) {
            auto trial = values;
            algorithm(trial, L{});
            assert(trial.size() == count && std::equal(trial.begin(), trial.end(), expected.begin()));
        }
    }
}

}

int main() {
    linear();
    trees_and_heaps();
    balanced_tree<mystl::BstSet<int>>();
    balanced_tree<mystl::AvlSet<int>>();
    balanced_tree<mystl::RedBlackSet<int>>();
    balanced_tree<mystl::BTreeSet<int, 2>>();
    balanced_tree<mystl::BTreeSet<int, 3>>();
    mystl::SplaySet<int> splay;
    search_tree(splay);
    splay.insert(1);
    splay.insert(4);
    assert(splay.contains(1) && *splay.root_key() == 1);
    dictionary();
    graph();
    sorting();
    std::cout << "mystl 验证通过\n";
}
