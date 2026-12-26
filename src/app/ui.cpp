#include "ui.hpp"
#include <algorithm>
#include <filesystem>
#include <imgui.h>
#include <imgui_stdlib.h>
#include <system_error>
#include <utility>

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
}

void UIManager::renderFileNames() {
    auto& filePath = graphLoadSettings_.filePath;
    if (ImGui::InputText("File Path", &graphDirectory_)) {
        fileNames_.clear();
        filePath.clear();
        fileError_.clear();
    }

    const auto selectedName = std::filesystem::path(filePath).filename().string();
    if (ImGui::Button("Refresh")) {
        refreshFileNames();
        if (!std::ranges::contains(fileNames_, selectedName))
            filePath.clear();
    }
    if (!fileError_.empty()) {
        ImGui::TextWrapped("%s", fileError_.c_str());
    }

    if (ImGui::BeginListBox("Files")) {
        for (const auto& fileName : fileNames_) {
            const bool isSelected = fileName == selectedName;
            if (ImGui::Selectable(fileName.c_str(), isSelected)) {
                filePath = (std::filesystem::path(graphDirectory_) / fileName).string();
            }
            if (isSelected) {
                ImGui::SetItemDefaultFocus();
            }
        }
        ImGui::EndListBox();
    }
}

void UIManager::renderGraphLoader(UiAction& action) {
    static constexpr std::pair<GraphSource, const char*> sources[] = {
        {GraphSource::File, "File Path"},
        {GraphSource::Grid, "Grid"},
        {GraphSource::Sierpinski, "Sierpinski"},
        {GraphSource::Torus, "Torus"},
    };

    auto& selected = graphLoadSettings_.source;
    const char* preview = "";
    for (const auto& [source, label] : sources) {
        if (source == selected)
            preview = label;
    }

    if (ImGui::BeginCombo("Sources Name", preview)) {
        for (const auto& [source, label] : sources) {
            if (ImGui::Selectable(label, source == selected))
                selected = source;
            if (source == selected)
                ImGui::SetItemDefaultFocus();
        }
        ImGui::EndCombo();
    }

    switch (selected) {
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

static void drawParameters(auto& config) {
    constexpr bool hasDimensions = requires { config.width; config.height; };

    ImGui::SeparatorText("Parameters");
    if constexpr (hasDimensions) {
        ImGui::InputFloat("Width", &config.width);
        ImGui::InputFloat("Height", &config.height);
        if (ImGui::Button("Use Window Size")) {
            const auto size = ImGui::GetIO().DisplaySize;
            config.width = size.x;
            config.height = size.y;
        }
    }
    drawControls(config);

    if (ImGui::Button("Reset Parameters")) {
        if constexpr (hasDimensions)
            config = {.width = config.width, .height = config.height};
        else
            config = {};
    }
}

template <class Algorithm, auto member>
static constexpr LayoutEntry layout(const char* name) {
    return {
        name,
        [](LayoutSettings& s) { drawParameters(s.*member); },
        [](Graph& g, const LayoutSettings& s) { Algorithm(s.*member).apply(g); }
    };
}

static constexpr LayoutEntry layouts[] = {
    layout<FruchtermanReingold, &LayoutSettings::fruchtermanConfig>("Fruchterman-Reingold"),
    layout<HarellKoren, &LayoutSettings::harelConfig>("Harel-Koren"),
    layout<Walshaw, &LayoutSettings::walshawConfig>("Walshaw"),
    layout<KamadaKawai, &LayoutSettings::kamadaKawaiConfig>("Kamada-Kawai"),
    layout<Eades, &LayoutSettings::eadesConfig>("Eades"),
};

const LayoutEntry& UIManager::selectedLayout() const {
    return layouts[selectedLayoutIndex_];
}

void UIManager::renderLayout(UiAction& action, bool hasNodes) {
    if (ImGui::BeginCombo("Layout Name", selectedLayout().name)) {
        for (int i = 0; i < IM_ARRAYSIZE(layouts); ++i) {
            if (ImGui::Selectable(layouts[i].name, i == selectedLayoutIndex_))
                selectedLayoutIndex_ = i;
            if (i == selectedLayoutIndex_)
                ImGui::SetItemDefaultFocus();
        }
        ImGui::EndCombo();
    }

    const auto& selected = selectedLayout();
    ImGui::PushID(selected.name);
    selected.draw(layoutSettings_);

    ImGui::SameLine();
    ImGui::BeginDisabled(!hasNodes);
    if (ImGui::Button("Apply"))
        action = UiAction::ApplyLayout;
    ImGui::EndDisabled();
    ImGui::PopID();
}
