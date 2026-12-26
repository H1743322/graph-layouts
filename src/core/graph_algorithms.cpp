#include "graph_algorithms.hpp"
#include <algorithm>
#include <cmath>
#include <functional>
#include <limits>
#include <queue>
#include <stdexcept>

static Distances bfs(const Graph& g, NodeIdx src, std::vector<NodeIdx>& queue) {
    if (!g.hasNode(src))
        throw std::out_of_range("Invalid source node");

    Distances dist(g.nodeCount(), std::numeric_limits<float>::infinity());
    dist[src] = 0.0f;
    queue.clear();
    queue.push_back(src);

    for (std::size_t head = 0; head < queue.size(); ++head) {
        const NodeIdx u = queue[head];
        for (const auto& entry : g.neighbors(u)) {
            const NodeIdx v = entry.to;
            if (std::isfinite(dist[v]))
                continue;

            dist[v] = dist[u] + 1.0f;
            queue.push_back(v);
        }
    }
    return dist;
}

Distances bfs(const Graph& g, NodeIdx src) {
    std::vector<NodeIdx> queue;
    return bfs(g, src, queue);
}

Distances dijkstra(const Graph& g, NodeIdx src) {
    if (!g.hasNode(src))
        throw std::out_of_range("Invalid source node");

    Distances dist(g.nodeCount(), std::numeric_limits<float>::infinity());
    dist[src] = 0.0f;

    using Item = std::pair<float, NodeIdx>;
    std::priority_queue<Item, std::vector<Item>, std::greater<>> queue;
    queue.emplace(0.0f, src);

    while (!queue.empty()) {
        const auto [d, u] = queue.top();
        queue.pop();

        if (d > dist[u])
            continue;

        for (const auto& [v, edge] : g.neighbors(u)) {
            const float weight = g.edge(edge).weight;
            if (!std::isfinite(weight) || weight < 0)
                throw std::invalid_argument("Dijkstra requires finite, nonnegative edge weights");
            const float candidate = d + weight;
            if (candidate < dist[v]) {
                dist[v] = candidate;
                queue.emplace(candidate, v);
            }
        }
    }
    return dist;
}

DistanceMatrix allPairsShortestPaths(const Graph& g) {
    DistanceMatrix distances(g.nodeCount());
    const bool unitWeights =
        std::ranges::all_of(g.edges(), [](const Edge& edge) { return edge.weight == 1.0f; });

    std::vector<NodeIdx> queue;
    if (unitWeights)
        queue.reserve(g.nodeCount());

    for (NodeIdx src = 0; src < g.nodeCount(); ++src) {
        distances[src] = unitWeights ? bfs(g, src, queue) : dijkstra(g, src);
    }
    return distances;
}

std::vector<std::vector<NodeIdx>> connectedComponents(const Graph& g) {
    std::vector<std::vector<NodeIdx>> components;
    std::vector<bool> visited(g.nodeCount());
    for (NodeIdx src = 0; src < g.nodeCount(); ++src) {
        if (visited[src])
            continue;

        auto& component = components.emplace_back();
        auto visit = [&](NodeIdx v) {
            if (!visited[v]) {
                visited[v] = true;
                component.push_back(v);
            }
        };

        visit(src);
        for (std::size_t i = 0; i < component.size(); ++i) {
            const NodeIdx u = component[i];
            for (const auto& entry : g.neighbors(u))
                visit(entry.to);
            if (g.isDirected()) {
                for (const auto& entry : g.inNeighbors(u))
                    visit(entry.to);
            }
        }
    }
    return components;
}
