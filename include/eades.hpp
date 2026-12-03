#pragma once
#include "graph.hpp"
#include "layout.hpp"
#include <cmath>

struct EadesConf {
    int max_iter = 500;
    float c1 = 40.0f;
    float c2 = 50.0f;
    float c3 = 2500.0f;
    float c4 = 0.1f;
};

class Eades : public Layout {

  private:
    EadesConf cfg_;

    float repelForce(float d);
    float attractForce(float d);

  public:
    ~Eades() override = default;
    explicit Eades(const EadesConf& cfg) : cfg_(cfg) {}
    void apply(Graph& g) override;
};
