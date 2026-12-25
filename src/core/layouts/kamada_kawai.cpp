#include "kamada_kawai.hpp"
#include "graph_algorithms.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <limits>
#include <numbers>
#include <print>
#include <vector>

void KamadaKawai::initialize(Graph& g) const {
    size_t V = g.nodeCount();
    if (V < 2)
        return;

    const float L0 = std::max(cfg_.width, cfg_.height) / 2.0f;
    const float radius = L0 / 2.0f;
    const float angleStep = 2.0f * std::numbers::pi_v<float> / static_cast<float>(V);

    for (NodeIdx i = 0; i < V; ++i) {
        const float angle = angleStep * static_cast<float>(i);
        g.position(i) = {radius * std::cos(angle), radius * std::sin(angle)};
    }
}

void KamadaKawai::apply(Graph& g) {
    size_t V = g.nodeCount();
    if (V < 2)
        return;

    float L0 = std::max(cfg_.width, cfg_.height) / 2;
    const auto dist = allPairsShortestPaths(g);
    computeLAndK(dist, L0, cfg_.K);
    auto initEn = computeEnergy(g);

    for (int iter = 0; iter < cfg_.maxIter; ++iter) {

        // PERF: dont always copy
        // just return value and index
        auto nodeEnergy = computeEnergyAllNodes(g);

        auto maxEnergyIt = std::max_element(nodeEnergy.begin(), nodeEnergy.end());
        const auto maxEnergyNode = static_cast<NodeIdx>(maxEnergyIt - nodeEnergy.begin());

        if (*maxEnergyIt <= EPSILON) {
            break;
        }

        for (int innerIter = 0; innerIter < cfg_.maxInnerIter; ++innerIter) {
            float hxx = 0.0f;
            float hyy = 0.0f;
            float hxy = 0.0f;
            Vec2 gradient;
            for (size_t i = 0; i < V; ++i) {
                if (i == maxEnergyNode)
                    continue;

                const auto [dx, dy] = g.position(maxEnergyNode) - g.position(i);
                const float dx2 = dx * dx;
                const float dy2 = dy * dy;
                const float dist = std::max(std::sqrt(dx2 + dy2), EPSILON);
                const float lMi = L_[maxEnergyNode][i];
                const float kMi = K_[maxEnergyNode][i];

                float dist3 = dist * dist * dist;
                hxx += kMi * (1 - (lMi * dy2) / dist3);
                hyy += kMi * (1 - (lMi * dx2) / dist3);
                hxy += kMi * ((lMi * dx * dy) / dist3);

                gradient.x += kMi * (dx - ((lMi * dx) / dist));
                gradient.y += kMi * (dy - ((lMi * dy) / dist));
            }

            if (std::hypot(gradient.x, gradient.y) <= EPSILON) {
                break;
            }

            const float det = hxx * hyy - hxy * hxy;
            g.position(maxEnergyNode) += {
                (-gradient.x * hyy + gradient.y * hxy) / det,
                (gradient.x * hxy - gradient.y * hxx) / det};
        }
    }
    auto finalEn = computeEnergy(g);
    std::println(stderr, "[layout] Kamada-Kawai energy {:.6g} -> {:.6g}", initEn, finalEn);
}

float KamadaKawai::computeEnergy(const Graph& g) const {
    size_t V = g.nodeCount();
    float energy = 0.0f;
    for (size_t m = 0; m < V; ++m) {
        for (size_t i = 0; i < V; ++i) {
            if (m <= i) {
                continue;
            }
            const Vec2 offset = g.position(m) - g.position(i);
            const float dist = std::max(std::sqrt(offset.lengthSquared()), EPSILON);
            const float length = L_[m][i];
            const float stiffness = K_[m][i];
            const float delta = dist - length;
            energy += 0.5f * stiffness * delta * delta;
        }
    }
    return energy;
}
std::vector<float> KamadaKawai::computeEnergyAllNodes(const Graph& g) const {
    size_t V = g.nodeCount();
    std::vector<float> nodeEnergy(V);
    for (size_t m = 0; m < V; ++m) {
        Vec2 gradient;
        for (size_t i = 0; i < V; ++i) {
            if (m == i) {
                continue;
            }
            const Vec2 offset = g.position(m) - g.position(i);
            const float dist = std::max(std::sqrt(offset.lengthSquared()), EPSILON);
            const float length = L_[m][i];
            const float stiffness = K_[m][i];
            gradient += (offset - (offset * length) / dist) * stiffness;
        }
        nodeEnergy[m] = std::sqrt(gradient.lengthSquared());
    }
    return nodeEnergy;
}

void KamadaKawai::computeLAndK(const std::vector<std::vector<float>>& dist, float L0, float k) {
    size_t V = dist.size();
    L_.assign(V, std::vector<float>(V, 0.0f));
    K_.assign(V, std::vector<float>(V, 0.0f));

    float maxDist = 0.0f;
    for (size_t i = 0; i < V; ++i)
        for (size_t j = 0; j < V; ++j)
            if (dist[i][j] < std::numeric_limits<float>::infinity())
                maxDist = std::max(maxDist, dist[i][j]);

    for (size_t i = 0; i < V; ++i)
        for (size_t j = 0; j < V; ++j) {
            if (i == j)
                continue;
            if (!std::isfinite(dist[i][j])) {
                L_[i][j] = L0;
                K_[i][j] = 0.0f;
            } else {
                L_[i][j] = L0 * dist[i][j] / maxDist;
                L_[i][j] *= cfg_.lengthScale;
                K_[i][j] = k / (dist[i][j] * dist[i][j]);
            }
        }
}
