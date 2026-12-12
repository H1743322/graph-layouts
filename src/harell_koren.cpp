#include "harell_koren.hpp"
#include "bin_heap.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <limits>
#include <optional>
#include <print>
#include <random>
#include <vector>

void HarellKoren::apply(Graph& g) {
    const std::size_t V = g.nodes.size();
    if (V == 0 || cfg_.minCenter <= 0 || cfg_.ratio <= 1 || cfg_.maxIter <= 0) {
        return;
    }
    const auto overallStart = std::chrono::steady_clock::now();
    auto centerCount = std::min(static_cast<std::size_t>(cfg_.minCenter), V);
    const auto ratio = static_cast<std::size_t>(cfg_.ratio);

    float L0 = std::max(cfg_.width, cfg_.height) / 2;

    const auto apspStart = std::chrono::steady_clock::now();
    // PERF: not memory optimized
    const auto dist = g.computeAllPairsShortestPaths();

    const double apspSeconds =
        std::chrono::duration<double>(std::chrono::steady_clock::now() - apspStart).count();
    computeLAndK(dist, L0);

    double beautificationSeconds = 0.0;

    while (true) {
        auto centers = kCenters(g, dist, centerCount);
        float radius = computeRadius(centers, dist, cfg_.rad);
        const auto beautificationStart = std::chrono::steady_clock::now();
        localLayout(g, centers, dist, radius);
        beautificationSeconds +=
            std::chrono::duration<double>(std::chrono::steady_clock::now() - beautificationStart)
                .count();

        placeAroundCenters(g, centers, dist);

        if (centerCount == V) {
            break;
        }
        centerCount = centerCount > V / ratio ? V : centerCount * ratio;
    }

    const double overallSeconds =
        std::chrono::duration<double>(std::chrono::steady_clock::now() - overallStart).count();
    std::println(stderr,
                 "[layout] Harel-Koren timings: APSP={:.6f}s | "
                 "Beautification={:.6f}s | Overall={:.6f}s",
                 apspSeconds, beautificationSeconds, overallSeconds);
}

void HarellKoren::placeAroundCenters(Graph& g, const std::vector<NodeIdx>& centers,
                                     const std::vector<std::vector<float>>& dist) {
    std::vector<Vec2> centerPositions;
    centerPositions.reserve(centers.size());
    for (NodeIdx c : centers) {
        centerPositions.push_back(g.nodes[c].pos);
    }

    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_real_distribution<float> rand(0.0f, 1.0f);

    for (NodeIdx v = 0; v < g.nodes.size(); ++v) {
        float minDist = std::numeric_limits<float>::infinity();
        std::optional<std::size_t> bestCenter;
        for (std::size_t i = 0; i < centers.size(); ++i) {
            if (dist[v][centers[i]] < minDist) {
                minDist = dist[v][centers[i]];
                bestCenter = i;
            }
        }
        if (bestCenter) {
            const auto center = centerPositions[*bestCenter];
            g.nodes[v].pos = {center.x + rand(gen), center.y + rand(gen)};
        }
    }
}

