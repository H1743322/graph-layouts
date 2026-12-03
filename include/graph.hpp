#pragma once

#include "vec2.hpp"
#include <cstddef>
#include <ranges>
#include <unordered_map>
#include <vector>

using NodeIdx = std::size_t;

struct Node {
    int id;
    Vec2 pos{};
};

struct NodeAdj {
    NodeIdx dst;
    float weight = 1.0f;
    bool isReverseEdge = false;
};

class Graph {

  public:
    std::vector<Node> nodes;
    std::vector<std::vector<NodeAdj>> adj;
    std::unordered_map<int, NodeIdx> idToIndex;
    bool directed = false;

    Graph(bool directed = false) : directed(directed) {}

    std::size_t getEdgeCount() const;
    auto edgesFrom(NodeIdx src) const {
        return adj[src] | std::views::filter([](const NodeAdj& edge) { return !edge.isReverseEdge; });
    }

    NodeIdx addNode(int id);
    void addEdge(const int src, const int dest, float weight = 1.0f);
    std::vector<int> getNeighbords(const int n);
    void print();
    void randomizePos(float w, float h);
    void gridLayout(float width, float height, int cols = 0);

    void dijkstra(NodeIdx src, std::vector<float>& dist);
    std::vector<std::vector<float>> computeAllPairsShortestPaths();
    void clear() {
        nodes.clear();
        adj.clear();
        idToIndex.clear();
    }
};
