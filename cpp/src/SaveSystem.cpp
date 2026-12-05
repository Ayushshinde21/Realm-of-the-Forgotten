#include "veggiequest/SaveSystem.hpp"

#include "veggiequest/Types.hpp"

#include <algorithm>
#include <filesystem>
#include <fstream>

namespace veggiequest {

SaveSystem::SaveSystem(std::string filePath) : filePath_(std::move(filePath)) {
    load();
}

void SaveSystem::load() {
    highestUnlockedLevel_ = 1;
    stars_.clear();

    std::ifstream input(filePath_);
    if (!input) {
        return;
    }

    std::string key;
    int value = 0;
    while (input >> key >> value) {
        if (key == "unlocked") {
            highestUnlockedLevel_ = std::clamp(value, 1, kMaxLevels);
        } else if (key.rfind("star", 0) == 0) {
            int level = 0;
            try {
                level = std::stoi(key.substr(4));
            } catch (...) {
                continue;
            }
            if (level >= 1 && level <= kMaxLevels) {
                stars_[level] = std::clamp(value, 0, 3);
            }
        }
    }
}

bool SaveSystem::save() const {
    const std::filesystem::path path(filePath_);
    if (path.has_parent_path()) {
        std::error_code error;
        std::filesystem::create_directories(path.parent_path(), error);
        if (error) {
            return false;
        }
    }

    const std::string temporaryPath = filePath_ + ".tmp";
    {
        std::ofstream output(temporaryPath, std::ios::trunc);
        if (!output) {
            return false;
        }
        output << "unlocked " << highestUnlockedLevel_ << '\n';
        for (const auto& [level, stars] : stars_) {
            output << "star" << level << ' ' << stars << '\n';
        }
        if (!output) {
            return false;
        }
    }

    std::error_code error;
    std::filesystem::rename(temporaryPath, filePath_, error);
    if (error) {
        std::filesystem::remove(filePath_, error);
        error.clear();
        std::filesystem::rename(temporaryPath, filePath_, error);
    }
    return !error;
}

int SaveSystem::starsForLevel(int level) const {
    const auto found = stars_.find(level);
    return found == stars_.end() ? 0 : found->second;
}

void SaveSystem::recordCompletion(int level, int stars) {
    if (level < 1 || level > kMaxLevels) {
        return;
    }
    stars_[level] = std::max(starsForLevel(level), std::clamp(stars, 0, 3));
    highestUnlockedLevel_ = std::max(highestUnlockedLevel_, std::min(kMaxLevels, level + 1));
}

}  // namespace veggiequest
