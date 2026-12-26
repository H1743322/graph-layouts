#pragma once

#include "layouts/eades.hpp"
#include "layouts/fruchterman_reingold.hpp"
#include "layouts/harell_koren.hpp"
#include "layouts/kamada_kawai.hpp"
#include "layouts/walshaw.hpp"
#include <expected>
#include <string>

enum class GraphSource { File, Grid, Sierpinski, Torus };

struct GraphLoadSettings {
    GraphSource source = GraphSource::Grid;
    std::string filePath;
    int gridWidth = 10;
    int gridHeight = 10;
    int sierpinskiDepth = 2;
};

struct LayoutSettings {
    FruchtermanReingoldConf fruchtermanConfig;
    HarellKorenConf harelConfig;
    WalshawConf walshawConfig;
    KamadaKawaiConf kamadaKawaiConfig;
    EadesConf eadesConfig;
};

struct LayoutEntry {
    const char* name;
    void (*draw)(LayoutSettings&);
    void (*apply)(Graph&, const LayoutSettings&);
};

[[nodiscard]] std::expected<Graph, std::string> loadGraph(const GraphLoadSettings& settings,
                                                          bool directed, float width, float height);
void applyLayout(Graph& graph, const LayoutEntry& layout, const LayoutSettings& settings);
