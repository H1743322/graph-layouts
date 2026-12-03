#include "kamada_kawai.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <limits>
#include <numbers>
#include <print>
#include <vector>

void KamadaKawai::initialize(Graph& g) const {
    size_t V = g.nodes.size();
    if (V < 2)
        return;

    const float L0 = std::max(cfg_.width, cfg_.height) / 2.0f;
    const float radius = L0 / 2.0f;
    const float angleStep = 2.0f * std::numbers::pi_v<float> / static_cast<float>(V);

    for (NodeIndex i = 0; i < V; ++i) {
        const float angle = angleStep * static_cast<float>(i);
        g.nodes[i].x = radius * std::cos(angle);
        g.nodes[i].y = radius * std::sin(angle);
    }
}

void KamadaKawai::apply(Graph& g) {
    size_t V = g.nodes.size();
    if (V < 2)
        return;

    float L0 = std::max(cfg_.width, cfg_.height) / 2;
    auto dist = g.computeAllPairsShortestPaths();
    computeLAndK(dist, L0, cfg_.K);
    auto initEn = computeEnergy(g);

    for (int iter = 0; iter < cfg_.maxIter; ++iter) {

        // PERF: dont always copy
        // just return value and index
        auto nodeEnergy = computeEnergyAllNodes(g);

        auto maxEnergyIt = std::max_element(nodeEnergy.begin(), nodeEnergy.end());
        const auto maxEnergyNode = static_cast<NodeIndex>(maxEnergyIt - nodeEnergy.begin());

        if (*maxEnergyIt <= EPSILON) {
            break;
        }

        for (int innerIter = 0; innerIter < cfg_.maxInnerIter; ++innerIter) {
            float hxx = 0.0f;
            float hyy = 0.0f;
            float hxy = 0.0f;
            float dxE = 0.0f;
            float dyE = 0.0f;
            for (size_t i = 0; i < V; ++i) {
                if (i == maxEnergyNode)
                    continue;

                float dx = g.nodes[maxEnergyNode].x - g.nodes[i].x;
                float dy = g.nodes[maxEnergyNode].y - g.nodes[i].y;
                float dx2 = dx * dx;
                float dy2 = dy * dy;
                float dist = std::sqrt(dx2 + dy2);
                dist = std::max(dist, EPSILON);

                float lMi = L_[maxEnergyNode][i];
                float kMi = K_[maxEnergyNode][i];

                float dist3 = dist * dist * dist;
                hxx += kMi * (1 - (lMi * dy2) / dist3);
                hyy += kMi * (1 - (lMi * dx2) / dist3);
                hxy += kMi * ((lMi * dx * dy) / dist3);

                dxE += kMi * (dx - ((lMi * dx) / dist));
                dyE += kMi * (dy - ((lMi * dy) / dist));
            }

            if (std::hypot(dxE, dyE) <= EPSILON) {
                break;
            }

            const float det = hxx * hyy - hxy * hxy;
            const float deltaX = (-dxE * hyy + dyE * hxy) / det;
            const float deltaY = (dxE * hxy - dyE * hxx) / det;

            g.nodes[maxEnergyNode].x += deltaX;
            g.nodes[maxEnergyNode].y += deltaY;
        }
    }
    auto finalEn = computeEnergy(g);
    std::println(stderr, "[layout] Kamada-Kawai energy {:.6g} -> {:.6g}", initEn, finalEn);
}

float KamadaKawai::computeEnergy(Graph& g) {
    size_t V = g.nodes.size();
    std::vector<float> nodeEnergy(V);
    float energy = 0.0f;
    for (size_t m = 0; m < V; ++m) {
        for (size_t i = 0; i < V; ++i) {
            if (m <= i) {
                continue;
            }
            float dx = g.nodes[m].x - g.nodes[i].x;
            float dy = g.nodes[m].y - g.nodes[i].y;

            float dist = std::sqrt(dx * dx + dy * dy);
            dist = std::max(dist, EPSILON);

            float delta = dist - L_[m][i];
            energy += 0.5f * K_[m][i] * delta * delta;
        }
    }
    return energy;
}
std::vector<float> KamadaKawai::computeEnergyAllNodes(Graph& g) {
    size_t V = g.nodes.size();
    std::vector<float> nodeEnergy(V);
    for (size_t m = 0; m < V; ++m) {
        float em = 0.0f;
        float dxE = 0.0f;
        float dyE = 0.0f;
        for (size_t i = 0; i < V; ++i) {
            if (m == i) {
                continue;
            }
            float dx = g.nodes[m].x - g.nodes[i].x;
            float dy = g.nodes[m].y - g.nodes[i].y;

            float dist = std::sqrt(dx * dx + dy * dy);
            dist = std::max(dist, EPSILON);

            float lMi = L_[m][i];
            float kMi = K_[m][i];
            dxE += kMi * (dx - ((lMi * dx) / dist));
            dyE += kMi * (dy - ((lMi * dy) / dist));
        }
        em = std::sqrt(dxE * dxE + dyE * dyE);
        nodeEnergy[m] = em;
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
