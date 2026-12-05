#include "veggiequest/Game.hpp"

#include <exception>
#include <iostream>

int main() {
    try {
        veggiequest::Game game;
        game.run();
    } catch (const std::exception& error) {
        std::cerr << "Veggie Quest C++ stopped: " << error.what() << '\n';
        return 1;
    }
    return 0;
}
