#pragma once

#include "graph_actions.hpp"
#include "render.hpp"
#include <cstddef>
#include <string>
#include <vector>

enum class UiAction { None, LoadGraph, ApplyLayout, SetVSync };

class UIManager {
  public:
    UIManager(float windowWidth, float windowHeight);
    UiAction render(std::size_t nodeCount, std::size_t edgeCount, const std::string& actionError);

    const RenderOptions& renderOptions() const { return renderOptions_; }
    const GraphLoadSettings& graphLoadSettings() const { return graphLoadSettings_; }
    const LayoutSettings& layoutSettings() const { return layoutSettings_; }
    bool vsyncEnabled() const { return vsyncEnabled_; }

  private:
    UiAction renderView();
    UiAction renderGraphLoader();
    void renderFileNames();
    void refreshFileNames();
    UiAction renderLayout(bool hasNodes);

    RenderOptions renderOptions_;
    bool vsyncEnabled_ = true;
    GraphLoadSettings graphLoadSettings_;
    LayoutSettings layoutSettings_;
    std::string graphDirectory_ = "graphs/";
    std::vector<std::string> fileNames_;
    std::string fileError_;
};
