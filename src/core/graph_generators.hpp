#pragma once

#include "graph.hpp"

Graph makeGrid(int rows, int cols, bool directed = false);
Graph makeTorus(int rows, int cols, bool directed = false);
Graph makeSierpinski(int depth, bool directed = false);
