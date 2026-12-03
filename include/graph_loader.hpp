#include "graph.hpp"
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <print>
#include <sstream>
#include <stdexcept>

inline void loadSotch(Graph& g, const std::string& path) {
    std::ifstream file(path);
    if (!file.is_open()) {
        throw std::runtime_error("[graph] Failed to open " + path);
    }

    int numNodes, numEdges;
    if (!(file >> numNodes >> numEdges) || numNodes < 0 || numEdges < 0) {
        throw std::runtime_error("[graph] Invalid .src header in " + path);
    }
    const auto nodeCount = static_cast<std::size_t>(numNodes);
    g.nodes.reserve(nodeCount);
    g.adj.reserve(nodeCount);

    std::string line;
    std::getline(file, line);

    while (std::getline(file, line)) {
        if (line.empty())
            continue;
        std::istringstream ss(line);

        int nodeId;
        ss >> nodeId;

        int weight, neighbor;

        if (!(ss >> weight >> neighbor))
            continue;

        while (ss >> weight >> neighbor) {
            g.addEdge(nodeId, neighbor, weight);
        }
    }
    file.close();
}
inline void loadMtx(Graph& g, const std::string& path) {
    std::ifstream file(path);
    if (!file.is_open()) {
        throw std::runtime_error("[graph] Failed to open " + path);
    }
    std::string str;
    while (std::getline(file, str)) {

        if (str.empty())
            continue;
        if (!str.starts_with("%")) {
            break;
        }
    }
    std::istringstream ss(str);
    int rows, cols, nnz;
    if (!(ss >> rows >> cols >> nnz) || rows < 0 || cols < 0 || nnz < 0) {
        throw std::runtime_error("[graph] Invalid Matrix Market header in " + path);
    }

    g.nodes.reserve(static_cast<std::size_t>(rows));
    g.adj.reserve(static_cast<std::size_t>(cols));

    while (std::getline(file, str)) {
        if (str.empty() || str.starts_with("%")) {
            continue;
        }
        std::istringstream ss(str);
        int r, c;
        double v = 1.0f;
        if (!(ss >> r >> c)) {
            continue;
        }
        g.addEdge(r - 1, c - 1, v);
    }
    file.close();
}
inline void loadGraphPath(Graph& g, const std::string& path) {
    std::string ext = std::filesystem::path(path).extension().string();
    if (ext == ".mtx") {
        loadMtx(g, path);
    } else if (ext == ".src") {
        loadSotch(g, path);
    } else {
        std::println(stderr, "[graph] Unsupported file type for {}", path);
        return;
    }
    std::println(stderr, "[graph] Loaded {} (vertices={}, edges={})", path, g.nodes.size(), g.getEdgeCount());
}

// Build a grid graph
inline void buildGrid(Graph& g, int mx, int my) {
    for (int y = 0; y < my; ++y) {
        for (int x = 0; x < mx; ++x) {
            int node = y * mx + x;
            if (x + 1 < mx)
                g.addEdge(node, node + 1);
            if (y + 1 < my)
                g.addEdge(node, node + mx);
        }
    }
}

void buildSierpinskiRec(Graph& g, int a, int b, int c, int depth, int& nextNodeId);
inline void buildSierpinski(Graph& g, int depth) {
    int node_id = 2;
    buildSierpinskiRec(g, 0, 1, 2, depth, node_id);
}
inline void buildSierpinskiRec(Graph& g, int a, int b, int c, int depth, int& nextNodeId) {
    if (depth == 0) {
        g.addEdge(a, b);
        g.addEdge(b, c);
        g.addEdge(c, a);
        return;
    }

    int ab = ++nextNodeId;
    int bc = ++nextNodeId;
    int ca = ++nextNodeId;

    buildSierpinskiRec(g, a, ab, ca, depth - 1, nextNodeId);
    buildSierpinskiRec(g, ab, b, bc, depth - 1, nextNodeId);
    buildSierpinskiRec(g, ca, bc, c, depth - 1, nextNodeId);
}

inline void buildTorus(Graph& g, int n, int m) {

    for (int i = 0; i < n * m; ++i) {
        g.addNode(i);
    }

    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < m; ++j) {
            int current = i * m + j;
            int right = i * m + (j + 1) % m;
            int down = ((i + 1) % n) * m + j;

            g.addEdge(current, right);
            g.addEdge(current, down);
        }
    }
}
