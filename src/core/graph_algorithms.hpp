#pragma once

#include "graph.hpp"

using Distances = std::vector<float>;
using DistanceMatrix = std::vector<Distances>;

void bfs(const Graph& g, NodeIdx src, Distances& dist);
void dijkstra(const Graph& g, NodeIdx src, Distances& dist);
DistanceMatrix allPairsShortestPaths(const Graph& g);
std::vector<std::vector<NodeIdx>> connectedComponents(const Graph& g);
