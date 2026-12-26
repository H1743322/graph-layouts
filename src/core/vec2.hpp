#pragma once
#include <cmath>

struct Vec2 {
    float x = 0.0f;
    float y = 0.0f;

    constexpr float lengthSquared() const noexcept { return x * x + y * y; }
    float length() const noexcept { return std::sqrt(lengthSquared()); }

    constexpr Vec2& operator+=(Vec2 other) noexcept {
        x += other.x;
        y += other.y;
        return *this;
    }

    constexpr Vec2& operator-=(Vec2 other) noexcept {
        x -= other.x;
        y -= other.y;
        return *this;
    }

    constexpr Vec2& operator*=(float scale) noexcept {
        x *= scale;
        y *= scale;
        return *this;
    }

    constexpr Vec2& operator/=(float scale) noexcept {
        x /= scale;
        y /= scale;
        return *this;
    }

    constexpr Vec2 operator-() const noexcept { return {-x, -y}; }
    constexpr Vec2 operator+(Vec2 other) const noexcept { return {x + other.x, y + other.y}; }
    constexpr Vec2 operator-(Vec2 other) const noexcept { return {x - other.x, y - other.y}; }
    constexpr Vec2 operator*(float scale) const noexcept { return {x * scale, y * scale}; }
    constexpr Vec2 operator/(float scale) const noexcept { return {x / scale, y / scale}; }
};
