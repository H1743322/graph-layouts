#pragma once

#include "vec2.hpp"
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <span>
#include <unordered_map>
#include <vector>

using NodeId = std::int32_t;
using NodeIdx = std::uint32_t;
using EdgeIdx = std::uint32_t;

struct Node {
    NodeId id;
    Vec2 pos{};
};

struct Edge {
    NodeIdx src;
    NodeIdx dst;
    float weight = 1.0f;
};

struct AdjEntry {
    NodeIdx dst;
    EdgeIdx edge;
};

class Graph {
  public:
    explicit Graph(bool directed = false) : directed_(directed) {}

    void reserve(std::size_t nodes, std::size_t edges);
    void clear();
    NodeIdx addNode(NodeId id);
    EdgeIdx addEdge(NodeIdx src, NodeIdx dst, float weight = 1.0f);
    EdgeIdx addEdgeById(NodeId src, NodeId dst, float weight = 1.0f);

    bool isDirected() const noexcept { return directed_; }
    bool empty() const noexcept { return nodes_.empty(); }
    std::size_t nodeCount() const noexcept { return nodes_.size(); }
    std::size_t edgeCount() const noexcept { return edges_.size(); }
    std::optional<NodeIdx> findNode(NodeId id) const;
    bool hasNode(NodeId id) const { return idToIndex_.contains(id); }
    bool hasEdge(NodeIdx src, NodeIdx dst) const;

    const Node& node(NodeIdx idx) const { return nodes_.at(idx); }
    NodeId nodeId(NodeIdx idx) const { return node(idx).id; }
    Vec2& position(NodeIdx idx) { return nodes_.at(idx).pos; }
    const Vec2& position(NodeIdx idx) const { return node(idx).pos; }
    const Edge& edge(EdgeIdx idx) const { return edges_.at(idx); }
    std::span<const Node> nodes() const noexcept { return nodes_; }
    std::span<const Edge> edges() const noexcept { return edges_; }
    std::span<const AdjEntry> neighbors(NodeIdx idx) const { return adj_.at(idx); }
    std::size_t degree(NodeIdx idx) const { return neighbors(idx).size(); }

    void dijkstra(NodeIdx src, std::vector<float>& dist) const;
    std::vector<std::vector<float>> computeAllPairsShortestPaths() const;
    void print() const;
    void randomizePos(float w, float h);
    void gridLayout(float width, float height, int cols = 0);

  private:
    static constexpr auto maxNodes = std::numeric_limits<NodeIdx>::max();
    static constexpr auto maxEdges = std::numeric_limits<EdgeIdx>::max();

    bool directed_;
    std::vector<Node> nodes_;
    std::vector<Edge> edges_;
    std::vector<std::vector<AdjEntry>> adj_;
    std::unordered_map<NodeId, NodeIdx> idToIndex_;
};
