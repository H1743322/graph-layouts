#include "walshaw.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <print>

// TODO: coarsening
void Walshaw::apply(Graph& g) {

    const size_t V = g.nodes.size();
    if (V == 0) {
        return;
    }
    float A = cfg_.width * cfg_.height;
    float K = cfg_.C * std::sqrt(A / static_cast<float>(V));
    float T = K;
    R_ = 20 * K;

    bool converged = 0;
    int iter = 0;

    while (!converged && iter < cfg_.maxIter) {

        converged = 1;
        for (size_t i = 0; i < V; i++) {
            Vec2& pos = g.nodes[i].pos;
            Vec2 force;

            // Repulsive
            for (size_t j = 0; j < V; j++) {
                if (i == j)
                    continue;

                const Vec2 delta = g.nodes[j].pos - pos;
                const float dist = std::sqrt(delta.lengthSquared() + EPSILON);
                force += (delta / dist) * fr(dist, 1.0f, cfg_.C, K);
            }

            // Attractive
            for (const auto& edge : g.adj[i]) {
                const Vec2 delta = g.nodes[edge.dst].pos - pos;
                const float dist = std::sqrt(delta.lengthSquared() + EPSILON);
                force += (delta / dist) * fa(dist, K);
            }

            const Vec2 oldPos = pos;
            const float disp = std::sqrt(force.lengthSquared() + EPSILON);
            const float step = std::min(disp, T);
            pos += (force / disp) * step;
            const float dist =
                std::sqrt(std::max((oldPos - pos).lengthSquared(), EPSILON));

            if (dist > K * cfg_.tol)
                converged = 0;
        }
        iter++;
        T = cool(T);
    }
    std::println(stderr, "[layout] Walshaw {} (iterations={})", converged ? "converged" : "stopped", iter);
}
