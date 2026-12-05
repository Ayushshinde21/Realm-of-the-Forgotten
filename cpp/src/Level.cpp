#include "veggiequest/Level.hpp"

#include <algorithm>
#include <cmath>
#include <random>

namespace veggiequest {
namespace {

bool overlaps(const Rect& a, const Rect& b) {
    return a.intersects(b);
}

}  // namespace

Level::Level(int levelNumber) : levelNumber_(clampLevel(levelNumber)) {
    generate();
    restart();
}

std::string Level::worldName() const {
    return worldNumber() == 1 ? "Snackland Meadows" : "Greenwild Frontier";
}

std::string Level::levelName() const {
    return worldNumber() == 1 ? "Meadow Challenge " + std::to_string(localLevelNumber())
                              : "Frontier Challenge " + std::to_string(localLevelNumber());
}

void Level::generate() {
    platforms_.clear();
    enemies_.clear();
    coins_.clear();

    const int difficulty = localLevelNumber();
    worldWidth_ = 2850.0F + static_cast<float>(difficulty - 1) * 125.0F;
    groundY_ = 458.0F;
    finishX_ = worldWidth_ - 115.0F;
    checkpointX_ = worldWidth_ * 0.52F;
    startSpawn_ = {90.0F, groundY_ - 62.0F};

    std::mt19937 randomEngine(static_cast<unsigned int>(levelNumber_ * 7919));
    std::uniform_real_distribution<float> coinOffset(-12.0F, 12.0F);

    const float segmentWidth = std::max(320.0F, 485.0F - static_cast<float>(difficulty) * 7.0F);
    const float gapWidth = 52.0F + static_cast<float>(difficulty) * 2.5F;
    float cursor = 0.0F;
    int section = 0;
    while (cursor < worldWidth_) {
        const float remaining = worldWidth_ - cursor;
        const float width = std::min(segmentWidth, remaining);
        platforms_.push_back({{cursor, groundY_, width, 100.0F}, true});

        if (section > 0) {
            const float mid = cursor + width * 0.48F;
            const float elevatedY = groundY_ - (92.0F + static_cast<float>((section + difficulty) % 3) * 26.0F);
            const float elevatedWidth = 130.0F + static_cast<float>((section + difficulty) % 3) * 24.0F;
            platforms_.push_back({{mid - elevatedWidth * 0.5F, elevatedY, elevatedWidth, 22.0F}, false});
            coins_.push_back({{mid - 17.0F, elevatedY - 38.0F + coinOffset(randomEngine)}, false});
        }

        if (section % 2 == 0 && cursor > 280.0F) {
            const float coinX = cursor + width * 0.68F;
            coins_.push_back({{coinX, groundY_ - 42.0F + coinOffset(randomEngine)}, false});
        }

        if (section > 0 && section % 2 == 1) {
            const float enemyX = cursor + std::min(width - 70.0F, width * 0.45F);
            const float enemySpeed = 58.0F + static_cast<float>(difficulty) * 7.0F;
            enemies_.emplace_back(enemyX, groundY_ - 42.0F, cursor + 12.0F,
                                  cursor + width - 12.0F, enemySpeed);
        }

        cursor += width + gapWidth;
        ++section;
    }

    for (int i = 0; i < 4 + difficulty / 2; ++i) {
        const float x = 460.0F + static_cast<float>(i) * (360.0F - difficulty * 7.0F);
        if (x < finishX_ - 170.0F) {
            coins_.push_back({{x, groundY_ - 44.0F}, false});
        }
    }

    coins_.push_back({{finishX_ - 220.0F, groundY_ - 44.0F}, false});
}

void Level::restart() {
    elapsedSeconds_ = 0.0F;
    damageCooldown_ = 0.0F;
    score_ = 0;
    collectedCoins_ = 0;
    stars_ = 0;
    checkpointActive_ = false;
    complete_ = false;
    failed_ = false;
    damageTaken_ = false;
    activeCheckpointSpawn_ = startSpawn_;
    for (auto& coin : coins_) {
        coin.collected = false;
    }
    for (auto& enemy : enemies_) {
        (void)enemy;
    }
    generate();
    player_.reset(startSpawn_);
}

Vec2 Level::checkpointSpawn() const {
    const Rect playerFootprint{0.0F, 0.0F, 42.0F, 62.0F};
    float bestX = startSpawn_.x;
    float bestDistance = worldWidth_;
    for (const auto& platform : platforms_) {
        if (!platform.ground) {
            continue;
        }
        const float safeLeft = platform.bounds.left + 52.0F;
        const float safeRight = platform.bounds.right() - playerFootprint.width - 18.0F;
        if (safeRight < safeLeft) {
            continue;
        }
        const float candidate = std::clamp(checkpointX_, safeLeft, safeRight);
        const float distance = std::abs(candidate - checkpointX_);
        if (distance < bestDistance) {
            bestDistance = distance;
            bestX = candidate;
        }
    }
    return {bestX, groundY_ - playerFootprint.height};
}

void Level::activateCheckpoint() {
    if (!checkpointActive_) {
        checkpointActive_ = true;
        activeCheckpointSpawn_ = checkpointSpawn();
        score_ += 25;
    }
}

void Level::finishLevel() {
    if (complete_) {
        return;
    }
    complete_ = true;
    score_ += 100;
    const int totalEnemies = static_cast<int>(enemies_.size());
    const int killedEnemies = totalEnemies - remainingEnemies();
    const bool allCoins = collectedCoins_ == static_cast<int>(coins_.size());
    const bool allEnemies = killedEnemies == totalEnemies;
    const bool noDamage = !damageTaken_;
    const bool quickFinish = elapsedSeconds_ <= 90.0F + static_cast<float>(localLevelNumber()) * 7.0F;
    const bool quests[] = {allEnemies, noDamage, allCoins, quickFinish};
    const int firstQuest = (levelNumber_ - 1) % 4;
    const int secondQuest = (firstQuest + 2) % 4;
    stars_ = 1 + static_cast<int>(quests[firstQuest]) + static_cast<int>(quests[secondQuest]);
    stars_ = std::clamp(stars_, 1, 3);
}

void Level::update(float deltaSeconds, const InputState& input) {
    if (complete_ || failed_) {
        return;
    }

    const float dt = std::clamp(deltaSeconds, 0.0F, 0.033F);
    elapsedSeconds_ += dt;
    damageCooldown_ = std::max(0.0F, damageCooldown_ - dt);

    std::vector<Rect> platformRects;
    platformRects.reserve(platforms_.size());
    for (const auto& platform : platforms_) {
        platformRects.push_back(platform.bounds);
    }
    player_.update(dt, input, platformRects.data(), static_cast<int>(platformRects.size()), worldWidth_);

    for (auto& enemy : enemies_) {
        enemy.update(dt);
        if (enemy.alive() && player_.attacking() && overlaps(player_.attackBounds(), enemy.bounds())) {
            enemy.defeat();
            score_ += 50;
        }
    }

    const Rect playerBounds = player_.bounds();
    for (auto& coin : coins_) {
        if (!coin.collected) {
            const Rect coinBounds{coin.position.x, coin.position.y, 26.0F, 26.0F};
            if (overlaps(playerBounds, coinBounds)) {
                coin.collected = true;
                ++collectedCoins_;
                score_ += 10;
            }
        }
    }

    if (!checkpointActive_ && player_.position().x >= checkpointX_) {
        activateCheckpoint();
    }

    bool hitEnemy = false;
    for (const auto& enemy : enemies_) {
        if (enemy.alive() && overlaps(playerBounds, enemy.bounds())) {
            hitEnemy = true;
            break;
        }
    }
    if (hitEnemy && damageCooldown_ <= 0.0F && player_.takeDamage()) {
        damageTaken_ = true;
        damageCooldown_ = 1.0F;
        if (player_.health() <= 0) {
            failed_ = true;
        } else {
            player_.respawn(activeCheckpointSpawn_);
        }
    }

    if (player_.position().y > kWindowHeight + 120.0F) {
        damageTaken_ = true;
        if (damageCooldown_ <= 0.0F && player_.takeDamage() && player_.health() <= 0) {
            failed_ = true;
        } else {
            player_.respawn(activeCheckpointSpawn_);
            damageCooldown_ = std::max(damageCooldown_, 0.9F);
        }
    }

    if (player_.position().x >= finishX_) {
        finishLevel();
    }
}

int Level::remainingEnemies() const {
    return static_cast<int>(std::count_if(enemies_.begin(), enemies_.end(),
                                           [](const Enemy& enemy) { return enemy.alive(); }));
}

}  // namespace veggiequest
