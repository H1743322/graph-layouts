#pragma once
#include "layout.hpp"
#include <vector>

struct FruchtermanReingoldConf {
    float width = 800;
    float height = 600;
    int maxIter = 500;
    float C = 0.5;
};

class FruchtermanReingold : public Layout {

  private:
    FruchtermanReingoldConf cfg_;

    float fa(float d, float k) const { return (d * d) / k; }
    float fr(float d, float k) const { return (k * k) / d; }
    float cool(float t) const { return t * 0.99f; }
    void updatePositions(Graph& g, const std::vector<Vec2>& forces, float temperature) const;
    void computeAttractiveForces(const Graph& g, std::vector<Vec2>& forces, float k) const;
    void computeRepulsiveForces(const Graph& g, std::vector<Vec2>& forces, float k) const;

  public:
    ~FruchtermanReingold() override = default;
    explicit FruchtermanReingold(const FruchtermanReingoldConf& cfg) : cfg_(cfg) {}
    void apply(Graph& g) override;
};
