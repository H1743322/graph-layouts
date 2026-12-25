#include "graph.hpp"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <iostream>
#include <random>
#include <stdexcept>

void Graph::reserve(std::size_t nodes, std::size_t edges) {
    if (nodes > maxNodes || edges > maxEdges)
        throw std::length_error("Graph exceeds index range");

    nodes_.reserve(nodes);
    adj_.reserve(nodes);
    idToIndex_.reserve(nodes);
    edges_.reserve(edges);
}

void Graph::clear() {
    nodes_.clear();
    adj_.clear();
    edges_.clear();
    idToIndex_.clear();
}

std::optional<NodeIdx> Graph::findNode(NodeId id) const {
    if (auto it = idToIndex_.find(id); it != idToIndex_.end())
        return it->second;
    return std::nullopt;
}

bool Graph::hasEdge(NodeIdx src, NodeIdx dst) const {
    return std::ranges::contains(neighbors(src), dst, &AdjEntry::dst);
}

NodeIdx Graph::addNode(NodeId id) {
    if (auto idx = findNode(id))
        return *idx;

    assert(nodeCount() < maxNodes);
    const NodeIdx idx = static_cast<NodeIdx>(nodeCount());

    nodes_.push_back({id});
    adj_.emplace_back();
    idToIndex_[id] = idx;

    return idx;
}

EdgeIdx Graph::addEdgeById(NodeId src, NodeId dst, float weight) {
    const auto u = addNode(src);
    const auto v = addNode(dst);
    return addEdge(u, v, weight);
}

EdgeIdx Graph::addEdge(NodeIdx src, NodeIdx dst, float weight) {
    assert(src < nodeCount() && dst < nodeCount());
    assert(edgeCount() < maxEdges);
    const EdgeIdx idx = static_cast<EdgeIdx>(edgeCount());

    edges_.push_back({src, dst, weight});
    adj_[src].push_back({dst, idx});

    if (!directed_)
        adj_[dst].push_back({src, idx});

    return idx;
}

void Graph::print() const {
    std::cout << "Graph Summary: " << nodeCount() << " nodes, " << edgeCount() << " edges\n\n";
    for (NodeIdx i = 0; i < nodeCount(); ++i) {
        const auto& [id, pos] = nodes_[i];
        std::cout << "Node " << id << " ( " << pos.x << ", " << pos.y << ") -> ";
        if (adj_[i].empty())
            std::cout << "(none)";
        for (const auto& entry : adj_[i])
            std::cout << nodes_[entry.dst].id << ' ';
        std::cout << '\n';
    }
    std::cout << '\n';
}

void Graph::randomizePos(float w, float h) {
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_real_distribution<float> distX(-w / 2.0f, w / 2.0f);
    std::uniform_real_distribution<float> distY(-h / 2.0f, h / 2.0f);
    for (auto& n : nodes_) {
        n.pos = {distX(gen), distY(gen)};
    }
}

void Graph::gridLayout(float width, float height, int cols) {
    if (empty())
        return;

    if (cols <= 0)
        cols = static_cast<int>(std::ceil(std::sqrt(nodeCount())));

    const auto columns = static_cast<NodeIdx>(cols);
    const auto rows = 1 + (nodeCount() - 1) / columns;
    const float cellWidth = width / columns;
    const float cellHeight = height / rows;

    for (NodeIdx i = 0; i < nodeCount(); ++i) {
        const auto row = i / columns;
        const auto col = i % columns;
        nodes_[i].pos = {(col + 0.5f) * cellWidth - width / 2,
                         (row + 0.5f) * cellHeight - height / 2};
    }
}
