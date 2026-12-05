#pragma once

#include "veggiequest/Level.hpp"
#include "veggiequest/SaveSystem.hpp"

#include <SFML/Graphics.hpp>

#include <map>
#include <memory>
#include <string>

namespace veggiequest {

class Game {
public:
    Game();
    void run();

private:
    enum class Screen {
        MainMenu,
        LevelSelect,
        Playing,
        Paused,
        Victory,
        Failed,
        CampaignComplete
    };

    void handleEvents();
    void handleKeyPressed(sf::Keyboard::Key key);
    void update(float deltaSeconds);
    void draw();
    void drawMainMenu();
    void drawLevelSelect();
    void drawLevel();
    void drawPlayer(float cameraX);
    void drawOverlay(const std::string& title, const std::string& subtitle);
    void drawText(const std::string& value, float x, float y, unsigned int size,
                  sf::Color color = sf::Color::White, bool centered = false);
    void loadAssets();
    bool loadFont();
    void startLevel(int levelNumber);
    void goToLevelSelect();
    float cameraX() const;
    std::string assetPath(const std::string& relativePath) const;
    const sf::Texture* texture(const std::string& key) const;

    sf::RenderWindow window_;
    sf::Clock frameClock_;
    sf::Font font_;
    bool fontLoaded_ = false;
    bool fullscreen_ = false;
    Screen screen_ = Screen::MainMenu;
    SaveSystem saveSystem_;
    std::unique_ptr<Level> level_;
    int selectedLevel_ = 1;
    int completedLevel_ = 1;
    bool pendingJump_ = false;
    bool pendingAttack_ = false;
    std::map<std::string, sf::Texture> textures_;
};

}  // namespace veggiequest
