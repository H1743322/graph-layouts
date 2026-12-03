#pragma once
#include "graph.hpp"
#include "layout.hpp"
#include <cmath>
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

    float fa(float d, float k) { return (d * d) / k; }
    float fr(float d, float k) { return (k * k) / d; }
    float cool(float t) { return t * 0.99f; };
    void computeLAndK(const std::vector<std::vector<float>>& dist, float L0, float k);
    void newtonRaphsonNode(Graph& g, NodeIndex m);
    std::vector<float> computeEnergyAllNodes(Graph& g);
    float computeEnergy(Graph& g);

  public:
    ~KamadaKawai() override = default;
    explicit KamadaKawai(const KamadaKawaiConf& cfg) : cfg_(cfg) {}
    void initialize(Graph& g) const;
    void apply(Graph& g) override;
};
