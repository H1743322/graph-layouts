#include "ui.hpp"
#include <algorithm>
#include <filesystem>
#include <imgui.h>
#include <imgui_stdlib.h>
#include <system_error>

constexpr int iterationSliderMax = 1'000;
constexpr ImGuiSliderFlags logarithmicSliderFlags =
    ImGuiSliderFlags_Logarithmic | ImGuiSliderFlags_NoRoundToFormat;

static void drawControls(FruchtermanReingoldConf& config) {
    ImGui::SliderFloat("C", &config.C, 0.05f, 5.0f, "%.3g", logarithmicSliderFlags);
    ImGui::SliderInt("Iterations", &config.maxIter, 0, iterationSliderMax);
}

static void drawControls(HarellKorenConf& config) {
    ImGui::SliderFloat("Radius", &config.rad, 2.0f, 50.0f, "%.1f");
    ImGui::SliderInt("Ratio", &config.ratio, 2, 10);
    ImGui::SliderInt("Min Size", &config.minCenter, 1, 100);
    ImGui::SliderInt("Iterations", &config.maxIter, 0, 20);
}

static void drawControls(WalshawConf& config) {
    ImGui::SliderFloat("C", &config.C, 0.01f, 100.0f, "%.3g", logarithmicSliderFlags);
    ImGui::SliderFloat("Tol", &config.tol, 1e-6f, 0.1f, "%.6g", logarithmicSliderFlags);
    ImGui::SliderInt("Iterations", &config.maxIter, 0, iterationSliderMax);
}

static void drawControls(KamadaKawaiConf& config) {
    ImGui::SliderFloat("K", &config.K, 0.01f, 100.0f, "%.3g", logarithmicSliderFlags);
    ImGui::SliderFloat("Length Mult", &config.lengthScale, 0.1f, 10.0f, "%.3g",
                       logarithmicSliderFlags);
    ImGui::SliderInt("Iterations", &config.maxIter, 0, iterationSliderMax);
    ImGui::SliderInt("Inner Iterations", &config.maxInnerIter, 0, 200);
}

