#pragma once

#include <expected>

struct Camera2D;
class Graph;

struct RenderOptions {
    float nodeSize = 5.0f;
    bool showOrigin = true;
    bool showGrid = true;
};

class Render {
  public:
    Render() = default;
    ~Render();
    Render(const Render&) = delete;
    Render& operator=(const Render&) = delete;

    [[nodiscard]] std::expected<void, const char*> uploadGraph(const Graph& graph);
    [[nodiscard]] std::expected<void, const char*> uploadPositions(const Graph& graph);
    void setViewport(int windowWidth, int windowHeight, int framebufferWidth,
                     int framebufferHeight);
    void renderGraph(const Camera2D& camera, const RenderOptions& options);

  private:
    void deleteGeometry(unsigned int vao, unsigned int positions, unsigned int indices = 0);
    void renderGrid(double originX, double originY, double zoom);

    unsigned int vao_ = 0;
    unsigned int positions_ = 0;
    unsigned int indices_ = 0;
    int nodeCount_ = 0;
    int indexCount_ = 0;
    float viewportWidth_ = 1.0f;
    float viewportHeight_ = 1.0f;
};
