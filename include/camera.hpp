#pragma once

#include <algorithm>
#include <cmath>

struct Camera2D {
    float x = 0.0f;
    float y = 0.0f;
    float rotation = 0.0f;

    void moveBy(float dx, float dy) {
        x += dx;
        y += dy;
    }
    float zoom() const { return zoom_; }

    void zoomBy(double factor) {
        if (std::isfinite(factor) && factor > 0.0) {
            zoom_ = static_cast<float>(std::clamp(zoom_ * factor, 0.01, 100.0));
        }
    }

    void rotateBy(float dtheta) { rotation += dtheta; }

  private:
    float zoom_ = 1.0f;
};
