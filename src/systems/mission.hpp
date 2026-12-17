#pragma once

#include "raylib.h"
#include "engine/palette.hpp"

#include <cstdint>
#include <string>
#include <vector>

namespace saw {

enum class Difficulty : uint8_t {
    Easy = 0,   // 4 HP
    Normal = 1, // 3 HP (classic DOS default)
    Hard = 2    // 2 HP
};

inline int MaxHpForDifficulty(Difficulty d) {
    switch (d) {
        case Difficulty::Easy: return 4;
        case Difficulty::Hard: return 2;
        default: return 3;
    }
}

enum class KeyColor : uint8_t {
    Red = 0,
    Blue = 1,
    Yellow = 2,
    Green = 3,
    Count = 4
};

inline Color GetKeyTint(KeyColor kc, const Palette& pal) {
    switch (kc) {
        case KeyColor::Red:    return pal.accentCrimson;
        case KeyColor::Blue:   return pal.accentCyan;
        case KeyColor::Yellow: return pal.accentGold;
        case KeyColor::Green:  return pal.radarGlow;
        default:               return WHITE;
    }
}

inline const char* GetKeyName(KeyColor kc) {
    switch (kc) {
        case KeyColor::Red:    return "RED";
        case KeyColor::Blue:   return "BLUE";
        case KeyColor::Yellow: return "YELLOW";
        case KeyColor::Green:  return "GREEN";
        default:               return "";
    }
}

// Colorblind-friendly mini symbol for keys & doors (Diamond, Circle, Triangle, Square)
inline void DrawKeySymbol(int cx, int cy, KeyColor kc, Color col) {
    switch (kc) {
        case KeyColor::Red: // Diamond
            DrawPixel(cx, cy - 2, col);
            DrawRectangle(cx - 1, cy - 1, 3, 3, col);
            DrawPixel(cx - 2, cy, col);
            DrawPixel(cx + 2, cy, col);
            DrawPixel(cx, cy + 2, col);
            break;
        case KeyColor::Blue: // Circle
            DrawCircle(cx, cy, 2.2f, col);
            break;
        case KeyColor::Yellow: // Triangle
            DrawPixel(cx, cy - 2, col);
            DrawRectangle(cx - 1, cy - 1, 3, 2, col);
            DrawRectangle(cx - 2, cy + 1, 5, 1, col);
            break;
        case KeyColor::Green: // Square
            DrawRectangle(cx - 2, cy - 2, 4, 4, col);
            break;
        default:
            break;
    }
}

struct FloatingText {
    float x = 0.0f;
    float y = 0.0f;
    float vy = -22.0f;
    float life = 0.0f;
    float maxLife = 1.0f;
    std::string text;
    Color color = WHITE;
};

struct SparkParticle {
    float x = 0.0f;
    float y = 0.0f;
    float vx = 0.0f;
    float vy = 0.0f;
    float life = 0.0f;
    float maxLife = 0.35f;
    float size = 2.0f;
    float gravity = 160.0f;
    Color color = WHITE;
};

struct ExplosionRing {
    float x = 0.0f;
    float y = 0.0f;
    float radius = 2.0f;
    float maxRadius = 30.0f;
    float life = 0.0f;
    float maxLife = 0.32f;
    Color color = WHITE;
};

struct MissionState {
    Difficulty difficulty = Difficulty::Normal;
    int hp = 3;
    int maxHp = 3;
    int ammo = 15;
    int score = 0;

    int keys[static_cast<int>(KeyColor::Count)] = {0, 0, 0, 0};
    int floppyDisks = 0;
    bool hasDynamite = false;
    bool hasGlasses = false;
    bool hasBoots = false;
    bool radarDestroyed = false;
    bool lasersDisabled = false;
    bool godMode = false;

    // S-A-W secret letter tracker (10,000 pts if collected in S -> A -> W order!)
    bool gotS = false;
    bool gotA = false;
    bool gotW = false;
    int sawOrderProgress = 0; // 0=none, 1=got S first, 2=got S->A, 3=got S->A->W!
    bool sawBonusAwarded = false;
    bool sawOrderBroken = false;

    int lootCollected = 0;
    int lootTotal = 0;
    int enemiesDefeated = 0;
    int enemiesTotal = 0;
    double elapsedSeconds = 0.0;

    bool missionComplete = false;
    bool missionFailed = false;
    float escapeTimer = 0.0f; // >0 after destroying Fortress Boss Core (self-destruct!)

    // Recent uppercase letter buffer for classic cheat codes (PJX, ZGI, UVK, BOND)
    std::string cheatBuffer;

    void Reset(Difficulty diff, int startingAmmo = 15) {
        difficulty = diff;
        maxHp = MaxHpForDifficulty(diff);
        hp = maxHp;
        ammo = startingAmmo;
        score = 0;
        for (int i = 0; i < 4; ++i) keys[i] = 0;
        floppyDisks = 0;
        hasDynamite = false;
        hasGlasses = false;
        hasBoots = false;
        radarDestroyed = false;
        lasersDisabled = false;
        gotS = gotA = gotW = false;
        sawOrderProgress = 0;
        sawBonusAwarded = false;
        sawOrderBroken = false;
        lootCollected = 0;
        lootTotal = 0;
        enemiesDefeated = 0;
        enemiesTotal = 0;
        elapsedSeconds = 0.0;
        missionComplete = false;
        missionFailed = false;
        escapeTimer = 0.0f;
    }

    // Returns true if the 10,000-point sequential S-A-W bonus just triggered
    bool CollectSawLetter(char letter) {
        score += 200;
        if (letter == 'S') {
            gotS = true;
            if (!sawOrderBroken && sawOrderProgress == 0) sawOrderProgress = 1;
        } else if (letter == 'A') {
            gotA = true;
            if (!sawOrderBroken && sawOrderProgress == 1) sawOrderProgress = 2;
            else sawOrderBroken = true;
        } else if (letter == 'W') {
            gotW = true;
            if (!sawOrderBroken && sawOrderProgress == 2) {
                sawOrderProgress = 3;
                sawBonusAwarded = true;
                score += 10000;
                return true;
            } else {
                sawOrderBroken = true;
            }
        }
        return false;
    }

    // Polls typed keys and returns a cheat message if one activated
    std::string PollCheats() {
        int key = GetCharPressed();
        while (key > 0) {
            if (key >= 'a' && key <= 'z') key -= 32;
            if (key >= 'A' && key <= 'Z') {
                cheatBuffer.push_back(static_cast<char>(key));
                if (cheatBuffer.size() > 8) {
                    cheatBuffer.erase(0, cheatBuffer.size() - 8);
                }
                auto endsWith = [&](const char* code) {
                    const std::string c(code);
                    return cheatBuffer.size() >= c.size() &&
                           cheatBuffer.compare(cheatBuffer.size() - c.size(), c.size(), c) == 0;
                };
                if (endsWith("PJX")) {
                    godMode = !godMode;
                    return godMode ? "CHEAT: GOD MODE ON!" : "CHEAT: GOD MODE OFF";
                }
                if (endsWith("ZGI")) {
                    floppyDisks += 1;
                    hasDynamite = true;
                    for (int i = 0; i < 4; ++i) keys[i] += 1;
                    return "CHEAT: ALL KEYS + DISK + TNT!";
                }
                if (endsWith("UVK")) {
                    ammo += 25;
                    return "CHEAT: +25 AMMO!";
                }
                if (endsWith("BOND")) {
                    missionComplete = true;
                    return "CHEAT: MISSION SKIP!";
                }
            }
            key = GetCharPressed();
        }
        return "";
    }
};

} // namespace saw
