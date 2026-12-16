#include "graph_algorithms.hpp"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <functional>
#include <limits>
#include <queue>

static void bfs(const Graph& g, NodeIdx src, Distances& dist, std::vector<NodeIdx>& queue) {
    assert(src < g.nodeCount());

    dist.assign(g.nodeCount(), std::numeric_limits<float>::infinity());
    dist[src] = 0.0f;
    queue.clear();
    queue.push_back(src);

    for (std::size_t head = 0; head < queue.size(); ++head) {
        const NodeIdx u = queue[head];
        for (const auto& entry : g.neighbors(u)) {
            const NodeIdx v = entry.dst;
            if (std::isfinite(dist[v]))
                continue;

            dist[v] = dist[u] + 1.0f;
            queue.push_back(v);
        }
    }
}

void bfs(const Graph& g, NodeIdx src, Distances& dist) {
    std::vector<NodeIdx> queue;
    bfs(g, src, dist, queue);
}

void dijkstra(const Graph& g, NodeIdx src, Distances& dist) {
    assert(src < g.nodeCount());

    dist.assign(g.nodeCount(), std::numeric_limits<float>::infinity());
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
            const float candidate = d + g.edge(edge).weight;
            if (candidate < dist[v]) {
                dist[v] = candidate;
                queue.emplace(candidate, v);
            }
        }
    }
}

DistanceMatrix allPairsShortestPaths(const Graph& g) {
    DistanceMatrix distances(g.nodeCount());
    const bool unitWeights =
        std::ranges::all_of(g.edges(), [](const Edge& edge) { return edge.weight == 1.0f; });

    std::vector<NodeIdx> queue;
    if (unitWeights)
        queue.reserve(g.nodeCount());

    for (NodeIdx src = 0; src < g.nodeCount(); ++src) {
        if (unitWeights)
            bfs(g, src, distances[src], queue);
        else
            dijkstra(g, src, distances[src]);
    }
    return distances;
}

std::vector<std::vector<NodeIdx>> connectedComponents(const Graph& g) {
    std::vector<std::vector<NodeIdx>> incoming;
    if (g.isDirected()) {
        incoming.resize(g.nodeCount());
        for (const auto& edge : g.edges())
            incoming[edge.dst].push_back(edge.src);
    }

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
                visit(entry.dst);
            if (g.isDirected()) {
                for (NodeIdx v : incoming[u])
                    visit(v);
            }
        }
    }
    return components;
}
