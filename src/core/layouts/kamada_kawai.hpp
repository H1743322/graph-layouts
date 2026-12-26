#pragma once
#include "graph_algorithms.hpp"
#include "layout.hpp"

struct KamadaKawaiConf {
    float width = 800;
    float height = 600;
    int maxIter = 500;
    int maxInnerIter = 100;
    float K = 1.0f;
    float lengthScale = 1.0f;
};

class KamadaKawai : public Layout {

  private:
    KamadaKawaiConf cfg_;
    std::vector<std::vector<float>> L_;
    std::vector<std::vector<float>> K_;

    void computeLAndK(const DistanceMatrix& dist, float L0, float k);
    std::vector<float> computeEnergyAllNodes(const Graph& g) const;
    float computeEnergy(const Graph& g) const;

  public:
    ~KamadaKawai() override = default;
    explicit KamadaKawai(const KamadaKawaiConf& cfg) : cfg_(cfg) {}
    void initialize(Graph& g) const;
    void apply(Graph& g) override;
};
