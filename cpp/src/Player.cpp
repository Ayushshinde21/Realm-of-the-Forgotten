#include "veggiequest/Player.hpp"

#include <algorithm>

namespace veggiequest {

Player::Player() = default;

void Player::reset(Vec2 spawn) {
    position_ = spawn;
    velocity_ = {};
    attackTimer_ = 0.0F;
    attackCooldown_ = 0.0F;
    damageCooldown_ = 0.0F;
    animationTime_ = 0.0F;
    health_ = maxHealth_;
    onGround_ = false;
    facingRight_ = true;
    moving_ = false;
}

void Player::update(float deltaSeconds, const InputState& input, const Rect* platforms,
                    int platformCount, float worldWidth) {
    const float dt = std::clamp(deltaSeconds, 0.0F, 0.033F);
    animationTime_ += dt;
    attackTimer_ = std::max(0.0F, attackTimer_ - dt);
    attackCooldown_ = std::max(0.0F, attackCooldown_ - dt);
    damageCooldown_ = std::max(0.0F, damageCooldown_ - dt);

    const int horizontal = static_cast<int>(input.right) - static_cast<int>(input.left);
    velocity_.x = static_cast<float>(horizontal) * moveSpeed_;
    moving_ = horizontal != 0;
    if (horizontal > 0) {
        facingRight_ = true;
    } else if (horizontal < 0) {
        facingRight_ = false;
    }

    if (input.jumpPressed && onGround_) {
        velocity_.y = jumpVelocity_;
        onGround_ = false;
    }
    if (input.attackPressed) {
        startAttack();
    }

    position_.x += velocity_.x * dt;
    position_.x = std::clamp(position_.x, 0.0F, std::max(0.0F, worldWidth - size_.x));

    const float previousBottom = position_.y + size_.y;
    velocity_.y += gravity_ * dt;
    position_.y += velocity_.y * dt;
    onGround_ = false;

    for (int i = 0; i < platformCount; ++i) {
        const Rect& platform = platforms[i];
        const Rect current = bounds();
        if (!current.intersects(platform)) {
            continue;
        }

        if (velocity_.y >= 0.0F && previousBottom <= platform.top + 8.0F) {
            position_.y = platform.top - size_.y;
            velocity_.y = 0.0F;
            onGround_ = true;
        } else if (velocity_.y < 0.0F && position_.y >= platform.bottom() - 4.0F) {
            position_.y = platform.bottom();
            velocity_.y = 0.0F;
        }
    }
}

void Player::startAttack() {
    if (attackCooldown_ <= 0.0F) {
        attackTimer_ = 0.22F;
        attackCooldown_ = 0.38F;
    }
}

bool Player::takeDamage() {
    if (damageCooldown_ > 0.0F || health_ <= 0) {
        return false;
    }
    --health_;
    damageCooldown_ = 1.0F;
    return true;
}

void Player::respawn(Vec2 spawn) {
    position_ = spawn;
    velocity_ = {};
    onGround_ = false;
    attackTimer_ = 0.0F;
    damageCooldown_ = 0.9F;
}

Rect Player::bounds() const {
    return {position_.x, position_.y, size_.x, size_.y};
}

Rect Player::attackBounds() const {
    constexpr float reach = 58.0F;
    constexpr float height = 48.0F;
    const float y = position_.y + 7.0F;
    return facingRight_ ? Rect{position_.x + size_.x - 2.0F, y, reach, height}
                        : Rect{position_.x - reach + 2.0F, y, reach, height};
}

}  // namespace veggiequest
