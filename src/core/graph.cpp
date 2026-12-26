#include "graph.hpp"
#include <algorithm>
#include <iostream>
#include <stdexcept>

void Graph::reserve(std::size_t nodes, std::size_t edges) {
    if (nodes > maxNodes || edges > maxEdges)
        throw std::length_error("Graph exceeds index range");

    nodes_.reserve(nodes);
    outgoing_.reserve(nodes);
    if (directed_)
        incoming_.reserve(nodes);
    idToIndex_.reserve(nodes);
    edges_.reserve(edges);
}

void Graph::clear() {
    nodes_.clear();
    outgoing_.clear();
    incoming_.clear();
    edges_.clear();
    idToIndex_.clear();
}

std::optional<NodeIdx> Graph::findNode(NodeId id) const {
    if (auto it = idToIndex_.find(id); it != idToIndex_.end())
        return it->second;
    return std::nullopt;
}

bool Graph::hasEdge(NodeIdx from, NodeIdx to) const {
    if (!hasNode(from) || !hasNode(to))
        return false;

    return std::ranges::contains(neighbors(from), to, &AdjEntry::to);
}

bool Graph::hasEdgeById(NodeId from, NodeId to) const {
    const auto u = findNode(from);
    const auto v = findNode(to);
    return u && v && hasEdge(*u, *v);
}

NodeIdx Graph::addNode(NodeId id) {
    if (auto idx = findNode(id))
        return *idx;

    if (nodeCount() >= maxNodes)
        throw std::length_error("Maximum node count exceeded");

    const NodeIdx idx = static_cast<NodeIdx>(nodeCount());

    nodes_.push_back({id});
    outgoing_.emplace_back();
    if (directed_)
        incoming_.emplace_back();
    idToIndex_[id] = idx;

    return idx;
}

EdgeIdx Graph::addEdgeById(NodeId from, NodeId to, float weight) {
    const auto u = addNode(from);
    const auto v = addNode(to);
    return addEdge(u, v, weight);
}

EdgeIdx Graph::addEdge(NodeIdx from, NodeIdx to, float weight) {
    if (!hasNode(from) || !hasNode(to))
        throw std::out_of_range("Invalid edge endpoint index");
    if (edgeCount() >= maxEdges)
        throw std::length_error("Maximum edge count exceeded");

    const EdgeIdx idx = static_cast<EdgeIdx>(edgeCount());

    edges_.push_back({from, to, weight});
    outgoing_[from].push_back({to, idx});

    if (directed_)
        incoming_[to].push_back({from, idx});
    else
        outgoing_[to].push_back({from, idx});

    return idx;
}

void printGraph(const Graph& g) {
    std::cout << "Graph Summary: " << g.nodeCount() << " nodes, " << g.edgeCount() << " edges\n\n";
    for (NodeIdx i = 0; i < g.nodeCount(); ++i) {
        const auto& [id, pos] = g.node(i);
        std::cout << "Node " << id << " ( " << pos.x << ", " << pos.y << ") -> ";
        const auto neighbors = g.neighbors(i);
        if (neighbors.empty())
            std::cout << "(none)";
        for (const auto& entry : neighbors)
            std::cout << g.nodeId(entry.to) << ' ';
        std::cout << '\n';
    }
    std::cout << '\n';
}