static void drawControls(EadesConf& config) {
    ImGui::SliderFloat("C1", &config.c1, 1.0f, 1'000.0f, "%.3g", logarithmicSliderFlags);
    ImGui::SliderFloat("C2", &config.c2, 1.0f, 1'000.0f, "%.3g", logarithmicSliderFlags);
    ImGui::SliderFloat("C3", &config.c3, 1.0f, 100'000.0f, "%.3g", logarithmicSliderFlags);
    ImGui::SliderFloat("C4", &config.c4, 0.001f, 1.0f, "%.3g", logarithmicSliderFlags);
    ImGui::SliderInt("Iterations", &config.maxIter, 0, iterationSliderMax);
}

UIManager::UIManager(float windowWidth, float windowHeight)
    : layoutSettings_{
          .fruchtermanConfig = {.width = windowWidth, .height = windowHeight},
          .harelConfig = {.width = windowWidth, .height = windowHeight},
          .walshawConfig = {.width = windowWidth, .height = windowHeight},
          .kamadaKawaiConfig = {.width = windowWidth, .height = windowHeight},
          .eadesConfig = {},
      } {}

UiAction UIManager::render(std::size_t nodeCount, std::size_t edgeCount,
                           const std::string& actionError) {
    UiAction action = UiAction::None;

    if (ImGui::Begin("Graph Controls")) {
        if (!actionError.empty()) {
            ImGui::TextWrapped("%s", actionError.c_str());
        }

        ImGui::Text("FPS: %.1f | Nodes: %zu, Edges: %zu", ImGui::GetIO().Framerate, nodeCount,
                    edgeCount);

        if (ImGui::BeginTabBar("GraphTabs")) {
            if (ImGui::BeginTabItem("View")) {
                renderView(action);
                ImGui::EndTabItem();
            }

            if (ImGui::BeginTabItem("Source")) {
                renderGraphLoader(action);
                ImGui::EndTabItem();
            }

            if (ImGui::BeginTabItem("Layout")) {
                renderLayout(action, nodeCount != 0);
                ImGui::EndTabItem();
            }

            ImGui::EndTabBar();
        }
    }

    ImGui::End();
    return action;
}

void UIManager::renderView(UiAction& action) {
    if (ImGui::Button("Reset View")) {
        action = UiAction::ResetView;
    }
    ImGui::Separator();
    ImGui::SliderFloat("Node Size", &renderOptions_.nodeSize, 0.0f, 100.0f);
    ImGui::Separator();
    ImGui::Checkbox("Show Origin", &renderOptions_.showOrigin);
    ImGui::Checkbox("Show Grid", &renderOptions_.showGrid);
    ImGui::Separator();
    if (ImGui::Checkbox("VSync", &vsyncEnabled_)) {
        action = UiAction::SetVSync;
    }
}

void UIManager::refreshFileNames() {
    fileNames_.clear();
    fileError_.clear();
    std::error_code error;
    for (std::filesystem::directory_iterator entry(graphDirectory_, error), end;
         !error && entry != end; entry.increment(error)) {
        const auto status = entry->status(error);
        if (status.type() == std::filesystem::file_type::not_found) {
            error.clear();
            continue;
        }
        if (std::filesystem::is_regular_file(status)) {
            fileNames_.push_back(entry->path().filename().string());
        }
        if (error) {
            break;
        }
    }
    if (error) {
        fileNames_.clear();
        fileError_ = graphDirectory_ + ": " + error.message();
    }
    std::ranges::sort(fileNames_);

    const auto selectedName =
        std::filesystem::path(graphLoadSettings_.filePath).filename().string();
    if (std::ranges::find(fileNames_, selectedName) == fileNames_.end()) {
        graphLoadSettings_.filePath.clear();
    }
}

void UIManager::renderFileNames() {
    if (ImGui::InputText("File Path", &graphDirectory_)) {
        fileNames_.clear();
        graphLoadSettings_.filePath.clear();
        fileError_.clear();
    }
    if (ImGui::Button("Refresh")) {
        refreshFileNames();
    }
    if (!fileError_.empty()) {
        ImGui::TextWrapped("%s", fileError_.c_str());
    }

    if (ImGui::BeginListBox("Files")) {
        const auto selectedName =
            std::filesystem::path(graphLoadSettings_.filePath).filename().string();
        for (const auto& fileName : fileNames_) {
            const bool isSelected = fileName == selectedName;
            if (ImGui::Selectable(fileName.c_str(), isSelected)) {
                graphLoadSettings_.filePath =
                    (std::filesystem::path(graphDirectory_) / fileName).string();
            }
            if (isSelected) {
                ImGui::SetItemDefaultFocus();
            }
        }
        ImGui::EndListBox();
    }
}

void UIManager::renderGraphLoader(UiAction& action) {
    constexpr const char* sourceNames[] = {"File Path", "Grid", "Sierpinski", "Torus"};
    int selected = static_cast<int>(graphLoadSettings_.source);
    if (ImGui::Combo("Sources Name", &selected, sourceNames, IM_ARRAYSIZE(sourceNames))) {
        graphLoadSettings_.source = static_cast<GraphSource>(selected);
    }

    switch (graphLoadSettings_.source) {
    case GraphSource::File:
        renderFileNames();
        break;
    case GraphSource::Grid:
    case GraphSource::Torus:
        ImGui::SliderInt("Width Nodes", &graphLoadSettings_.gridWidth, 1, 200);
        ImGui::SliderInt("Height Nodes", &graphLoadSettings_.gridHeight, 1, 200);
        break;
    case GraphSource::Sierpinski:
        ImGui::SliderInt("Depth", &graphLoadSettings_.sierpinskiDepth, 0, 9);
        break;
    }
    if (ImGui::Button("Load Graph")) {
        action = UiAction::LoadGraph;
    }
}

void UIManager::renderLayout(UiAction& action, bool hasNodes) {
    int selected = static_cast<int>(layoutSettings_.kind);
    if (ImGui::Combo("Layout Name", &selected, layoutNames, IM_ARRAYSIZE(layoutNames))) {
        layoutSettings_.kind = static_cast<LayoutKind>(selected);
    }
    const auto draw = [&action, hasNodes](auto& config) {
        ImGui::SeparatorText("Parameters");
        if constexpr (requires {
                          config.width;
                          config.height;
                      }) {
            ImGui::InputFloat("Width", &config.width);
            ImGui::InputFloat("Height", &config.height);
        }
        drawControls(config);

        ImGui::BeginDisabled(!hasNodes);
        if (ImGui::Button("Apply")) {
            action = UiAction::ApplyLayout;
        }
        ImGui::EndDisabled();

        ImGui::SameLine();
        if (ImGui::Button("Reset Parameters")) {
            if constexpr (requires {
                              config.width;
                              config.height;
                          }) {
                config = {.width = config.width, .height = config.height};
            } else {
                config = {};
            }
        }
    };

    ImGui::PushID(layoutNames[selected]);
    switch (layoutSettings_.kind) {
    case LayoutKind::FruchtermanReingold:
        draw(layoutSettings_.fruchtermanConfig);
        break;
    case LayoutKind::HarelKoren:
        draw(layoutSettings_.harelConfig);
        break;
    case LayoutKind::Walshaw:
        draw(layoutSettings_.walshawConfig);
        break;
    case LayoutKind::KamadaKawai:
        draw(layoutSettings_.kamadaKawaiConfig);
        break;
    case LayoutKind::Eades:
        draw(layoutSettings_.eadesConfig);
        break;
    }
    ImGui::PopID();
}
