#pragma once

#include <algorithm>
#include <cmath>
#include <numbers>

struct Camera2D {
    float x = 0.0f;
    float y = 0.0f;

    void panBy(double dx, double dy) {
        const double cosine = std::cos(rotation_);
        const double sine = std::sin(rotation_);
        x += (cosine * dx + sine * dy) / zoom_;
        y += (cosine * dy - sine * dx) / zoom_;
    }
    float zoom() const { return zoom_; }
    float rotation() const { return rotation_; }

    void zoomBy(double factor) {
        if (std::isfinite(factor) && factor > 0.0) {
            zoom_ = static_cast<float>(std::clamp(zoom_ * factor, 0.01, 100.0));
        }
    }

    void zoomAt(double factor, double offsetX, double offsetY) {
        const double previousZoom = zoom_;
        zoomBy(factor);
        const double shift = zoom_ / previousZoom - 1.0;
        panBy(offsetX * shift, offsetY * shift);
    }

    void rotateBy(float radians) {
        if (std::isfinite(radians)) {
            rotation_ = std::remainder(rotation_ + radians, 2.0f * std::numbers::pi_v<float>);
        }
    }

  private:
    float zoom_ = 1.0f;
    float rotation_ = 0.0f;
};
