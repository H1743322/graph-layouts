#pragma once

struct Vec2 {
    float x = 0.0f;
    float y = 0.0f;

    constexpr float lengthSquared() const { return x * x + y * y; }

    constexpr Vec2& operator+=(Vec2 other) {
        x += other.x;
        y += other.y;
        return *this;
    }

    constexpr Vec2& operator-=(Vec2 other) {
        x -= other.x;
        y -= other.y;
        return *this;
    }

    constexpr Vec2 operator-(Vec2 other) const { return {x - other.x, y - other.y}; }
    constexpr Vec2 operator*(float scale) const { return {x * scale, y * scale}; }
    constexpr Vec2 operator/(float scale) const { return {x / scale, y / scale}; }
};
