#pragma once
#include "camera.hpp"
#include "graph.hpp"

class Render {
  public:
    explicit Render(Graph* g);

    void setWindowSize(float w, float h);
    void renderGraph(const Camera2D& camera, float nodeSize, bool showOrigin = true, bool showGrid = false);

  private:
    void applyCameraTransform(const Camera2D& camera);
    void renderGrid(const Camera2D& camera);
    void renderEdges();
    void renderNodes(float nodeSize, const Camera2D& cam);

  private:
    Graph* graph_;
    float viewportWidth_ = 1.0f;
    float viewportHeight_ = 1.0f;
};
