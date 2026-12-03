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
    dist_ = g.computeAllPairsShortestPaths();
    computeLAndK(dist_, L0, cfg_.K);

    while (centerCount <= V) {
        auto centers = kCenters(g, dist_, centerCount);
        float radius = computeRadius(centers, dist_, cfg_.rad);
        localLayout(g, dist_, radius);

        // noise(g, centers, dist_, V);

        if (centerCount > V / ratio) {
            break;
        }
        centerCount *= ratio;
    }
}

void HarellKoren::noise(Graph& g, const std::vector<NodeIndex>& centers,
                        const std::vector<std::vector<float>>& dist, std::size_t V) {
    std::random_device rd;

    std::mt19937 gen(rd());
    std::uniform_real_distribution<float> rand(0.0f, 1.0f);

    for (NodeIndex v = 0; v < V; ++v) {
        float minDist = std::numeric_limits<float>::infinity();
        std::optional<NodeIndex> bestCenter;
        for (NodeIndex c : centers) {
            if (dist[v][c] < minDist) {
                minDist = dist[v][c];
                bestCenter = c;
            }
        }
        if (bestCenter) {
            g.nodes[v].x = g.nodes[*bestCenter].x + rand(gen);
            g.nodes[v].y = g.nodes[*bestCenter].y + rand(gen);
        }
    }
}
void HarellKoren::localLayout(Graph& g, const std::vector<std::vector<float>>& dist, float radius) {
    const std::size_t V = g.nodes.size();
    const std::size_t iterationCount = static_cast<std::size_t>(std::max(0, cfg_.maxIter)) * V;
    auto neighborhoods = computeKNeighborhoods(g, dist, radius);

    BinHeap<NodeEnergy> heap(V);

    for (NodeIndex v = 0; v < V; ++v) {
        auto deltaEn = computeDeltaK(g, v, dist, neighborhoods[v]);
        heap.push(deltaEn);
    }

    for (std::size_t iter = 0; iter < iterationCount; ++iter) {

        if (heap.empty())
            break;

        const auto &top = heap.top();
        const NodeIndex m = top.node;
        float oldX = g.nodes[m].x;
        float oldY = g.nodes[m].y;

        float hxx = 0.0f, hyy = 0.0f, hxy = 0.0f;
        float dxE = top.dx;
        float dyE = top.dy;

        for (NodeIndex i : neighborhoods[m]) {
            if (i == m)
                continue;

            float dx = g.nodes[m].x - g.nodes[i].x;
            float dy = g.nodes[m].y - g.nodes[i].y;
            float dx2 = dx * dx;
            float dy2 = dy * dy;
            float d = sqrtf(dx2 + dy2);
            d = std::max(d, EPSILON);

            float lMi = L_[m][i];
            float kMi = K_[m][i];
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

        g.nodes[m].x += deltaX;
        g.nodes[m].y += deltaY;

        auto nodeM = heap.get(m);
        nodeM.dx = 0.0f;
        nodeM.dy = 0.0f;

        auto computeContribution = [&](float dx, float dy, float k, float l,
                                       float d) -> std::pair<float, float> {
            float dist = std::sqrt(dx * dx + dy * dy);
            dist = std::max(dist, EPSILON);
            float factor = 2.0f * k * (1.0f - (l * d) / dist);
            return {factor * dx, factor * dy};
        };

        for (NodeIndex u : neighborhoods[m]) {
            if (u == m)
                continue;

            auto nodeU = heap.get(u);

            float kUm = K_[u][m];
            float lUm = L_[u][m];
            float dUm = dist[u][m];

            auto [dxOldU, dyOldU] =
                computeContribution(g.nodes[u].x - oldX, g.nodes[u].y - oldY, kUm, lUm, dUm);
            nodeU.dx -= dxOldU;
            nodeU.dy -= dyOldU;

            auto [dxNewU, dyNewU] = computeContribution(g.nodes[u].x - g.nodes[m].x,
                                                            g.nodes[u].y - g.nodes[m].y, kUm, lUm, dUm);
            nodeU.dx += dxNewU;
            nodeU.dy += dyNewU;

            nodeU.energy = sqrtf(nodeU.dx * nodeU.dx + nodeU.dy * nodeU.dy);
            nodeU.node = u;
            heap.update(u, nodeU);

            auto [dxM, dyM] = computeContribution(g.nodes[m].x - g.nodes[u].x, g.nodes[m].y - g.nodes[u].y,
                                                    K_[m][u], L_[m][u], dist[m][u]);
            nodeM.dx += dxM;
            nodeM.dy += dyM;
        }

        nodeM.energy = sqrtf(nodeM.dx * nodeM.dx + nodeM.dy * nodeM.dy);
        heap.update(m, nodeM);
    }
}
NodeEnergy HarellKoren::computeDeltaK(const Graph& g, NodeIndex v, const std::vector<std::vector<float>>& dist,
                                      const std::vector<NodeIndex>& neighborhood) {

    float dxE = 0.0f;
    float dyE = 0.0f;
    for (NodeIndex u : neighborhood) {
        if (u == v)
            continue;

        float dx = g.nodes[v].x - g.nodes[u].x;
        float dy = g.nodes[v].y - g.nodes[u].y;
        float d = sqrtf(dx * dx + dy * dy);
        d = std::max(d, EPSILON);

        float lVu = L_[v][u];
        float kVu = K_[v][u];
        float dVu = dist[v][u];

        dxE += 2 * kVu * dx * (1 - (lVu * dVu) / d);
        dyE += 2 * kVu * dy * (1 - (lVu * dVu) / d);
    }
    auto delta = sqrtf(dxE * dxE + dyE * dyE);
    auto nodeEn = NodeEnergy{delta, dxE, dyE, v};
    return nodeEn;
}

std::vector<std::vector<NodeIndex>>
HarellKoren::computeKNeighborhoods(const Graph& g, const std::vector<std::vector<float>>& dist, float k) {
    const std::size_t V = g.nodes.size();
    std::vector<std::vector<NodeIndex>> neighborhoods(V);

    for (NodeIndex v = 0; v < V; ++v) {
        for (NodeIndex u = 0; u < V; ++u) {
            if (v != u && dist[v][u] < k) {
                neighborhoods[v].push_back(u);
            }
        }
    }
    return neighborhoods;
}
std::vector<NodeIndex> HarellKoren::kCenters(const Graph& g, const std::vector<std::vector<float>>& dist,
                                            std::size_t k) {
    const std::size_t n = g.nodes.size();
    k = std::min(k, n);
    if (k == 0) {
        return {};
    }
    std::vector<NodeIndex> centers;
    centers.reserve(k);

    std::vector<float> distMin(n, std::numeric_limits<float>::max());

    centers.push_back(0);
    for (NodeIndex i = 0; i < n; ++i)
        distMin[i] = dist[i][0];

    while (centers.size() < k) {
        std::optional<NodeIndex> farNode;
        float distMax = -std::numeric_limits<float>::infinity();

        for (NodeIndex i = 0; i < n; ++i) {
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

float HarellKoren::computeRadius(const std::vector<NodeIndex>& centers, const std::vector<std::vector<float>>& dist,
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

std::vector<float>
HarellKoren::computeEnergyDeltaAllNodes(Graph& g, const std::vector<std::vector<float>>& d,
                                        const std::vector<std::vector<NodeIndex>>& neighborhoods) {
    const std::size_t V = g.nodes.size();
    std::vector<float> nodeEnergy(V);
    for (NodeIndex m = 0; m < V; ++m) {
        float em = 0.0f;
        float dxE = 0.0f;
        float dyE = 0.0f;
        for (NodeIndex i : neighborhoods[m]) {
            if (m == i) {
                continue;
            }
            float dx = g.nodes[m].x - g.nodes[i].x;
            float dy = g.nodes[m].y - g.nodes[i].y;

            float dist = sqrtf(dx * dx + dy * dy);
            dist = std::max(dist, EPSILON);

            float lMi = L_[m][i];
            float kMi = K_[m][i];
            float dMi = d[m][i];

            dxE += 2 * kMi * dx * (1 - (lMi * dMi) / dist);
            dyE += 2 * kMi * dy * (1 - (lMi * dMi) / dist);
        }
        em = sqrtf(dxE * dxE + dyE * dyE);
        nodeEnergy[m] = em;
    }
    return nodeEnergy;
}
