#pragma once

#include <expected>

struct Camera2D;
class Graph;

struct RenderOptions {
    float nodeSize = 0.0f;
    bool showOrigin = true;
    bool showGrid = true;
};

class Render {
  public:
    Render();
    ~Render();
    Render(const Render&) = delete;
    Render& operator=(const Render&) = delete;

    bool ready() const { return program_ != 0; }
    [[nodiscard]] std::expected<void, const char*> uploadGraph(const Graph& graph);
    [[nodiscard]] std::expected<void, const char*> uploadPositions(const Graph& graph);
    void setViewport(int windowWidth, int windowHeight, int framebufferWidth,
                     int framebufferHeight);
    void renderGraph(const Camera2D& camera, const RenderOptions& options);

  private:
    void deleteGeometry(unsigned int vao, unsigned int positions, unsigned int indices);

    unsigned int program_ = 0;
    int transformLocation_ = -1;
    int centerLocation_ = -1;
    int gridRadiusLocation_ = -1;
    int gridSpacingLocation_ = -1;
    int colorLocation_ = -1;

    unsigned int emptyVao_ = 0;
    unsigned int vao_ = 0;
    unsigned int positions_ = 0;
    unsigned int indices_ = 0;
    int nodeCount_ = 0;
    int indexCount_ = 0;
    float viewportWidth_ = 0.0f;
    float viewportHeight_ = 0.0f;
};
