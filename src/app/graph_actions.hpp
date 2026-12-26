#pragma once

#include "layouts/eades.hpp"
#include "layouts/fruchterman_reingold.hpp"
#include "layouts/harell_koren.hpp"
#include "layouts/kamada_kawai.hpp"
#include "layouts/walshaw.hpp"
#include <expected>
#include <string>

enum class GraphSource { File, Grid, Sierpinski, Torus };
enum class LayoutKind { FruchtermanReingold, HarelKoren, Walshaw, KamadaKawai, Eades };

inline constexpr const char* layoutNames[] = {
    "Fruchterman-Reingold", "Harel-Koren", "Walshaw", "Kamada-Kawai", "Eades",
};

struct GraphLoadSettings {
    GraphSource source = GraphSource::Grid;
    std::string filePath;
    int gridWidth = 10;
    int gridHeight = 10;
    int sierpinskiDepth = 2;
};

struct LayoutSettings {
    LayoutKind kind = LayoutKind::FruchtermanReingold;
    FruchtermanReingoldConf fruchtermanConfig;
    HarellKorenConf harelConfig;
    WalshawConf walshawConfig;
    KamadaKawaiConf kamadaKawaiConfig;
    EadesConf eadesConfig;
};

[[nodiscard]] std::expected<Graph, std::string> loadGraph(const GraphLoadSettings& settings,
                                                          bool directed, float width, float height);
[[nodiscard]] std::expected<void, std::string> applyLayout(Graph& graph,
                                                           const LayoutSettings& settings);
