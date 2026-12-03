#pragma once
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
    Vec2 gradient;
    NodeIdx node;
    bool operator<(const NodeEnergy& other) const { return energy < other.energy; }
};

class HarellKoren : public Layout {

  private:
    HarellKorenConf cfg_;

    std::vector<std::vector<float>> L_;
    std::vector<std::vector<float>> K_;

  public:
    explicit HarellKoren(const HarellKorenConf& cfg) : cfg_(cfg) {}
    ~HarellKoren() override = default;
    void apply(Graph& g) override;

    std::vector<NodeIdx> kCenters(const Graph& g, const std::vector<std::vector<float>>& dist, std::size_t k);
    void computeLAndK(const std::vector<std::vector<float>>& dist, float L0, float k);

    float computeRadius(const std::vector<NodeIdx>& centers, const std::vector<std::vector<float>>& dist,
                        float rad);

    void localLayout(Graph& g, const std::vector<std::vector<float>>& dist, float radius);

    NodeEnergy computeDeltaK(const Graph& g, NodeIdx v, const std::vector<std::vector<float>>& dist,
                             const std::vector<NodeIdx>& neighborhood);
    std::vector<std::vector<NodeIdx>> computeKNeighborhoods(const Graph& g,
                                                              const std::vector<std::vector<float>>& dist,
                                                              float k);

    void noise(Graph& g, const std::vector<NodeIdx>& centers, const std::vector<std::vector<float>>& dist,
               std::size_t V);
};
