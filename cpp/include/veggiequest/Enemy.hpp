#pragma once

#include "veggiequest/Types.hpp"

namespace veggiequest {

class Enemy {
public:
    Enemy(float x, float y, float leftLimit, float rightLimit, float speed);
    void update(float deltaSeconds);
    void defeat() { alive_ = false; }

    Rect bounds() const { return {position_.x, position_.y, 40.0F, 42.0F}; }
    Vec2 position() const { return position_; }
    bool alive() const { return alive_; }
    bool facingRight() const { return direction_ > 0.0F; }
    float animationTime() const { return animationTime_; }

private:
    Vec2 position_{};
    float leftLimit_ = 0.0F;
    float rightLimit_ = 0.0F;
    float speed_ = 90.0F;
    float direction_ = 1.0F;
    float animationTime_ = 0.0F;
    bool alive_ = true;
};

}  // namespace veggiequest
