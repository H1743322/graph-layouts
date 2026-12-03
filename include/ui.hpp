#pragma once
#include "eades.hpp"
#include "fruchterman_reingold.hpp"
#include "graph.hpp"
#include "graph_loader.hpp"
#include "harell_koren.hpp"
#include "imgui.h"
#include "kamada_kawai.hpp"
#include "walshaw.hpp"
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <imgui_stdlib.h>
#include <memory>
#include <print>
#include <string>
#include <vector>

// TODO: strategy design patter for layout ui?
class UIManager {
  public:
    float nodeSize = 5.0f;
    bool showOrigin = true;
    bool showGrid = false;

    // Layout
    int layoutIdx = 0;
    const char* layoutItems[5] = {"Fruchterman-Reingold", "Harel-Koren", "Walshaw", "Kamada-Kawai", "Eades"};
    FruchtermanReingoldConf fruchtermanConfig;
    HarellKorenConf harelConfig;
    WalshawConf walshawConfig;
    KamadaKawaiConf kamadaKawaiConfig;
    EadesConf eadesConfig;
    bool initialized = false;

    // Loader
    const char* graphSources[4] = {
        "File Path",
        "Grid",
        "Sierpinksi",
        "Torus",
    };

    std::string graphDirectory = "graphs/";
    int graphSourceIdx = 1;
    std::vector<std::string> fileNames;
    size_t selectedFileName = 0;
    std::string selectedFilePath;

    int gridWidth = 10, gridHeight = 10;
    int sierpinksiDepth = 2;

    void render(Graph& graph, float windowWidth, float windowHeight) {
        ImGui::Begin("Graph Controls");

        if (ImGui::BeginTabBar("GraphTabs")) {

            if (ImGui::BeginTabItem("Info")) {
                renderFPS();
                renderGraphInfo(graph);
                renderNodeSize();
                ImGui::Checkbox("Show Origin", &showOrigin);
                ImGui::Checkbox("Show Grid", &showGrid);
                ImGui::EndTabItem();
            }

            if (ImGui::BeginTabItem("Loader")) {
                renderGraphLoader(graph, windowWidth, windowHeight);
                ImGui::EndTabItem();
            }

            if (ImGui::BeginTabItem("Layout")) {
                renderLayout(graph, windowWidth, windowHeight);
                ImGui::EndTabItem();
            }

            ImGui::EndTabBar();
        }

        ImGui::End();
    }

  private:
    void renderFPS() {
        ImGui::Text("FPS: %.1f", ImGui::GetIO().Framerate);
        ImGui::Separator();
    }

    void renderGraphInfo(Graph& graph) {
        ImGui::Text("Nodes: %zu, Edges: %zu", graph.nodes.size(), graph.getEdgeCount());
        ImGui::Separator();
    }

    void renderNodeSize() {
        ImGui::SliderFloat("Node Size", &nodeSize, 0.0f, 100.0f);
        ImGui::Separator();
    }
    std::vector<std::string> LoadFilesNames(const std::string& path) {
        fileNames.clear();
        if (!std::filesystem::exists(path) || !std::filesystem::is_directory(path)) {
            return {};
        }
        std::vector<std::string> files;
        for (const auto& file : std::filesystem::directory_iterator(path)) {
            if (file.is_regular_file()) {
                files.push_back(file.path().filename().string());
            }
        }
        return files;
    }

    void renderFileNames() {
        if (ImGui::BeginListBox("Files")) {
            for (size_t i = 0; i < fileNames.size(); i++) {
                bool isSelected = (selectedFileName == i);

                if (ImGui::Selectable(fileNames[i].c_str(), isSelected)) {
                    selectedFileName = i;
                    selectedFilePath = (std::filesystem::path(graphDirectory) / fileNames[i]).string();
                }

                if (isSelected)
                    ImGui::SetItemDefaultFocus();
            }
            ImGui::EndListBox();
        }
        if (ImGui::Button("Refresh")) {
            fileNames = LoadFilesNames(graphDirectory);
        }
    }
    void renderGraphLoader(Graph& graph, float windowWidth, float windowHeight) {

        ImGui::Combo("Sources Name", &graphSourceIdx, graphSources, IM_ARRAYSIZE(graphSources));
        switch (graphSourceIdx) {
        case 0: {
            ImGui::InputText("File Path", &graphDirectory);
            renderFileNames();
            break;
        }
        case 1:
            ImGui::SliderInt("Width Nodes", &gridWidth, 1, 100);
            ImGui::SliderInt("Height Nodes", &gridHeight, 1, 100);
            break;
        case 2:
            ImGui::SliderInt("Depth", &sierpinksiDepth, 1, 20);
            break;
        case 3:
            ImGui::SliderInt("Width Nodes", &gridWidth, 1, 200);
            ImGui::SliderInt("Height Nodes", &gridHeight, 1, 200);
            break;
        }
        if (ImGui::Button("Load Graph")) {
            graph.clear();
            switch (graphSourceIdx) {
            case 0:
                loadGraphPath(graph, selectedFilePath);
                break;
            case 1:
                buildGrid(graph, gridWidth, gridHeight);
                break;
            case 2:
                buildSierpinski(graph, sierpinksiDepth);
                break;
            case 3:
                buildTorus(graph, gridWidth, gridHeight);
                break;
            }
            graph.randomizePos(windowWidth, windowHeight);
        }
    }

