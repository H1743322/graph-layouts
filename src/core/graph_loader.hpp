#pragma once

#include "graph.hpp"
#include <algorithm>
#include <cstdio>
#include <expected>
#include <filesystem>
#include <format>
#include <fstream>
#include <print>
#include <sstream>
#include <string>
#include <string_view>
#include <tuple>
#include <unordered_set>
#include <vector>

inline std::expected<void, std::string> loadSotch(Graph& g, const std::string& path) {
    std::ifstream file(path);
    if (!file.is_open()) {
        return std::unexpected("Failed to open " + path);
    }

    std::string line;
    std::getline(file >> std::ws, line);
    std::istringstream header(line);
    int numNodes, numArcs;
    if (!(header >> numNodes >> numArcs) || numNodes < 0 || numArcs < 0 ||
        !(header >> std::ws).eof()) {
        return std::unexpected("Invalid .src header in " + path);
    }

    std::vector<int> nodeIds;
    std::unordered_set<int> declaredNodes;
    using Arc = std::tuple<int, int, int>; // source, destination, weight
    std::vector<Arc> forward, reverse;
    int arcsRead = 0;
    while (std::getline(file, line)) {
        std::istringstream record(line);
        if ((record >> std::ws).eof())
            continue;
        int nodeId, nodeWeight, degree;
        if (!(record >> nodeId >> nodeWeight >> degree) || degree < 0 ||
            degree > numArcs - arcsRead || !declaredNodes.insert(nodeId).second ||
            declaredNodes.size() > static_cast<std::size_t>(numNodes)) {
            return std::unexpected("Invalid .src vertex record in " + path);
        }
        nodeIds.push_back(nodeId);
        for (int i = 0; i < degree; ++i) {
            int weight, neighbor;
            if (!(record >> weight >> neighbor) || weight < 0)
                return std::unexpected("Invalid .src adjacency record in " + path);
            if (g.isDirected() || nodeId <= neighbor)
                forward.emplace_back(nodeId, neighbor, weight);
            if (!g.isDirected() && nodeId >= neighbor)
                reverse.emplace_back(neighbor, nodeId, weight);
        }
        if (!(record >> std::ws).eof()) {
            return std::unexpected("Unexpected data after .src vertex in " + path);
        }
        arcsRead += degree;
    }
    if (file.bad()) {
        return std::unexpected("Failed to read " + path);
    }
    if (nodeIds.size() != static_cast<std::size_t>(numNodes) || arcsRead != numArcs)
        return std::unexpected("Vertex or arc count differs from .src header in " + path);

    if (!g.isDirected()) {
        std::ranges::sort(forward);
        std::ranges::sort(reverse);
        if (forward != reverse)
            return std::unexpected("Unmatched reciprocal .src adjacency in " + path);
    }
    for (const auto& [source, destination, weight] : forward) {
        if (!declaredNodes.contains(destination))
            return std::unexpected("Undeclared .src neighbor in " + path);
    }
    g.reserve(nodeIds.size(), forward.size());
    for (int id : nodeIds)
        g.addNode(id);
    for (const auto& [source, destination, weight] : forward)
        g.addEdgeById(source, destination, static_cast<float>(weight));
    return {};
}
inline std::expected<void, std::string> loadMtx(Graph& g, const std::string& path) {
    std::ifstream file(path);
    if (!file.is_open()) {
        return std::unexpected("Failed to open " + path);
    }
    std::size_t lineNumber = 0;
    auto errorAtLine = [&](const char* message) {
        return std::unexpected(std::format("{}:{}: {}", path, lineNumber, message));
    };

    std::string line;
    std::string field;
    int rows = 0;
    int cols = 0;
    int declaredEntries = 0;
    int entriesRead = 0;
    bool readDimensions = false;
    while (std::getline(file, line)) {
        ++lineNumber;
        const auto first = line.find_first_not_of(" \t\r");
        if (first == std::string::npos) {
            continue;
        }

        if (std::string_view(line).substr(first).starts_with("%%MatrixMarket")) {
            if (readDimensions || !field.empty()) {
                return errorAtLine("Unexpected Matrix Market header");
            }
            std::istringstream banner(line);
            std::string tag, object, format, symmetry;
            if (!(banner >> tag >> object >> format >> field >> symmetry) ||
                tag != "%%MatrixMarket" || object != "matrix" || format != "coordinate" ||
                (field != "pattern" && field != "integer" && field != "real" &&
                 field != "complex") ||
                (symmetry != "general" && symmetry != "symmetric" && symmetry != "skew-symmetric" &&
                 symmetry != "hermitian") ||
                !(banner >> std::ws).eof()) {
                return errorAtLine("Expected a Matrix Market coordinate header");
            }
            continue;
        }
        if (line[first] == '%') {
            continue;
        }

        std::istringstream record(line);
        if (!readDimensions) {
            if (!(record >> rows >> cols >> declaredEntries) || rows < 0 || cols < 0 ||
                declaredEntries < 0 || !(record >> std::ws).eof()) {
                return errorAtLine("Invalid Matrix Market dimensions");
            }
            readDimensions = true;
            continue;
        }

        if (entriesRead == declaredEntries) {
            return errorAtLine("More matrix entries than declared");
        }
        int row, col;
        if (!(record >> row >> col) || row < 1 || row > rows || col < 1 || col > cols) {
            return errorAtLine("Invalid matrix coordinates");
        }

        if (field == "integer") {
            long long value;
            if (!(record >> value)) {
                return errorAtLine("Expected an integer matrix value");
            }
        } else if (field == "real" || field == "complex") {
            double real, imaginary;
            if (!(record >> real) || (field == "complex" && !(record >> imaginary))) {
                return errorAtLine("Invalid matrix value");
            }
        } else if (field.empty() && !(record >> std::ws).eof()) {
            double value;
            if (!(record >> value)) {
                return errorAtLine("Invalid matrix value");
            }
        }
        if (!(record >> std::ws).eof()) {
            return errorAtLine("Unexpected data after the matrix entry");
        }

        g.addEdgeById(row - 1, col - 1);
        ++entriesRead;
    }
    if (file.bad()) {
        return std::unexpected("Failed to read " + path);
    }
    if (!readDimensions) {
        return errorAtLine("Missing Matrix Market dimensions");
    }
    if (entriesRead != declaredEntries) {
        return errorAtLine("Fewer matrix entries than declared");
    }
    return {};
}
inline std::expected<void, std::string> loadGraphPath(Graph& g, const std::string& path) {
    const auto ext = std::filesystem::path(path).extension();
    if (ext != ".mtx" && ext != ".src") {
        return std::unexpected("Unsupported graph file type: " + path);
    }
    auto result = ext == ".mtx" ? loadMtx(g, path) : loadSotch(g, path);
    if (result) {
        std::println(stderr, "[graph] Loaded {} (vertices={}, edges={})", path, g.nodeCount(),
                     g.edgeCount());
    }
    return result;
}

