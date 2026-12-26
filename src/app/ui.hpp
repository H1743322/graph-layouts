#pragma once

#include "graph_actions.hpp"
#include "render.hpp"
#include <cstddef>
#include <string>
#include <vector>

enum class UiAction { None, LoadGraph, ApplyLayout, SetVSync, ResetView };

class UIManager {
  public:
    UIManager(float windowWidth, float windowHeight);
    UiAction render(std::size_t nodeCount, std::size_t edgeCount, const std::string& actionError);

    const RenderOptions& renderOptions() const { return renderOptions_; }
    const GraphLoadSettings& graphLoadSettings() const { return graphLoadSettings_; }
    const LayoutEntry& selectedLayout() const;
    const LayoutSettings& layoutSettings() const { return layoutSettings_; }
    bool vsyncEnabled() const { return vsyncEnabled_; }

  private:
    void renderView(UiAction& action);
    void renderGraphLoader(UiAction& action);
    void renderFileNames();
    void refreshFileNames();
    void renderLayout(UiAction& action, bool hasNodes);

    RenderOptions renderOptions_;
    bool vsyncEnabled_ = true;
    GraphLoadSettings graphLoadSettings_;
    LayoutSettings layoutSettings_;
    int selectedLayoutIndex_ = 0;
    std::string graphDirectory_ = "graphs/";
    std::vector<std::string> fileNames_;
    std::string fileError_;
};
