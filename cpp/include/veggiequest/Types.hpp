#pragma once

#include <algorithm>
#include <cmath>

namespace veggiequest {

struct Vec2 {
    float x = 0.0F;
    float y = 0.0F;
};

struct Rect {
    float left = 0.0F;
    float top = 0.0F;
    float width = 0.0F;
    float height = 0.0F;

    float right() const { return left + width; }
    float bottom() const { return top + height; }
    float centerX() const { return left + width * 0.5F; }
    float centerY() const { return top + height * 0.5F; }

    bool intersects(const Rect& other) const {
        return left < other.right() && right() > other.left &&
               top < other.bottom() && bottom() > other.top;
    }
};

struct InputState {
    bool left = false;
    bool right = false;
    bool jumpPressed = false;
    bool attackPressed = false;
};

constexpr int kWindowWidth = 960;
constexpr int kWindowHeight = 540;
constexpr int kMaxLevels = 20;
constexpr int kLevelsPerWorld = 10;

inline int clampLevel(int level) {
    return std::clamp(level, 1, kMaxLevels);
}

}  // namespace veggiequest
