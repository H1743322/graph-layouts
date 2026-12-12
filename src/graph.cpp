#include "graph.hpp"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <limits>
#include <queue>
#include <random>
#include <vector>

NodeIdx Graph::addNode(int id) {
    auto it = idToIndex.find(id);
    if (it != idToIndex.end())
        return it->second;

    const NodeIdx index = nodes.size();
    nodes.emplace_back(Node{id});

    adj.emplace_back();
    idToIndex[id] = index;

    return index;
}

void Graph::addEdge(int src, int dest, float weight) {
    const NodeIdx srcIdx = addNode(src);
    const NodeIdx destIdx = addNode(dest);

    auto& reverse = adj[destIdx];
    const size_t slots = srcIdx == destIdx ? 2 : 1;
    if (!directed && reverse.capacity() - reverse.size() < slots) {
        reverse.reserve(reverse.size() + std::max(reverse.size(), slots));
    }

    adj[srcIdx].push_back({destIdx, weight});
    if (!directed) {
        reverse.push_back({srcIdx, weight, true});
    }
}

std::vector<int> Graph::getNeighbords(const int n) {
    std::vector<int> neighborIds;
    const NodeIdx idx = idToIndex.at(n);
    for (const auto& edge : adj[idx]) {
        int node = nodes[edge.dst].id;
        neighborIds.push_back(node);
    }
    return neighborIds;
}
std::size_t Graph::getEdgeCount() const {
    std::size_t count = 0;
    for (const auto& neighbors : adj) {
        count += neighbors.size();
    }
    return directed ? count : count / 2;
}

void Graph::print() {
    std::cout << "Graph Summary: " << nodes.size() << " nodes, " << getEdgeCount() << " edges\n\n";

    for (size_t i = 0; i < nodes.size(); ++i) {
        const Node& n = nodes[i];
        std::cout << "Node " << n.id << " ( " << n.pos.x << ", " << n.pos.y << ") -> ";

        if (adj[i].empty()) {
            std::cout << "(none)";
        } else {
            for (const auto& edge : adj[i]) {
                auto& dst = nodes[edge.dst];
                std::cout << dst.id << " ";
            }
        }

        std::cout << "\n";
    }

    std::cout << std::endl;
}

// FIXME: move to layout
void Graph::randomizePos(float w, float h) {
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_real_distribution<float> distX(-w / 2.0f, w / 2.0f);
    std::uniform_real_distribution<float> distY(-h / 2.0f, h / 2.0f);
    for (auto& n : nodes) {
        n.pos = {distX(gen), distY(gen)};
    }
}

// FIXME: move to layout
void Graph::gridLayout(float width, float height, int cols) {
    const std::size_t nodeCount = nodes.size();
    if (nodeCount == 0)
        return;

    const std::size_t columns = cols > 0
        ? static_cast<std::size_t>(cols)
        : static_cast<std::size_t>(std::ceil(std::sqrt(static_cast<double>(nodeCount))));
    const std::size_t rows = 1 + (nodeCount - 1) / columns;

    const float cellWidth = width / static_cast<float>(columns);
    const float cellHeight = height / static_cast<float>(rows);

    for (NodeIdx i = 0; i < nodeCount; ++i) {
        const auto row = static_cast<float>(i / columns);
        const auto col = static_cast<float>(i % columns);

        nodes[i].pos = {col * cellWidth - width / 2 + cellWidth / 2,
                             row * cellHeight - height / 2 + cellHeight / 2};
    }
}

void Graph::dijkstra(NodeIdx src, std::vector<float>& dist) {
    std::fill(dist.begin(), dist.end(), std::numeric_limits<float>::infinity());
    dist[src] = 0.0f;

    using PQItem = std::pair<float, NodeIdx>;
    std::priority_queue<PQItem, std::vector<PQItem>, std::greater<>> pq;
    pq.push({0.0f, src});

    while (!pq.empty()) {
        auto [d, u] = pq.top();
        pq.pop();

        if (d > dist[u])
            continue;

        for (const auto& neighbor : adj[u]) {
            const NodeIdx v = neighbor.dst;
            float alt = dist[u] + neighbor.weight;

            if (alt < dist[v]) {
                dist[v] = alt;
                pq.push({alt, v});
            }
        }
    }
}

std::vector<std::vector<float>> Graph::computeAllPairsShortestPaths() {
    size_t V = nodes.size();
    std::vector<std::vector<float>> allPairs(V,
                                             std::vector<float>(V, std::numeric_limits<float>::infinity()));

    const bool unitWeights = std::all_of(adj.begin(), adj.end(), [](const auto& neighbors) {
        return std::all_of(neighbors.begin(), neighbors.end(), [](const NodeAdj& edge) {
            return edge.weight == 1.0f;
        });
    });

    std::vector<NodeIdx> queue;
    queue.reserve(V);
    for (NodeIdx i = 0; i < V; ++i) {
        auto& dist = allPairs[i];
        if (!unitWeights) {
            dijkstra(i, dist);
            continue;
        }

        queue.clear();
        queue.push_back(i);
        dist[i] = 0.0f;

        for (std::size_t head = 0; head < queue.size(); ++head) {
            const NodeIdx u = queue[head];
            for (const auto& neighbor : adj[u]) {
                if (std::isfinite(dist[neighbor.dst]))
                    continue;
                dist[neighbor.dst] = dist[u] + 1.0f;
                queue.push_back(neighbor.dst);
            }
        }
    }

    return allPairs;
}