    void renderLayout(Graph& graph, float windowWidth, float windowHeight) {

        ImGui::Combo("Layout Name", &layoutIdx, layoutItems, IM_ARRAYSIZE(layoutItems));

        if (!initialized) {
            fruchtermanConfig.width = windowWidth;
            fruchtermanConfig.height = windowHeight;
            harelConfig.width = windowWidth;
            harelConfig.height = windowHeight;
            walshawConfig.width = windowWidth;
            walshawConfig.height = windowHeight;
            kamadaKawaiConfig.width = windowWidth;
            kamadaKawaiConfig.height = windowHeight;
            initialized = true;
        }

        switch (layoutIdx) {
        case 0:
            renderFruchterman();
            break;
        case 1:
            renderHarelKoren();
            break;
        case 2:
            renderWalshaw();
            break;
        case 3:
            renderKamadaKawai();
            break;
        case 4:
            renderEades();
            break;
        }

        if (layoutIdx == 3) {
            if (ImGui::Button("Init positions")) {
                KamadaKawai layout(kamadaKawaiConfig);
                layout.initialize(graph);
            }
            ImGui::SameLine();
        }
        if (ImGui::Button("Apply Layout")) {
            applyCurrentLayout(graph);
        }
        if (ImGui::Button("Reset Settings")) {
            resetCurrentLayoutSettings();
        }
    }

    void renderFruchterman() {
        ImGui::Text("Fruchterman Parameters");
        ImGui::InputFloat("Width", &fruchtermanConfig.width);
        ImGui::InputFloat("Height", &fruchtermanConfig.height);
        ImGui::InputFloat("C", &fruchtermanConfig.C);
        ImGui::InputInt("Iterations", &fruchtermanConfig.maxIter);
    }

    void renderHarelKoren() {
        ImGui::Text("Harel-Koren Parameters");
        ImGui::InputFloat("Width", &harelConfig.width);
        ImGui::InputFloat("Height", &harelConfig.height);
        ImGui::InputFloat("K", &harelConfig.K);
        ImGui::InputFloat("Radius", &harelConfig.rad);
        ImGui::InputInt("Ratio", &harelConfig.ratio);
        ImGui::InputInt("Iterations", &harelConfig.maxIter);
        ImGui::InputInt("Min Size", &harelConfig.minCenter);
    }

    void renderWalshaw() {
        ImGui::Text("Walshaw Parameters");
        ImGui::InputFloat("Width", &walshawConfig.width);
        ImGui::InputFloat("Height", &walshawConfig.height);
        ImGui::SliderInt("Iterations", &walshawConfig.maxIter, 50, 1000);
        ImGui::InputFloat("C", &walshawConfig.C);
        ImGui::InputFloat("Tol", &walshawConfig.tol);
    }

    void renderKamadaKawai() {
        ImGui::Text("Kamda-Kawai Parameters");
        ImGui::InputFloat("Width", &kamadaKawaiConfig.width);
        ImGui::InputFloat("Height", &kamadaKawaiConfig.height);
        ImGui::InputInt("Iterations", &kamadaKawaiConfig.maxIter);
        ImGui::InputInt("Iterations 2", &kamadaKawaiConfig.maxInnerIter);
        ImGui::InputFloat("K", &kamadaKawaiConfig.K);
        ImGui::InputFloat("Length Mult", &kamadaKawaiConfig.lengthScale);
    }

    void renderEades() {
        ImGui::Text("Eades Parameters");
        ImGui::InputInt("Iterations", &eadesConfig.maxIter);
        ImGui::InputFloat("C1", &eadesConfig.c1);
        ImGui::InputFloat("C2", &eadesConfig.c2);
        ImGui::InputFloat("C3", &eadesConfig.c3);
        ImGui::InputFloat("C4", &eadesConfig.c4);
    }

    void resetCurrentLayoutSettings() {
        switch (layoutIdx) {
        case 0:
            fruchtermanConfig = {};
            break;
        case 1:
            harelConfig = {};
            break;
        case 2:
            walshawConfig = {};
            break;
        case 3:
            kamadaKawaiConfig = {};
            break;
        case 4:
            eadesConfig = {};
            break;
        }
    }

    // TODO: Threads
    void applyCurrentLayout(Graph& graph) {
        std::unique_ptr<Layout> layout;
        switch (layoutIdx) {
        case 0:
            layout = std::make_unique<FruchtermanReingold>(fruchtermanConfig);
            break;
        case 1:
            layout = std::make_unique<HarellKoren>(harelConfig);
            break;
        case 2:
            layout = std::make_unique<Walshaw>(walshawConfig);
            break;
        case 3:
            layout = std::make_unique<KamadaKawai>(kamadaKawaiConfig);
            break;
        case 4:
            layout = std::make_unique<Eades>(eadesConfig);
            break;
        }
        if (layout) {
            const char* name = layoutItems[layoutIdx];
            std::println(stderr, "[layout] {} started (vertices={})", name, graph.nodes.size());
            const auto start = std::chrono::steady_clock::now();
            layout->apply(graph);
            const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::steady_clock::now() - start);
            std::println(stderr, "[layout] {} finished in {} ms", name, elapsed.count());
        }
    }
};
