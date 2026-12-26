#pragma once

#include "graph.hpp"
#include <expected>
#include <filesystem>
#include <string>

enum class MatrixMode { Pattern, Weighted };

std::expected<Graph, std::string> loadGraph(const std::filesystem::path& path,
                                            bool directed = false);
std::expected<Graph, std::string> loadMtx(const std::filesystem::path& path, bool directed = false,
                                          MatrixMode mode = MatrixMode::Pattern);
std::expected<Graph, std::string> loadScotch(const std::filesystem::path& path,
                                             bool directed = false);
