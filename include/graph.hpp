#pragma once
#include <cstddef>
#include <cstdlib>
#include <ctime>
#include <ranges>
#include <unordered_map>
#include <vector>

using NodeIndex = std::size_t;

struct Node {
    int id;
    float x = 0, y = 0;
    float dx = 0, dy = 0;
};

struct NodeAdj {
    NodeIndex dst;
    float weight = 1.0f;
    bool isReverseEdge = false;
};

class Graph {

  public:
    std::vector<Node> nodes;
    std::vector<std::vector<NodeAdj>> adj;
    std::unordered_map<int, NodeIndex> idToIndex;
    bool directed = false;

    Graph(bool directed = false) : directed(directed) {}

    std::size_t getEdgeCount() const;
    auto edgesFrom(NodeIndex src) const {
        return adj[src] | std::views::filter([](const NodeAdj& edge) { return !edge.isReverseEdge; });
    }

    NodeIndex addNode(int id);
    void addEdge(const int src, const int dest, float weight = 1.0f);
    std::vector<int> getNeighbords(const int n);
    void print();
    void randomizePos(float w, float h);
    void gridLayout(float width, float height, int cols = 0);
    void resetForces();

    void dijkstra(NodeIndex src, std::vector<float>& dist);
    std::vector<std::vector<float>> computeAllPairsShortestPaths();
    void clear() {
        nodes.clear();
        adj.clear();
        idToIndex.clear();
    }
};
