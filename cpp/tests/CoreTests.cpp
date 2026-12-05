#include "veggiequest/Level.hpp"
#include "veggiequest/Player.hpp"
#include "veggiequest/SaveSystem.hpp"

#include <cassert>
#include <filesystem>
#include <iostream>

using namespace veggiequest;

int main() {
    Level first(1);
    assert(first.number() == 1);
    assert(first.worldNumber() == 1);
    assert(first.worldName() == "Snackland Meadows");
    assert(first.totalCoins() > 0);
    assert(first.player().health() == 3);

    Level secondWorld(11);
    assert(secondWorld.worldNumber() == 2);
    assert(secondWorld.worldName() == "Greenwild Frontier");
    assert(secondWorld.localLevelNumber() == 1);

    Level last(99);
    assert(last.number() == 20);
    assert(last.worldNumber() == 2);

    Player player;
    player.reset({100.0F, 100.0F});
    const Rect before = player.bounds();
    assert(before.left == 100.0F);
    assert(before.width > 0.0F);
    assert(player.takeDamage());
    assert(player.health() == 2);

    Player jumper;
    jumper.reset({50.0F, 138.0F});
    const Rect floor{0.0F, 200.0F, 800.0F, 100.0F};
    const InputState idle{};
    for (int frame = 0; frame < 8; ++frame) {
        jumper.update(1.0F / 60.0F, idle, &floor, 1, 800.0F);
    }
    assert(jumper.onGround());
    InputState jump;
    jump.jumpPressed = true;
    jumper.update(1.0F / 60.0F, jump, &floor, 1, 800.0F);
    assert(!jumper.onGround());
    assert(jumper.position().y < 138.0F);

    const auto savePath = std::filesystem::temp_directory_path() / "veggiequest_cpp_test_progress.dat";
    std::filesystem::remove(savePath);
    SaveSystem save(savePath.string());
    assert(save.highestUnlockedLevel() == 1);
    save.recordCompletion(1, 2);
    assert(save.highestUnlockedLevel() == 2);
    assert(save.starsForLevel(1) == 2);
    assert(save.save());

    SaveSystem loaded(savePath.string());
    assert(loaded.highestUnlockedLevel() == 2);
    assert(loaded.starsForLevel(1) == 2);
    std::filesystem::remove(savePath);

    std::cout << "All Veggie Quest C++ core tests passed.\n";
    return 0;
}
