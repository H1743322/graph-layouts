#include "graph_loader.hpp"
#include <algorithm>
#include <cmath>
#include <format>
#include <fstream>
#include <limits>
#include <sstream>
#include <string_view>
#include <tuple>
#include <unordered_set>
#include <vector>

std::expected<Graph, std::string> loadGraph(const std::filesystem::path& path, bool directed) {
    const auto ext = path.extension();
    if (ext == ".mtx")
        return loadMtx(path, directed);
    if (ext == ".src")
        return loadScotch(path, directed);
    return std::unexpected("Unsupported graph file type: " + path.string());
}

std::expected<Graph, std::string> loadScotch(const std::filesystem::path& path, bool directed) {
    std::ifstream file(path);
    if (!file.is_open()) {
        return std::unexpected("Failed to open " + path.string());
    }

    std::string line;
    std::getline(file >> std::ws, line);
    std::istringstream header(line);
    int numNodes, numArcs;
    if (!(header >> numNodes >> numArcs) || numNodes < 0 || numArcs < 0 ||
        !(header >> std::ws).eof()) {
        return std::unexpected("Invalid .src header in " + path.string());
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
            return std::unexpected("Invalid .src vertex record in " + path.string());
        }
        nodeIds.push_back(nodeId);
        for (int i = 0; i < degree; ++i) {
            int weight, neighbor;
            if (!(record >> weight >> neighbor) || weight < 0)
                return std::unexpected("Invalid .src adjacency record in " + path.string());
            if (directed || nodeId <= neighbor)
                forward.emplace_back(nodeId, neighbor, weight);
            if (!directed && nodeId >= neighbor)
                reverse.emplace_back(neighbor, nodeId, weight);
        }
        if (!(record >> std::ws).eof()) {
            return std::unexpected("Unexpected data after .src vertex in " + path.string());
        }
        arcsRead += degree;
    }
    if (file.bad()) {
        return std::unexpected("Failed to read " + path.string());
    }
    if (nodeIds.size() != static_cast<std::size_t>(numNodes) || arcsRead != numArcs)
        return std::unexpected("Vertex or arc count differs from .src header in " + path.string());

    if (!directed) {
        std::ranges::sort(forward);
        std::ranges::sort(reverse);
        if (forward != reverse)
            return std::unexpected("Unmatched reciprocal .src adjacency in " + path.string());
    }
    for (const auto& [source, destination, weight] : forward) {
        if (!declaredNodes.contains(destination))
            return std::unexpected("Undeclared .src neighbor in " + path.string());
    }
    Graph g(directed);
    g.reserve(nodeIds.size(), forward.size());
    for (int id : nodeIds)
        g.addNode(id);
    for (const auto& [source, destination, weight] : forward)
        g.addEdgeById(source, destination, static_cast<float>(weight));
    return g;
}

std::expected<Graph, std::string> loadMtx(const std::filesystem::path& path, bool directed,
                                          MatrixMode mode) {
    std::ifstream file(path);
    if (!file)
        return std::unexpected("Failed to open " + path.string());

    std::size_t lineNumber = 0;
    auto error = [&](const char* message) {
        return std::unexpected(std::format("{}:{}: {}", path.string(), lineNumber, message));
    };

    std::string line;
    auto nextLine = [&] {
        while (std::getline(file, line)) {
            ++lineNumber;
            line.erase(0, line.find_first_not_of(" \t\r"));
            if (line.empty() || (line.front() == '%' && !line.starts_with("%%MatrixMarket")))
                continue;
            return true;
        }
        return false;
    };

    if (!nextLine())
        return error("Empty matrix file");

    std::string field, symmetry, extra;
    if (line.starts_with("%%MatrixMarket")) {
        std::istringstream header(line);
        std::string tag, object, format;
        header >> tag >> object >> format >> field >> symmetry;

        if (!header || header >> extra || tag != "%%MatrixMarket")
            return error("Invalid Matrix Market header");
        if (object != "matrix" || format != "coordinate")
            return error("Expected a coordinate matrix");

        constexpr std::string_view fields[] = {"pattern", "integer", "real", "complex"};
        if (!std::ranges::contains(fields, field))
            return error("Unsupported matrix field");
        if (field == "complex" && mode == MatrixMode::Weighted)
            return error("Complex matrix weights are not supported");
        if (symmetry != "general" && symmetry != "symmetric")
            return error("Unsupported matrix symmetry");

        if (!nextLine())
            return error("Missing Matrix Market dimensions");
    }

    std::istringstream dimensions(line);
    int size, cols, entries;
    dimensions >> size >> cols >> entries;
    if (!dimensions || dimensions >> extra)
        return error("Invalid Matrix Market dimensions");
    if (size < 0 || cols < 0 || entries < 0)
        return error("Negative matrix dimensions or entry count");
    if (size != cols)
        return error("Expected a square adjacency matrix");

    Graph g(directed);
    g.reserve(size, entries);
    for (int i = 0; i < size; ++i)
        g.addNode(i);

    for (int i = 0; i < entries; ++i) {
        if (!nextLine())
            return error(file.bad() ? "Failed to read matrix"
                                    : "Fewer matrix entries than declared");

        std::istringstream input(line);
        int row, col;
        if (!(input >> row >> col) || row < 1 || row > size || col < 1 || col > size)
            return error("Invalid matrix coordinates");

        double value = 1.0;
        if (field == "integer") {
            long long integer;
            if (!(input >> integer))
                return error("Expected an integer matrix value");
            value = integer;
        } else if (field == "real" || field == "complex" ||
                   (field.empty() && !(input >> std::ws).eof())) {
            double imaginary;
            if (!(input >> value) || (field == "complex" && !(input >> imaginary)))
                return error("Invalid matrix value");
        }
        if (input >> extra)
            return error("Unexpected data after the matrix entry");

        if (mode == MatrixMode::Pattern)
            value = 1.0;
        if (!std::isfinite(value) || std::abs(value) > std::numeric_limits<float>::max())
            return error("Matrix weight outside float range");

        const float weight = static_cast<float>(value);
        g.addEdge(row - 1, col - 1, weight);
        if (directed && symmetry == "symmetric" && row != col)
            g.addEdge(col - 1, row - 1, weight);
    }

    if (nextLine())
        return error("More matrix entries than declared");
    if (file.bad())
        return error("Failed to read matrix");
    return g;
}
