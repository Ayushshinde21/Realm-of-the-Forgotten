#include "veggiequest/Game.hpp"

#include "veggiequest/Types.hpp"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <vector>

namespace veggiequest {
namespace {

const sf::Color kPanel(18, 31, 27, 225);
const sf::Color kGold(255, 209, 74);

}  // namespace

Game::Game()
    : window_(sf::VideoMode(kWindowWidth, kWindowHeight), "Veggie Quest: Rescue at Snackland",
              sf::Style::Titlebar | sf::Style::Close),
      saveSystem_("save_data_cpp/progress.dat") {
    window_.setVerticalSyncEnabled(true);
    window_.setFramerateLimit(60);
    loadAssets();
    fontLoaded_ = loadFont();
    selectedLevel_ = saveSystem_.highestUnlockedLevel();
}

std::string Game::assetPath(const std::string& relativePath) const {
#ifdef VEGGIEQUEST_ASSET_DIR
    return (std::filesystem::path(VEGGIEQUEST_ASSET_DIR) / relativePath).string();
#else
    return (std::filesystem::path("assets") / relativePath).string();
#endif
}

void Game::loadAssets() {
    const std::vector<std::string> files = {
        "fighter/Idle.png", "fighter/Run.png", "fighter/Jump.png", "fighter/Attack_1.png",
        "fighter/Dead.png", "gangster/Idle.png", "gangster/Run.png", "gangster/Jump.png",
        "gangster/Attack_1.png", "gangster/Dead.png", "backgrounds/background_1.png",
        "backgrounds/background_normal_1.png"};

    for (const auto& file : files) {
        sf::Texture image;
        image.setSmooth(false);
        if (image.loadFromFile(assetPath(file))) {
            textures_.emplace(file, std::move(image));
        }
    }
}

bool Game::loadFont() {
    const std::vector<std::string> candidates = {
#ifdef _WIN32
        "C:/Windows/Fonts/arial.ttf", "C:/Windows/Fonts/segoeui.ttf",
#else
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        "/usr/share/fonts/truetype/liberation2/LiberationSans-Regular.ttf",
        "/System/Library/Fonts/Supplemental/Arial.ttf",
#endif
    };
    for (const auto& candidate : candidates) {
        if (font_.loadFromFile(candidate)) {
            return true;
        }
    }
    return false;
}

const sf::Texture* Game::texture(const std::string& key) const {
    const auto found = textures_.find(key);
    return found == textures_.end() ? nullptr : &found->second;
}

void Game::run() {
    while (window_.isOpen()) {
        handleEvents();
        const float dt = frameClock_.restart().asSeconds();
        update(dt);
        draw();
    }
}

void Game::handleEvents() {
    sf::Event event{};
    while (window_.pollEvent(event)) {
        if (event.type == sf::Event::Closed) {
            window_.close();
        } else if (event.type == sf::Event::KeyPressed) {
            if (event.key.code == sf::Keyboard::F11) {
                fullscreen_ = !fullscreen_;
                window_.close();
                window_.create(sf::VideoMode(kWindowWidth, kWindowHeight),
                               "Veggie Quest: Rescue at Snackland",
                               fullscreen_ ? sf::Style::Fullscreen :
                                             (sf::Style::Titlebar | sf::Style::Close));
                window_.setVerticalSyncEnabled(true);
                window_.setFramerateLimit(60);
            } else {
                handleKeyPressed(event.key.code);
            }
        } else if (event.type == sf::Event::MouseButtonPressed && screen_ == Screen::Playing) {
            if (event.mouseButton.button == sf::Mouse::Left ||
                event.mouseButton.button == sf::Mouse::Right) {
                pendingAttack_ = true;
            }
        }
    }
}

void Game::handleKeyPressed(sf::Keyboard::Key key) {
    switch (screen_) {
        case Screen::MainMenu:
            if (key == sf::Keyboard::Enter || key == sf::Keyboard::Space) {
                goToLevelSelect();
            } else if (key == sf::Keyboard::Escape || key == sf::Keyboard::Q) {
                window_.close();
            }
            break;
        case Screen::LevelSelect:
            if (key == sf::Keyboard::Escape || key == sf::Keyboard::BackSpace) {
                screen_ = Screen::MainMenu;
            } else if (key == sf::Keyboard::Left) {
                selectedLevel_ = std::max(1, selectedLevel_ - 1);
            } else if (key == sf::Keyboard::Right) {
                selectedLevel_ = std::min(saveSystem_.highestUnlockedLevel(), selectedLevel_ + 1);
            } else if (key == sf::Keyboard::Up) {
                selectedLevel_ = std::max(1, selectedLevel_ - 4);
            } else if (key == sf::Keyboard::Down) {
                selectedLevel_ = std::min(saveSystem_.highestUnlockedLevel(), selectedLevel_ + 4);
            } else if (key == sf::Keyboard::Enter || key == sf::Keyboard::Space) {
                startLevel(selectedLevel_);
            }
            break;
        case Screen::Playing:
            if (key == sf::Keyboard::Escape) {
                screen_ = Screen::Paused;
            } else if (key == sf::Keyboard::Space || key == sf::Keyboard::W ||
                       key == sf::Keyboard::Up) {
                pendingJump_ = true;
            } else if (key == sf::Keyboard::J || key == sf::Keyboard::K) {
                pendingAttack_ = true;
            }
            break;
        case Screen::Paused:
            if (key == sf::Keyboard::Escape || key == sf::Keyboard::Enter) {
                screen_ = Screen::Playing;
            } else if (key == sf::Keyboard::Q) {
                goToLevelSelect();
            }
            break;
        case Screen::Victory:
            if (key == sf::Keyboard::Enter || key == sf::Keyboard::Space) {
                if (completedLevel_ < kMaxLevels) {
                    startLevel(completedLevel_ + 1);
                } else {
                    screen_ = Screen::CampaignComplete;
                }
            } else if (key == sf::Keyboard::Escape) {
                goToLevelSelect();
            }
            break;
        case Screen::Failed:
            if (key == sf::Keyboard::R || key == sf::Keyboard::Enter) {
                startLevel(level_ ? level_->number() : 1);
            } else if (key == sf::Keyboard::Escape || key == sf::Keyboard::Q) {
                goToLevelSelect();
            }
            break;
        case Screen::CampaignComplete:
            if (key == sf::Keyboard::Enter || key == sf::Keyboard::Escape) {
                screen_ = Screen::MainMenu;
            }
            break;
    }
}

void Game::update(float deltaSeconds) {
    if (screen_ != Screen::Playing || !level_) {
        return;
    }

    InputState input;
    input.left = sf::Keyboard::isKeyPressed(sf::Keyboard::A) ||
                 sf::Keyboard::isKeyPressed(sf::Keyboard::Left);
    input.right = sf::Keyboard::isKeyPressed(sf::Keyboard::D) ||
                  sf::Keyboard::isKeyPressed(sf::Keyboard::Right);
    input.jumpPressed = pendingJump_;
    input.attackPressed = pendingAttack_;
    pendingJump_ = false;
    pendingAttack_ = false;

    level_->update(deltaSeconds, input);
    if (level_->failed()) {
        screen_ = Screen::Failed;
    } else if (level_->complete()) {
        completedLevel_ = level_->number();
        saveSystem_.recordCompletion(completedLevel_, level_->stars());
        saveSystem_.save();
        screen_ = Screen::Victory;
    }
}

void Game::goToLevelSelect() {
    selectedLevel_ = std::clamp(selectedLevel_, 1, saveSystem_.highestUnlockedLevel());
    screen_ = Screen::LevelSelect;
}

void Game::startLevel(int levelNumber) {
    level_ = std::make_unique<Level>(levelNumber);
    selectedLevel_ = level_->number();
    screen_ = Screen::Playing;
    pendingJump_ = false;
    pendingAttack_ = false;
    frameClock_.restart();
}

float Game::cameraX() const {
    if (!level_) {
        return 0.0F;
    }
    const float target = level_->player().bounds().centerX() -
                         static_cast<float>(kWindowWidth) * 0.42F;
    return std::clamp(target, 0.0F,
                      std::max(0.0F, level_->worldWidth() - static_cast<float>(kWindowWidth)));
}

void Game::drawText(const std::string& value, float x, float y, unsigned int size,
                    sf::Color color, bool centered) {
    if (!fontLoaded_) {
        return;
    }
    sf::Text text(value, font_, size);
    text.setFillColor(color);
    if (centered) {
        const sf::FloatRect bounds = text.getLocalBounds();
        text.setOrigin(bounds.left + bounds.width * 0.5F, bounds.top + bounds.height * 0.5F);
    }
    text.setPosition(x, y);
    window_.draw(text);
}

void Game::drawMainMenu() {
    window_.clear(sf::Color(90, 156, 110));
    sf::RectangleShape band({static_cast<float>(kWindowWidth), 178.0F});
    band.setPosition(0.0F, 130.0F);
    band.setFillColor(sf::Color(21, 50, 38, 220));
    window_.draw(band);
    drawText("VEGGIE QUEST", 480.0F, 170.0F, 54, kGold, true);
    drawText("RESCUE AT SNACKLAND", 480.0F, 235.0F, 25, sf::Color::White, true);
    drawText("A 20-level platform adventure across two worlds", 480.0F, 300.0F, 19,
             sf::Color(235, 245, 236), true);
    drawText("PRESS ENTER TO PLAY", 480.0F, 405.0F, 23, kGold, true);
    drawText("A / D or arrows: Move     SPACE: Jump     J or Mouse: Attack",
             480.0F, 470.0F, 15, sf::Color::White, true);
}

void Game::drawLevelSelect() {
    window_.clear(sf::Color(28, 53, 42));
    drawText("SELECT LEVEL", 480.0F, 34.0F, 34, kGold, true);
    drawText("Snackland Meadows  |  Levels 1-10", 250.0F, 95.0F, 19, sf::Color(220, 240, 220), true);
    drawText("Greenwild Frontier  |  Levels 11-20", 710.0F, 95.0F, 19, sf::Color(220, 240, 220), true);

    const int unlocked = saveSystem_.highestUnlockedLevel();
    for (int level = 1; level <= kMaxLevels; ++level) {
        const int local = (level - 1) % 10;
        const int world = level <= 10 ? 0 : 1;
        const int column = local % 5;
        const int row = local / 5;
        const float x = (world == 0 ? 70.0F : 530.0F) + static_cast<float>(column) * 76.0F;
        const float y = 155.0F + static_cast<float>(row) * 128.0F;

        sf::RectangleShape tile({58.0F, 72.0F});
        tile.setPosition(x, y);
        tile.setFillColor(level > unlocked ? sf::Color(65, 72, 67)
                                           : (level == selectedLevel_ ? sf::Color(218, 164, 56)
                                                                      : sf::Color(79, 126, 87)));
        tile.setOutlineThickness(level == selectedLevel_ ? 4.0F : 1.0F);
        tile.setOutlineColor(level == selectedLevel_ ? sf::Color::White : sf::Color(180, 207, 181));
        window_.draw(tile);
        drawText(level > unlocked ? "LOCK" : std::to_string(level), x + 29.0F, y + 10.0F,
                 level > unlocked ? 12 : 25, sf::Color::White, true);
        const int stars = saveSystem_.starsForLevel(level);
        if (stars > 0) {
            std::string starLine;
            for (int i = 0; i < stars; ++i) {
                starLine += "*";
            }
            drawText(starLine, x + 29.0F, y + 45.0F, 16, kGold, true);
        }
    }
    drawText("ARROWS: SELECT   ENTER: START   ESC: BACK", 480.0F, 470.0F, 18,
             sf::Color::White, true);
    drawText("Unlocked through level " + std::to_string(unlocked), 480.0F, 505.0F, 14,
             sf::Color(193, 220, 198), true);
}

void Game::drawPlayer(float camera) {
    if (!level_) {
        return;
    }
    const Player& player = level_->player();
    const bool worldTwo = level_->worldNumber() == 2;
    std::string prefix = worldTwo ? "gangster/" : "fighter/";
    std::string animation = "Idle.png";
    if (player.attacking()) {
        animation = "Attack_1.png";
    } else if (!player.onGround()) {
        animation = "Jump.png";
    } else if (player.moving()) {
        animation = "Run.png";
    }

    const sf::Texture* sheet = texture(prefix + animation);
    if (!sheet) {
        sf::RectangleShape fallback({42.0F, 62.0F});
        fallback.setPosition(player.position().x - camera, player.position().y);
        fallback.setFillColor(sf::Color(240, 220, 90));
        window_.draw(fallback);
        return;
    }

    constexpr int frameWidth = 128;
    const int frameCount = std::max(1, static_cast<int>(sheet->getSize().x) / frameWidth);
    const float frameRate = player.attacking() ? 15.0F : (player.moving() ? 12.0F : 7.0F);
    const int frame = static_cast<int>(player.animationTime() * frameRate) % frameCount;
    sf::Sprite sprite(*sheet);
    sprite.setTextureRect(sf::IntRect(frame * frameWidth, 0, frameWidth, 128));
    sprite.setOrigin(64.0F, 112.0F);
    const float scaleX = player.facingRight() ? 0.78F : -0.78F;
    sprite.setScale(scaleX, 0.78F);
    sprite.setPosition(player.bounds().centerX() - camera, player.bounds().bottom());
    window_.draw(sprite);
}

void Game::drawLevel() {
    if (!level_) {
        return;
    }

    const float camera = cameraX();
    const bool worldTwo = level_->worldNumber() == 2;
    const sf::Color sky = worldTwo ? sf::Color(47, 67, 78) : sf::Color(135, 190, 220);
    window_.clear(sky);

    const sf::Texture* background = texture(worldTwo ? "backgrounds/background_normal_1.png"
                                                      : "backgrounds/background_1.png");
    if (background) {
        sf::Sprite backdrop(*background);
        const sf::Vector2u imageSize = background->getSize();
        backdrop.setScale(static_cast<float>(kWindowWidth) / static_cast<float>(imageSize.x),
                          static_cast<float>(kWindowHeight) / static_cast<float>(imageSize.y));
        const float shift = std::fmod(camera * 0.12F, static_cast<float>(kWindowWidth));
        backdrop.setPosition(-shift, 0.0F);
        window_.draw(backdrop);
        backdrop.setPosition(static_cast<float>(kWindowWidth) - shift, 0.0F);
        window_.draw(backdrop);
    }

    for (const auto& platform : level_->platforms()) {
        sf::RectangleShape shape({platform.bounds.width, platform.bounds.height});
        shape.setPosition(platform.bounds.left - camera, platform.bounds.top);
        shape.setFillColor(platform.ground ? (worldTwo ? sf::Color(52, 86, 55) : sf::Color(89, 139, 67))
                                           : (worldTwo ? sf::Color(104, 123, 82) : sf::Color(151, 119, 72)));
        window_.draw(shape);
        sf::RectangleShape top({platform.bounds.width, platform.ground ? 8.0F : 5.0F});
        top.setPosition(platform.bounds.left - camera, platform.bounds.top);
        top.setFillColor(worldTwo ? sf::Color(124, 153, 92) : sf::Color(181, 164, 91));
        window_.draw(top);
    }

    for (const auto& coin : level_->coins()) {
        if (coin.collected) {
            continue;
        }
        sf::CircleShape body(12.0F);
        body.setPosition(coin.position.x - camera, coin.position.y);
        body.setFillColor(kGold);
        body.setOutlineThickness(2.0F);
        body.setOutlineColor(sf::Color(173, 119, 25));
        window_.draw(body);
        sf::CircleShape center(4.0F);
        center.setPosition(coin.position.x - camera + 8.0F, coin.position.y + 8.0F);
        center.setFillColor(sf::Color(255, 243, 167));
        window_.draw(center);
    }

    for (const auto& enemy : level_->enemies()) {
        if (!enemy.alive()) {
            continue;
        }
        const Rect bounds = enemy.bounds();
        sf::CircleShape body(20.0F);
        body.setPosition(bounds.left - camera, bounds.top + 2.0F);
        body.setFillColor(worldTwo ? sf::Color(109, 133, 88) : sf::Color(77, 172, 105));
        body.setOutlineThickness(2.0F);
        body.setOutlineColor(sf::Color(34, 75, 50));
        window_.draw(body);
        sf::CircleShape eye(3.0F);
        eye.setFillColor(sf::Color::White);
        eye.setPosition(bounds.left - camera + (enemy.facingRight() ? 25.0F : 10.0F), bounds.top + 14.0F);
        window_.draw(eye);
    }

    sf::RectangleShape checkpointPost({8.0F, 76.0F});
    checkpointPost.setPosition(level_->checkpointX() - camera, level_->groundY() - 76.0F);
    checkpointPost.setFillColor(sf::Color(221, 221, 207));
    window_.draw(checkpointPost);
    sf::ConvexShape flag;
    flag.setPointCount(3);
    flag.setPoint(0, {8.0F, 0.0F});
    flag.setPoint(1, {47.0F, 13.0F});
    flag.setPoint(2, {8.0F, 27.0F});
    flag.setPosition(level_->checkpointX() + 8.0F - camera, level_->groundY() - 76.0F);
    flag.setFillColor(level_->checkpointActive() ? sf::Color(75, 210, 105) : sf::Color(210, 87, 72));
    window_.draw(flag);

    sf::RectangleShape finishPost({10.0F, 90.0F});
    finishPost.setPosition(level_->finishX() - camera, level_->groundY() - 90.0F);
    finishPost.setFillColor(sf::Color(245, 242, 220));
    window_.draw(finishPost);
    sf::RectangleShape finishFlag({45.0F, 24.0F});
    finishFlag.setPosition(level_->finishX() + 10.0F - camera, level_->groundY() - 90.0F);
    finishFlag.setFillColor(kGold);
    window_.draw(finishFlag);

    drawPlayer(camera);

    sf::RectangleShape hud({static_cast<float>(kWindowWidth), 50.0F});
    hud.setFillColor(sf::Color(16, 28, 25, 205));
    window_.draw(hud);
    drawText("LEVEL " + std::to_string(level_->number()) + "  |  " + level_->worldName(),
             18.0F, 11.0F, 17, sf::Color::White);
    drawText("SCORE " + std::to_string(level_->score()), 440.0F, 11.0F, 17, kGold);
    drawText("COINS " + std::to_string(level_->collectedCoins()) + "/" +
                 std::to_string(level_->totalCoins()),
             740.0F, 11.0F, 17, sf::Color::White);

    std::string health = "HEALTH ";
    for (int i = 0; i < level_->player().health(); ++i) {
        health += "<3 ";
    }
    drawText(health, 18.0F, 58.0F, 15, sf::Color(255, 125, 110));
}

void Game::drawOverlay(const std::string& title, const std::string& subtitle) {
    sf::RectangleShape shade({static_cast<float>(kWindowWidth), static_cast<float>(kWindowHeight)});
    shade.setFillColor(kPanel);
    window_.draw(shade);
    drawText(title, 480.0F, 190.0F, 42, kGold, true);
    drawText(subtitle, 480.0F, 265.0F, 20, sf::Color::White, true);
}

void Game::draw() {
    switch (screen_) {
        case Screen::MainMenu:
            drawMainMenu();
            break;
        case Screen::LevelSelect:
            drawLevelSelect();
            break;
        case Screen::Playing:
            drawLevel();
            break;
        case Screen::Paused:
            drawLevel();
            drawOverlay("PAUSED", "ENTER / ESC: RESUME     Q: LEVEL SELECT");
            break;
        case Screen::Victory:
            drawLevel();
            drawOverlay("LEVEL COMPLETE!", "SCORE " + std::to_string(level_->score()) +
                        "     STARS " + std::to_string(level_->stars()) +
                        "     ENTER: NEXT LEVEL     ESC: LEVEL SELECT");
            break;
        case Screen::Failed:
            drawLevel();
            drawOverlay("TRY AGAIN", "R / ENTER: RETRY     ESC / Q: LEVEL SELECT");
            break;
        case Screen::CampaignComplete:
            window_.clear(sf::Color(26, 65, 48));
            drawText("CAMPAIGN COMPLETE", 480.0F, 190.0F, 42, kGold, true);
            drawText("You rescued Snackland across both worlds.", 480.0F, 270.0F, 21,
                     sf::Color::White, true);
            drawText("PRESS ENTER TO RETURN TO THE MAIN MENU", 480.0F, 390.0F, 18,
                     sf::Color::White, true);
            break;
    }
    window_.display();
}

}  // namespace veggiequest
