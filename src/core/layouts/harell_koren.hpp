#pragma once
#include "graph_algorithms.hpp"
#include "layout.hpp"

struct HarellKorenConf {
    float width = 800.0f;
    float height = 600.0f;
    int maxIter = 4;
    float rad = 7.0f;
    int ratio = 3;
    int minCenter = 10;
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

    std::vector<NodeIdx> kCenters(const Graph& g, const DistanceMatrix& dist, std::size_t k);
    void computeLAndK(const DistanceMatrix& dist, float L0);

    float computeRadius(const std::vector<NodeIdx>& centers, const DistanceMatrix& dist, float rad);

    void localLayout(Graph& g, const std::vector<NodeIdx>& centers, const DistanceMatrix& dist,
                     float radius);

    NodeEnergy computeDeltaK(const Graph& g, NodeIdx v, const std::vector<NodeIdx>& neighborhood);
    std::vector<std::vector<NodeIdx>> computeKNeighborhoods(const std::vector<NodeIdx>& centers,
                                                            const DistanceMatrix& dist,
                                                            float radius);

    void placeAroundCenters(Graph& g, const std::vector<NodeIdx>& centers,
                            const DistanceMatrix& dist);
};
