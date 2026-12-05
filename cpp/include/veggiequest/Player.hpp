#pragma once

#include "veggiequest/Types.hpp"

namespace veggiequest {

class Player {
public:
    Player();

    void reset(Vec2 spawn);
    void update(float deltaSeconds, const InputState& input, const Rect* platforms, int platformCount,
                float worldWidth);
    void startAttack();
    bool takeDamage();
    void respawn(Vec2 spawn);

    Rect bounds() const;
    Rect attackBounds() const;

    Vec2 position() const { return position_; }
    Vec2 velocity() const { return velocity_; }
    bool facingRight() const { return facingRight_; }
    bool onGround() const { return onGround_; }
    bool attacking() const { return attackTimer_ > 0.0F; }
    int health() const { return health_; }
    int maxHealth() const { return maxHealth_; }
    float animationTime() const { return animationTime_; }
    bool moving() const { return moving_; }

private:
    Vec2 position_{};
    Vec2 velocity_{};
    Vec2 size_{42.0F, 62.0F};
    float moveSpeed_ = 280.0F;
    float gravity_ = 1500.0F;
    float jumpVelocity_ = -610.0F;
    float attackTimer_ = 0.0F;
    float attackCooldown_ = 0.0F;
    float damageCooldown_ = 0.0F;
    float animationTime_ = 0.0F;
    int health_ = 3;
    int maxHealth_ = 3;
    bool onGround_ = false;
    bool facingRight_ = true;
    bool moving_ = false;
};

}  // namespace veggiequest
