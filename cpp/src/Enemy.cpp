#include "veggiequest/Enemy.hpp"

#include <algorithm>

namespace veggiequest {

Enemy::Enemy(float x, float y, float leftLimit, float rightLimit, float speed)
    : position_{x, y}, leftLimit_(leftLimit), rightLimit_(std::max(leftLimit, rightLimit)),
      speed_(std::max(20.0F, speed)) {}

void Enemy::update(float deltaSeconds) {
    if (!alive_) {
        return;
    }
    const float dt = std::clamp(deltaSeconds, 0.0F, 0.033F);
    animationTime_ += dt;
    position_.x += speed_ * direction_ * dt;
    if (position_.x <= leftLimit_) {
        position_.x = leftLimit_;
        direction_ = 1.0F;
    } else if (position_.x + 40.0F >= rightLimit_) {
        position_.x = rightLimit_ - 40.0F;
        direction_ = -1.0F;
    }
}

}  // namespace veggiequest
