#pragma once
#include "graph.hpp"

const float EPSILON = 1e-4f;


class Layout {

  public:
    virtual void apply(Graph& g) = 0;
    virtual ~Layout() = default;
};

void randomLayout(Graph& g, float width, float height);
void gridLayout(Graph& g, float width, float height, int cols = 0);
