#include "graph_actions.hpp"
#include "graph_generators.hpp"
#include "graph_loader.hpp"
#include "layouts/layout.hpp"
#include "stopwatch.hpp"
#include <cstdio>
#include <iterator>
#include <print>
#include <stdexcept>
#include <utility>

std::expected<Graph, std::string> loadGraph(const GraphLoadSettings& settings, bool directed,
                                            float width, float height) {
    Graph loaded(directed);
    try {
        switch (settings.source) {
        case GraphSource::File: {
            if (settings.filePath.empty())
                return std::unexpected("Select a graph file first.");
            auto result = loadGraph(settings.filePath, directed);
            if (!result)
                return std::unexpected(std::move(result.error()));
            loaded = std::move(*result);
            std::println(stderr, "[graph] Loaded {} (vertices={}, edges={})", settings.filePath,
                         loaded.nodeCount(), loaded.edgeCount());
            break;
        }
        case GraphSource::Grid:
            loaded = makeGrid(settings.gridHeight, settings.gridWidth, directed);
            break;
        case GraphSource::Torus:
            loaded = makeTorus(settings.gridHeight, settings.gridWidth, directed);
            break;
        case GraphSource::Sierpinski:
            loaded = makeSierpinski(settings.sierpinskiDepth, directed);
            break;
        }
    } catch (const std::logic_error& error) {
        return std::unexpected(error.what());
    }

    randomLayout(loaded, width, height);
    return loaded;
}

std::expected<void, std::string> applyLayout(Graph& graph, const LayoutSettings& settings) {
    const auto idx = static_cast<std::size_t>(settings.kind);
    if (idx >= std::size(layoutNames)) {
        return std::unexpected("Unknown layout.");
    }

    const char* name = layoutNames[idx];
    std::println(stderr, "[layout] {} started (vertices={}, edges={})", name, graph.nodeCount(),
                 graph.edgeCount());
    const Stopwatch timer;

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

    std::println(stderr, "[layout] {} finished in {:.6f}s", name, timer.seconds());
    return {};
}
