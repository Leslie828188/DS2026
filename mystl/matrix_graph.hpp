#pragma once

#include "linear.hpp"

#include <cstdint>
#include <limits>
#include <stdexcept>

namespace mystl {

class MatrixGraph {
public:
    using Distance = std::uint64_t;
    using Vertex = std::size_t;
    static constexpr Distance infinity = std::numeric_limits<Distance>::max();

    struct Route {
        Vector<Vertex> vertices;
        Distance distance = 0;

        bool reachable() const noexcept { return !vertices.empty(); }
    };

private:
    // Zero means no road. A negative weight denotes a closed road.
    Vector<int> weights_;
    std::size_t order_;

    static std::size_t cells(std::size_t order) {
        if (order && order > std::numeric_limits<std::size_t>::max() / order) {
            throw std::length_error("graph matrix capacity");
        }
        return order * order;
    }

    void check(Vertex v) const {
        if (v >= order_) throw std::out_of_range("vertex index");
    }

    int& weight(Vertex from, Vertex to) { return weights_[from * order_ + to]; }
    int weight(Vertex from, Vertex to) const { return weights_[from * order_ + to]; }

    Route restore(Vertex start, Vertex goal, const Vector<Vertex>& predecessor) const {
        Route route;
        if (predecessor[goal] == order_) return route;
        Stack<Vertex> reversed;
        for (Vertex v = goal; v != start; v = predecessor[v]) reversed.push(v);
        route.vertices.push_back(start);
        while (!reversed.empty()) {
            const auto next = reversed.pop();
            route.distance += static_cast<Distance>(weight(route.vertices.back(), next));
            route.vertices.push_back(next);
        }
        return route;
    }

public:
    explicit MatrixGraph(std::size_t order) : weights_(cells(order), 0), order_(order) {}

    void add_road(Vertex from, Vertex to, int meters) {
        check(from);
        check(to);
        if (from == to || meters <= 0 || weight(from, to) != 0) {
            throw std::invalid_argument("道路重复、端点相同或距离非正");
        }
        weight(from, to) = weight(to, from) = meters;
    }

    void set_open(Vertex from, Vertex to, bool open) {
        check(from);
        check(to);
        auto& road = weight(from, to);
        if (road == 0) throw std::invalid_argument("两地点之间没有直接道路");
        if ((road > 0) != open) road = -road;
        weight(to, from) = road;
    }

    Route bfs(Vertex start, Vertex goal) const {
        check(start);
        check(goal);
        Vector<Vertex> predecessor(order_, order_);
        Queue<Vertex> frontier;
        predecessor[start] = start;
        frontier.push(start);
        while (!frontier.empty() && predecessor[goal] == order_) {
            const auto current = frontier.pop();
            for (Vertex next = 0; next < order_; ++next) {
                if (weight(current, next) <= 0 || predecessor[next] != order_) continue;
                predecessor[next] = current;
                frontier.push(next);
            }
        }
        return restore(start, goal, predecessor);
    }

    Route dijkstra(Vertex start, Vertex goal) const {
        check(start);
        check(goal);
        Vector<Vertex> predecessor(order_, order_);
        Vector<bool> fixed(order_, false);
        Vector<Distance> best(order_, infinity);
        predecessor[start] = start;
        best[start] = 0;

        for (std::size_t step = 0; step < order_; ++step) {
            Vertex current = order_;
            Distance closest = infinity;
            for (Vertex v = 0; v < order_; ++v) {
                if (!fixed[v] && best[v] < closest) {
                    closest = best[v];
                    current = v;
                }
            }
            if (current == order_ || current == goal) break;
            fixed[current] = true;
            for (Vertex next = 0; next < order_; ++next) {
                const int road = weight(current, next);
                if (road <= 0 || fixed[next]) continue;
                const auto candidate = closest + static_cast<Distance>(road);
                if (candidate < best[next]) {
                    best[next] = candidate;
                    predecessor[next] = current;
                }
            }
        }
        return restore(start, goal, predecessor);
    }
};

}
