#pragma once

#include "veggiequest/Enemy.hpp"
#include "veggiequest/Player.hpp"
#include "veggiequest/Types.hpp"

#include <string>
#include <vector>

namespace veggiequest {

struct Platform {
    Rect bounds;
    bool ground = false;
};

struct Coin {
    Vec2 position;
    bool collected = false;
};

class Level {
public:
    explicit Level(int levelNumber);

    void update(float deltaSeconds, const InputState& input);
    void restart();

    int number() const { return levelNumber_; }
    int worldNumber() const { return levelNumber_ <= kLevelsPerWorld ? 1 : 2; }
    int localLevelNumber() const { return ((levelNumber_ - 1) % kLevelsPerWorld) + 1; }
    std::string worldName() const;
    std::string levelName() const;
    float worldWidth() const { return worldWidth_; }
    float groundY() const { return groundY_; }
    float finishX() const { return finishX_; }
    float checkpointX() const { return checkpointX_; }
    bool checkpointActive() const { return checkpointActive_; }
    bool complete() const { return complete_; }
    bool failed() const { return failed_; }
    int score() const { return score_; }
    int collectedCoins() const { return collectedCoins_; }
    int totalCoins() const { return static_cast<int>(coins_.size()); }
    int remainingEnemies() const;
    int stars() const { return stars_; }
    float elapsedSeconds() const { return elapsedSeconds_; }
    const Player& player() const { return player_; }
    Player& player() { return player_; }
    const std::vector<Platform>& platforms() const { return platforms_; }
    const std::vector<Enemy>& enemies() const { return enemies_; }
    const std::vector<Coin>& coins() const { return coins_; }

private:
    void generate();
    void activateCheckpoint();
    void finishLevel();
    Vec2 checkpointSpawn() const;

    int levelNumber_ = 1;
    float worldWidth_ = 3000.0F;
    float groundY_ = 450.0F;
    float finishX_ = 2850.0F;
    float checkpointX_ = 1500.0F;
    float elapsedSeconds_ = 0.0F;
    float damageCooldown_ = 0.0F;
    int score_ = 0;
    int collectedCoins_ = 0;
    int stars_ = 0;
    bool checkpointActive_ = false;
    bool complete_ = false;
    bool failed_ = false;
    bool damageTaken_ = false;
    Vec2 startSpawn_{90.0F, 388.0F};
    Vec2 activeCheckpointSpawn_{90.0F, 388.0F};
    Player player_;
    std::vector<Platform> platforms_;
    std::vector<Enemy> enemies_;
    std::vector<Coin> coins_;
};

}  // namespace veggiequest