void HarellKoren::localLayout(Graph& g, const std::vector<NodeIdx>& centers,
                              const std::vector<std::vector<float>>& dist, float radius) {
    const std::size_t iterationCount =
        static_cast<std::size_t>(std::max(0, cfg_.maxIter)) * centers.size();
    auto neighborhoods = computeKNeighborhoods(centers, dist, radius);

    BinHeap<NodeEnergy> heap(g.nodes.size());

    for (NodeIdx v : centers) {
        auto deltaEn = computeDeltaK(g, v, neighborhoods[v]);
        heap.push(deltaEn);
    }

    for (std::size_t iter = 0; iter < iterationCount; ++iter) {

        if (heap.empty())
            break;

        const auto top = heap.top();
        if (top.energy == 0.0f)
            break;

        const NodeIdx m = top.node;
        auto& pos = g.nodes[m].pos;
        const Vec2 oldPos = pos;

        double hxx = 0.0, hyy = 0.0, hxy = 0.0;
        double dxE = 0.0, dyE = 0.0;

        for (NodeIdx i : neighborhoods[m]) {
            if (i == m)
                continue;

            const double dx = static_cast<double>(pos.x) - g.nodes[i].pos.x;
            const double dy = static_cast<double>(pos.y) - g.nodes[i].pos.y;
            const double dx2 = dx * dx;
            const double dy2 = dy * dy;
            const double d = std::sqrt(dx2 + dy2);

            const double lMi = L_[m][i];
            const double kMi = K_[m][i];

            const double factor = 2 * kMi * (1 - lMi / d);
            dxE += factor * dx;
            dyE += factor * dy;

            const double dist3 = d * d * d;
            hxx += 2 * kMi * (1 - (lMi * dy2) / dist3);
            hyy += 2 * kMi * (1 - (lMi * dx2) / dist3);
            hxy += 2 * kMi * lMi * dx * dy / dist3;
        }

        const double det = hxx * hyy - (hxy * hxy);
        if (det == 0.0)
            continue;

        const float deltaX = static_cast<float>((-dxE * hyy + dyE * hxy) / det);
        const float deltaY = static_cast<float>((dxE * hxy - dyE * hxx) / det);

        pos += {deltaX, deltaY};

        auto nodeM = top;
        nodeM.gradient = {};

        auto computeContribution = [](Vec2 delta, float stiffness, float length) {
            const float dist = std::sqrt(delta.lengthSquared());
            const float factor = 2.0f * stiffness * (1.0f - length / dist);
            return delta * factor;
        };

        for (NodeIdx u : neighborhoods[m]) {
            if (u == m)
                continue;

            auto nodeU = heap.get(u);

            const Vec2 neighbor = g.nodes[u].pos;
            const float stiffness = K_[u][m];
            const float length = L_[u][m];
            nodeU.gradient -= computeContribution(neighbor - oldPos, stiffness, length);
            nodeU.gradient += computeContribution(neighbor - pos, stiffness, length);

            nodeU.energy = std::sqrt(nodeU.gradient.lengthSquared());
            heap.update(u, nodeU);

            nodeM.gradient += computeContribution(pos - neighbor, K_[m][u], L_[m][u]);
        }

        nodeM.energy = std::sqrt(nodeM.gradient.lengthSquared());
        heap.update(m, nodeM);
    }
}
NodeEnergy HarellKoren::computeDeltaK(const Graph& g, NodeIdx v,
                                      const std::vector<NodeIdx>& neighborhood) {

    Vec2 gradient;
    for (NodeIdx u : neighborhood) {
        if (u == v)
            continue;

        const Vec2 delta = g.nodes[v].pos - g.nodes[u].pos;
        const float d = std::sqrt(delta.lengthSquared());

        const float length = L_[v][u];
        const float stiffness = K_[v][u];
        const float factor = 1.0f - length / d;

        gradient += (delta * (2.0f * stiffness)) * factor;
    }
    return {std::sqrt(gradient.lengthSquared()), gradient, v};
}

std::vector<std::vector<NodeIdx>>
HarellKoren::computeKNeighborhoods(const std::vector<NodeIdx>& centers,
                                   const std::vector<std::vector<float>>& dist, float radius) {
    std::vector<std::vector<NodeIdx>> neighborhoods(dist.size());

    for (NodeIdx v : centers) {
        for (NodeIdx u : centers) {
            if (v != u && dist[v][u] < radius) {
                neighborhoods[v].push_back(u);
            }
        }
    }
    return neighborhoods;
}
std::vector<NodeIdx>
HarellKoren::kCenters(const Graph& g, const std::vector<std::vector<float>>& dist, std::size_t k) {
    const std::size_t n = g.nodes.size();
    k = std::min(k, n);
    if (k == 0) {
        return {};
    }
    std::vector<NodeIdx> centers;
    centers.reserve(k);

    std::vector<float> distMin(n, std::numeric_limits<float>::max());
    std::vector<bool> isCenter(n, false);

    centers.push_back(0);
    isCenter[0] = true;
    for (NodeIdx i = 0; i < n; ++i)
        distMin[i] = dist[i][0];

    while (centers.size() < k) {
        std::optional<NodeIdx> farNode;
        float distMax = -std::numeric_limits<float>::infinity();

        for (NodeIdx i = 0; i < n; ++i) {
            if (isCenter[i])
                continue;

            distMin[i] = std::min(distMin[i], dist[i][centers.back()]);

            if (distMin[i] > distMax) {
                distMax = distMin[i];
                farNode = i;
            }
        }

        if (!farNode) {
            break;
        }
        centers.push_back(*farNode);
        isCenter[*farNode] = true;
    }

    return centers;
}
void HarellKoren::computeLAndK(const std::vector<std::vector<float>>& dist, float L0) {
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
                K_[i][j] = 1.0f / (dist[i][j] * dist[i][j]);
            }
        }
}

float HarellKoren::computeRadius(const std::vector<NodeIdx>& centers,
                                 const std::vector<std::vector<float>>& dist, float rad) {
    float radius = 0.0f;
    for (size_t i = 0; i < centers.size(); ++i) {
        float minDist = std::numeric_limits<float>::max();
        for (size_t j = 0; j < centers.size(); ++j) {
            if (i == j)
                continue;
            minDist = std::min(minDist, dist[centers[i]][centers[j]]);
        }
        // FIX
        radius = std::max(radius, float(minDist) * rad);
    }
    return radius;
}
