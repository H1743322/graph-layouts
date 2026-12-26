#pragma once

#include "graph.hpp"
#include <vector>

using Distances = std::vector<float>;
using DistanceMatrix = std::vector<Distances>;

Distances bfs(const Graph& g, NodeIdx src);
Distances dijkstra(const Graph& g, NodeIdx src);
DistanceMatrix allPairsShortestPaths(const Graph& g);
std::vector<std::vector<NodeIdx>> connectedComponents(const Graph& g);
