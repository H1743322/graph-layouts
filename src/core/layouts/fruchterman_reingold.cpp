#include "fruchterman_reingold.hpp"
#include <algorithm>
#include <cmath>
#include <vector>

void FruchtermanReingold::computeRepulsiveForces(const Graph& graph, std::vector<Vec2>& forces,
                                               float k) const {
    const auto V = graph.nodeCount();
    for (NodeIdx i = 0; i < V; ++i) {
        for (NodeIdx j = 0; j < V; ++j) {
            if (i == j) {
                continue;
            }

            const Vec2 delta = graph.position(i) - graph.position(j);
            const float dist = std::sqrt(std::max(delta.lengthSquared(), EPSILON));
            const float force = fr(dist, k);
            forces[i] += (delta / dist) * force;
        }
    }
}

void FruchtermanReingold::computeAttractiveForces(const Graph& graph, std::vector<Vec2>& forces,
                                                float k) const {
    for (NodeIdx i = 0; i < graph.nodeCount(); ++i) {
        for (const auto& edge : graph.neighbors(i)) {
            const Vec2 delta = graph.position(i) - graph.position(edge.dst);
            const float dist = std::sqrt(std::max(delta.lengthSquared(), EPSILON));
            const float force = fa(dist, k);
            forces[i] -= (delta / dist) * force;
        }
    }
}

void FruchtermanReingold::updatePositions(Graph& g, const std::vector<Vec2>& forces,
                                         float temperature) const {
    for (NodeIdx i = 0; i < g.nodeCount(); ++i) {
        const float disp = std::sqrt(forces[i].lengthSquared());
        if (disp > EPSILON) {
            const float step = std::min(disp, temperature);
            g.position(i) += (forces[i] / disp) * step;
        }
    }
}

void FruchtermanReingold::apply(Graph& g) {
    const auto V = g.nodeCount();
    if (V == 0 || cfg_.width <= 0.0f || cfg_.height <= 0.0f) {
        return;
    }

    const float area = cfg_.width * cfg_.height;
    const float k = cfg_.C * std::sqrt(area / static_cast<float>(V));
    if (!std::isfinite(k) || k <= 0.0f) {
        return;
    }

    float T = cfg_.width / 10.0f;
    std::vector<Vec2> forces(V);
    for (int iter = 0; iter < cfg_.maxIter; ++iter) {
        std::ranges::fill(forces, Vec2{});
        computeRepulsiveForces(g, forces, k);
        computeAttractiveForces(g, forces, k);
        updatePositions(g, forces, T);
        T = cool(T);
    }
}