// Build a grid graph
inline void buildGrid(Graph& g, int cols, int rows) {
    for (int y = 0; y < rows; ++y) {
        for (int x = 0; x < cols; ++x) {
            int node = y * cols + x;
            if (x + 1 < cols)
                g.addEdgeById(node, node + 1);
            if (y + 1 < rows)
                g.addEdgeById(node, node + cols);
        }
    }
}

void buildSierpinskiRec(Graph& g, int a, int b, int c, int depth, int& nextNodeId);
inline void buildSierpinski(Graph& g, int depth) {
    int nodeId = 2;
    buildSierpinskiRec(g, 0, 1, 2, depth, nodeId);
}
inline void buildSierpinskiRec(Graph& g, int a, int b, int c, int depth, int& nextNodeId) {
    if (depth == 0) {
        g.addEdgeById(a, b);
        g.addEdgeById(b, c);
        g.addEdgeById(c, a);
        return;
    }

    int ab = ++nextNodeId;
    int bc = ++nextNodeId;
    int ca = ++nextNodeId;

    buildSierpinskiRec(g, a, ab, ca, depth - 1, nextNodeId);
    buildSierpinskiRec(g, ab, b, bc, depth - 1, nextNodeId);
    buildSierpinskiRec(g, ca, bc, c, depth - 1, nextNodeId);
}

inline void buildTorus(Graph& g, int rows, int cols) {

    for (int i = 0; i < rows * cols; ++i) {
        g.addNode(i);
    }

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < cols; ++j) {
            int current = i * cols + j;
            int right = i * cols + (j + 1) % cols;
            int down = ((i + 1) % rows) * cols + j;

            g.addEdgeById(current, right);
            g.addEdgeById(current, down);
        }
    }
}
