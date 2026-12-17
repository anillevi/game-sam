#pragma once

#include "engine/palette.hpp"
#include "systems/mission.hpp"

#include <array>
#include <string>
#include <vector>

namespace saw {

constexpr int NUM_EPISODES = 3;
constexpr int LEVELS_PER_EPISODE = 16; // 15 standard + 1 fortress
constexpr int NUM_SAVE_SLOTS = 3;
constexpr int MAX_HIGH_SCORES = 5;

struct GameSettings {
    PaletteMode palette = PaletteMode::Enhanced;
    bool crtEnabled = true;
    bool integerScaling = true;
    bool screenShake = true;
    bool classicLives = false; // false = Modern (unlimited retries)
    bool pcSpeakerAudio = false; // Phase 5 audio mode
    int sfxVolume = 80;
    int musicVolume = 65;
};

struct LevelRecord {
    bool cleared = false;
    int bestScore = 0;
    int bestTimeSec = 0;
    bool sawBonus = false;
    bool allLoot = false;
};

struct SaveSlot {
    bool used = false;
    int slotIndex = 0;
    int currentEpisode = 1; // 1..3
    Difficulty difficulty = Difficulty::Normal;
    bool classicLives = false;
    int totalScore = 0;
    int ammo = 18;
    int lives = 3;
    bool seenBriefing[NUM_EPISODES] = {false, false, false};

    LevelRecord records[NUM_EPISODES][LEVELS_PER_EPISODE];

    void InitNew(int idx, int episode, Difficulty diff, bool useClassicLives) {
        used = true;
        slotIndex = idx;
        currentEpisode = episode;
        difficulty = diff;
        classicLives = useClassicLives;
        totalScore = 0;
        ammo = 18;
        lives = 3;
        for (int e = 0; e < NUM_EPISODES; ++e) {
            seenBriefing[e] = false;
            for (int l = 0; l < LEVELS_PER_EPISODE; ++l) {
                records[e][l] = LevelRecord{};
            }
        }
    }

    int CountCleared(int episode) const {
        if (episode < 1 || episode > NUM_EPISODES) return 0;
        int c = 0;
        for (int l = 0; l < 15; ++l) {
            if (records[episode - 1][l].cleared) ++c;
        }
        return c;
    }

    int CountClearedTotal() const {
        int c = 0;
        for (int e = 0; e < NUM_EPISODES; ++e) {
            for (int l = 0; l < LEVELS_PER_EPISODE; ++l) {
                if (records[e][l].cleared) ++c;
            }
        }
        return c;
    }

    bool IsFortressUnlocked(int episode) const {
        return CountCleared(episode) >= 15;
    }

    // Recomputes totalScore as sum of best scores across all levels
    void RecomputeTotalScore() {
        int sum = 0;
        for (int e = 0; e < NUM_EPISODES; ++e) {
            for (int l = 0; l < LEVELS_PER_EPISODE; ++l) {
                sum += records[e][l].bestScore;
            }
        }
        totalScore = sum;
    }
};

struct HighScoreEntry {
    std::string label = "SUNILA";
    int score = 0;
    int cleared = 0;
};

std::string GetSaveDirectory();
void LoadSettings(GameSettings& out);
void SaveSettings(const GameSettings& s);

bool LoadSaveSlot(int idx, SaveSlot& out);
bool WriteSaveSlot(const SaveSlot& slot);
void DeleteSaveSlot(int idx);

std::vector<HighScoreEntry> LoadHighScores();
void RecordHighScore(const std::string& label, int score, int cleared);

} // namespace saw
