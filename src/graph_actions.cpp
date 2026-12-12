#include "graph_actions.hpp"
#include "graph_loader.hpp"
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <iterator>
#include <limits>
#include <print>
#include <utility>

std::expected<Graph, std::string> loadGraph(const GraphLoadSettings& settings, bool directed,
                                            float width, float height) {
    Graph loaded(directed);
    switch (settings.source) {
    case GraphSource::File:
        if (settings.filePath.empty()) {
            return std::unexpected("Select a graph file first.");
        }
        if (auto result = loadGraphPath(loaded, settings.filePath); !result) {
            return std::unexpected(std::move(result.error()));
        }
        break;
    case GraphSource::Grid:
    case GraphSource::Torus:
        if (settings.gridWidth <= 0 || settings.gridHeight <= 0) {
            return std::unexpected("Graph dimensions must be positive.");
        }
        if (static_cast<std::int64_t>(settings.gridWidth) * settings.gridHeight >
            std::numeric_limits<int>::max()) {
            return std::unexpected("Graph dimensions overflow the integer node count.");
        }
        if (settings.source == GraphSource::Grid) {
            buildGrid(loaded, settings.gridWidth, settings.gridHeight);
        } else {
            buildTorus(loaded, settings.gridWidth, settings.gridHeight);
        }
        break;
    case GraphSource::Sierpinski: {
        if (settings.sierpinskiDepth < 0) {
            return std::unexpected("Sierpinski depth cannot be negative.");
        }
        std::int64_t triangles = 1;
        std::int64_t lastNodeId = 2;
        for (int level = 0; level < settings.sierpinskiDepth; ++level) {
            lastNodeId += 3 * triangles;
            if (lastNodeId > std::numeric_limits<int>::max()) {
                return std::unexpected("Sierpinski depth overflows the integer node IDs.");
            }
            triangles *= 3;
        }
        buildSierpinski(loaded, settings.sierpinskiDepth);
        break;
    }
    }

    loaded.randomizePos(width, height);
    return loaded;
}

std::expected<void, std::string> applyLayout(Graph& graph, const LayoutSettings& settings) {
    const auto idx = static_cast<std::size_t>(settings.kind);
    if (idx >= std::size(layoutNames)) {
        return std::unexpected("Unknown layout.");
    }

    const char* name = layoutNames[idx];
    std::println(stderr, "[layout] {} started (vertices={}, edges={})", name, graph.nodes.size(),
                 graph.getEdgeCount());
    const auto start = std::chrono::steady_clock::now();

    switch (settings.kind) {
    case LayoutKind::FruchtermanReingold:
        FruchtermanReingold(settings.fruchtermanConfig).apply(graph);
        break;
    case LayoutKind::HarelKoren:
        HarellKoren(settings.harelConfig).apply(graph);
        break;
    case LayoutKind::Walshaw:
        Walshaw(settings.walshawConfig).apply(graph);
        break;
    case LayoutKind::KamadaKawai:
        KamadaKawai(settings.kamadaKawaiConfig).apply(graph);
        break;
    case LayoutKind::Eades:
        Eades(settings.eadesConfig).apply(graph);
        break;
    }

    const double elapsedSeconds = std::chrono::duration<double>(
        std::chrono::steady_clock::now() - start).count();
    std::println(stderr, "[layout] {} finished in {:.6f}s", name, elapsedSeconds);
    return {};
}
