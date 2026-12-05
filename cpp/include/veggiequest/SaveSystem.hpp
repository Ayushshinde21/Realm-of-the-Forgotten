#pragma once

#include <map>
#include <string>

namespace veggiequest {

class SaveSystem {
public:
    explicit SaveSystem(std::string filePath = "cpp_progress.dat");
    void load();
    bool save() const;
    int highestUnlockedLevel() const { return highestUnlockedLevel_; }
    int starsForLevel(int level) const;
    void recordCompletion(int level, int stars);

private:
    std::string filePath_;
    int highestUnlockedLevel_ = 1;
    std::map<int, int> stars_;
};

}  // namespace veggiequest
