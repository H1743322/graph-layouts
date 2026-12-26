#include "layout.hpp"
#include <cmath>
#include <random>

void randomLayout(Graph& g, float width, float height) {
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_real_distribution<float> distX(-width / 2.0f, width / 2.0f);
    std::uniform_real_distribution<float> distY(-height / 2.0f, height / 2.0f);
    for (NodeIdx i = 0; i < g.nodeCount(); ++i) {
        g.position(i) = {distX(gen), distY(gen)};
    }
}

void gridLayout(Graph& g, float width, float height, int cols) {
    if (g.empty())
        return;

    if (cols <= 0)
        cols = static_cast<int>(std::ceil(std::sqrt(g.nodeCount())));

    const auto columns = static_cast<NodeIdx>(cols);
    const auto rows = 1 + (g.nodeCount() - 1) / columns;
    const float cellWidth = width / columns;
    const float cellHeight = height / rows;

    for (NodeIdx i = 0; i < g.nodeCount(); ++i) {
        const auto row = i / columns;
        const auto col = i % columns;
        g.position(i) = {(col + 0.5f) * cellWidth - width / 2,
                         (row + 0.5f) * cellHeight - height / 2};
    }
}
