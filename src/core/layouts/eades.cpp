#include "eades.hpp"
#include <algorithm>
#include <cmath>
#include <vector>

void Eades::apply(Graph& g) {
    const auto V = g.nodeCount();

    std::vector<NodeIdx> adjacent(V, V);
    std::vector<std::vector<NodeIdx>> incoming;
    std::vector<Vec2> forces(V);

    if (g.isDirected()) {
        incoming.resize(V);

        for (NodeIdx i = 0; i < V; ++i) {
            for (const auto& e : g.neighbors(i)) {
                incoming[e.dst].push_back(i);
            }
        }
    }

    for (int iter = 0; iter < cfg_.maxIter; ++iter) {
        std::ranges::fill(forces, Vec2{});

        // Repulsive forces
        for (size_t i = 0; i < V; ++i) {

            for (const auto& e : g.neighbors(i)) {
                adjacent[e.dst] = i;
            }
            if (g.isDirected()) {
                for (NodeIdx j : incoming[i]) {
                    adjacent[j] = i;
                }
            }
            for (size_t j = i + 1; j < V; ++j) {
                if (adjacent[j] == i) {
                    continue;
                }
                const Vec2 delta = g.position(i) - g.position(j);
                const float dist = std::sqrt(std::max(delta.lengthSquared(), EPSILON));
                const Vec2 force = (delta / dist) * repelForce(dist);
                forces[i] += force;
                forces[j] -= force;
            }

            // Attractive forces
            for (const auto& edge : g.neighbors(i)) {
                const Vec2 delta = g.position(i) - g.position(edge.dst);
                const float dist = std::sqrt(std::max(delta.lengthSquared(), EPSILON));
                forces[i] -= (delta / dist) * attractForce(dist);
            }
        }

        // Update positions
        for (NodeIdx i = 0; i < V; ++i) {
            g.position(i) += forces[i] * cfg_.c4;
        }
    }
}

float Eades::repelForce(float d) {
    d = std::max(d, EPSILON);
    return cfg_.c3 / (d * d);
}

float Eades::attractForce(float d) {
    d = std::max(d, EPSILON);
    return cfg_.c1 * std::log(d / cfg_.c2);
}
