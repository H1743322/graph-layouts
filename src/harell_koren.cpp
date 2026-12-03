#include "harell_koren.hpp"
#include "bin_heap.hpp"
#include <algorithm>
#include <cmath>
#include <limits>
#include <optional>
#include <random>
#include <vector>

void HarellKoren::apply(Graph& g) {
    const std::size_t V = g.nodes.size();
    if (V == 0 || cfg_.minCenter <= 0 || cfg_.ratio <= 1 || cfg_.maxIter <= 0) {
        return;
    }
    auto centerCount = static_cast<std::size_t>(cfg_.minCenter);
    const auto ratio = static_cast<std::size_t>(cfg_.ratio);

    float L0 = std::max(cfg_.width, cfg_.height) / 2;

    // PERF: not memory optimized
    const auto dist = g.computeAllPairsShortestPaths();
    computeLAndK(dist, L0, cfg_.K);

    while (centerCount <= V) {
        auto centers = kCenters(g, dist, centerCount);
        float radius = computeRadius(centers, dist, cfg_.rad);
        localLayout(g, dist, radius);

        // noise(g, centers, dist, V);

        if (centerCount > V / ratio) {
            break;
        }
        centerCount *= ratio;
    }
}

void HarellKoren::noise(Graph& g, const std::vector<NodeIdx>& centers,
                        const std::vector<std::vector<float>>& dist, std::size_t V) {
    std::random_device rd;

    std::mt19937 gen(rd());
    std::uniform_real_distribution<float> rand(0.0f, 1.0f);

    for (NodeIdx v = 0; v < V; ++v) {
        float minDist = std::numeric_limits<float>::infinity();
        std::optional<NodeIdx> bestCenter;
        for (NodeIdx c : centers) {
            if (dist[v][c] < minDist) {
                minDist = dist[v][c];
                bestCenter = c;
            }
        }
        if (bestCenter) {
            const auto center = g.nodes[*bestCenter].pos;
            g.nodes[v].pos = {center.x + rand(gen), center.y + rand(gen)};
        }
    }
}
void HarellKoren::localLayout(Graph& g, const std::vector<std::vector<float>>& dist, float radius) {
    const std::size_t V = g.nodes.size();
    const std::size_t iterationCount = static_cast<std::size_t>(std::max(0, cfg_.maxIter)) * V;
    auto neighborhoods = computeKNeighborhoods(g, dist, radius);

    BinHeap<NodeEnergy> heap(V);

    for (NodeIdx v = 0; v < V; ++v) {
        auto deltaEn = computeDeltaK(g, v, dist, neighborhoods[v]);
        heap.push(deltaEn);
    }

    for (std::size_t iter = 0; iter < iterationCount; ++iter) {

        if (heap.empty())
            break;

        const auto top = heap.top();
        const NodeIdx m = top.node;
        auto& pos = g.nodes[m].pos;
        const Vec2 oldPos = pos;

        float hxx = 0.0f, hyy = 0.0f, hxy = 0.0f;
        const auto [dxE, dyE] = top.gradient;

        for (NodeIdx i : neighborhoods[m]) {
            if (i == m)
                continue;

            const auto [dx, dy] = pos - g.nodes[i].pos;
            float dx2 = dx * dx;
            float dy2 = dy * dy;
            float d = sqrtf(dx2 + dy2);
            d = std::max(d, EPSILON);

            const float lMi = L_[m][i];
            const float kMi = K_[m][i];
            float dMi = dist[m][i];

            float dist3 = d * d * d;
            hxx += 2 * kMi * (1 - (lMi * dMi * dy2) / dist3);
            hyy += 2 * kMi * (1 - (lMi * dMi * dx2) / dist3);
            hxy += 2 * kMi * lMi * dMi * dx * dy / dist3;
        }

        float det = hxx * hyy - (hxy * hxy);
        det = std::max(std::abs(det), EPSILON);
        float deltaX = (-dxE * hyy + dyE * hxy) / det;
        float deltaY = (dxE * hxy - dyE * hxx) / det;

        pos += {deltaX, deltaY};

        auto nodeM = top;
        nodeM.gradient = {};

        auto computeContribution = [](Vec2 delta, float stiffness, float length, float graphDistance) {
            const float dist = std::max(std::sqrt(delta.lengthSquared()), EPSILON);
            const float factor = 2.0f * stiffness * (1.0f - (length * graphDistance) / dist);
            return delta * factor;
        };

        for (NodeIdx u : neighborhoods[m]) {
            if (u == m)
                continue;

            auto nodeU = heap.get(u);

            const Vec2 neighbor = g.nodes[u].pos;
            const float stiffness = K_[u][m];
            const float length = L_[u][m];
            const float graphDistance = dist[u][m];
            nodeU.gradient -= computeContribution(neighbor - oldPos, stiffness, length, graphDistance);
            nodeU.gradient += computeContribution(neighbor - pos, stiffness, length, graphDistance);

            nodeU.energy = std::sqrt(nodeU.gradient.lengthSquared());
            heap.update(u, nodeU);

            nodeM.gradient += computeContribution(pos - neighbor, K_[m][u], L_[m][u], dist[m][u]);
        }

        nodeM.energy = std::sqrt(nodeM.gradient.lengthSquared());
        heap.update(m, nodeM);
    }
}
NodeEnergy HarellKoren::computeDeltaK(const Graph& g, NodeIdx v, const std::vector<std::vector<float>>& dist,
                                      const std::vector<NodeIdx>& neighborhood) {

    Vec2 gradient;
    for (NodeIdx u : neighborhood) {
        if (u == v)
            continue;

        const Vec2 delta = g.nodes[v].pos - g.nodes[u].pos;
        const float d = std::max(std::sqrt(delta.lengthSquared()), EPSILON);

        const float length = L_[v][u];
        const float stiffness = K_[v][u];
        const float factor = 1.0f - (length * dist[v][u]) / d;

        gradient += (delta * (2.0f * stiffness)) * factor;
    }
    return {std::sqrt(gradient.lengthSquared()), gradient, v};
}

