#pragma once
#include "graph.hpp"
#include "layout.hpp"

struct HarellKorenConf {
    float width = 800.0f;
    float height = 600.0f;
    int maxIter = 4;
    float rad = 7.0f;
    int ratio = 3;
    int minCenter = 10;
    float K = 1.0f;
};

struct NodeEnergy {
    float energy;
    float dx;
    float dy;
    NodeIndex node;
    bool operator<(const NodeEnergy& other) const { return energy < other.energy; }
};

class HarellKoren : public Layout {

  private:
    HarellKorenConf cfg_;

    std::vector<NodeIndex> centers_;
    std::vector<std::vector<float>> dist_;
    std::vector<std::vector<float>> L_;
    std::vector<std::vector<float>> K_;

  public:
    explicit HarellKoren(const HarellKorenConf& cfg) : cfg_(cfg) {}
    ~HarellKoren() override = default;
    void apply(Graph& g) override;

    std::vector<NodeIndex> kCenters(const Graph& g, const std::vector<std::vector<float>>& dist, std::size_t k);
    void computeLAndK(const std::vector<std::vector<float>>& dist, float L0, float k);

    float computeRadius(const std::vector<NodeIndex>& centers, const std::vector<std::vector<float>>& dist,
                        float rad);

    void localLayout(Graph& g, const std::vector<std::vector<float>>& dist, float radius);

    NodeEnergy computeDeltaK(const Graph& g, NodeIndex v, const std::vector<std::vector<float>>& dist,
                             const std::vector<NodeIndex>& neighborhood);
    std::vector<std::vector<NodeIndex>> computeKNeighborhoods(const Graph& g,
                                                              const std::vector<std::vector<float>>& dist,
                                                              float k);

    std::vector<float> computeEnergyDeltaAllNodes(Graph& g, const std::vector<std::vector<float>>& d,
                                                  const std::vector<std::vector<NodeIndex>>& neighborhoods);

    void noise(Graph& g, const std::vector<NodeIndex>& centers, const std::vector<std::vector<float>>& dist,
               std::size_t V);
};