std::vector<std::vector<NodeIdx>>
HarellKoren::computeKNeighborhoods(const Graph& g, const std::vector<std::vector<float>>& dist, float k) {
    const std::size_t V = g.nodes.size();
    std::vector<std::vector<NodeIdx>> neighborhoods(V);

    for (NodeIdx v = 0; v < V; ++v) {
        for (NodeIdx u = 0; u < V; ++u) {
            if (v != u && dist[v][u] < k) {
                neighborhoods[v].push_back(u);
            }
        }
    }
    return neighborhoods;
}
std::vector<NodeIdx> HarellKoren::kCenters(const Graph& g, const std::vector<std::vector<float>>& dist,
                                            std::size_t k) {
    const std::size_t n = g.nodes.size();
    k = std::min(k, n);
    if (k == 0) {
        return {};
    }
    std::vector<NodeIdx> centers;
    centers.reserve(k);

    std::vector<float> distMin(n, std::numeric_limits<float>::max());

    centers.push_back(0);
    for (NodeIdx i = 0; i < n; ++i)
        distMin[i] = dist[i][0];

    while (centers.size() < k) {
        std::optional<NodeIdx> farNode;
        float distMax = -std::numeric_limits<float>::infinity();

        for (NodeIdx i = 0; i < n; ++i) {
            if (std::find(centers.begin(), centers.end(), i) != centers.end())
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
    }

    return centers;
}
void HarellKoren::computeLAndK(const std::vector<std::vector<float>>& dist, float L0, float k) {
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
                K_[i][j] = k / (dist[i][j] * dist[i][j]);
            }
        }
}

float HarellKoren::computeRadius(const std::vector<NodeIdx>& centers, const std::vector<std::vector<float>>& dist,
                                 float rad) {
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
