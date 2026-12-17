#pragma once

#include "raylib.h"
#include "engine/palette.hpp"
#include "systems/mission.hpp"
#include "world/level.hpp"

#include <cstdint>
#include <vector>

namespace saw {

enum class EnemyKind : uint8_t {
    Guard = 0,     // 'G' 1 HP, steady patrol
    Sharpshooter,  // 'K' 2 HP, telegraphs and shoots horizontally
    Ninja,         // 'N' 2 HP, fast patrol, agile hops toward player
    Robot,         // 'B' 3 HP, tough armored patrol with HP bar
    Watchdog,      // 'C' 1 HP, sprints when player is in sight
    Camera,        // 'Y' 2 HP, sweeping turret eye that fires laser bolts
    BossCore,      // 'X' 12 HP, hovering fortress boss with 2-phase spread attacks
};

struct Enemy {
    EnemyKind kind = EnemyKind::Guard;
    float x = 0.0f;
    float y = 0.0f;
    float w = 10.0f;
    float h = 14.0f;
    float vx = 0.0f;
    float vy = 0.0f;
    int facing = -1;
    int hp = 1;
    int maxHp = 1;
    bool alive = true;
    bool onGround = false;

    float animTime = 0.0f;
    float flashTimer = 0.0f;
    float cooldown = 0.0f;
    float telegraphTimer = 0.0f; // Glow/warning before firing
    float aimAngle = 0.0f;       // Used by Camera turret
    bool alerted = false;

    Rectangle GetBounds() const { return Rectangle{x, y, w, h}; }
    Vector2 GetCenter() const { return Vector2{x + w * 0.5f, y + h * 0.5f}; }
};

struct EnemyShotRequest {
    float x = 0.0f;
    float y = 0.0f;
    float vx = 0.0f;
    float vy = 0.0f;
    Color color = RED;
};

struct EnemyKillEvent {
    float x = 0.0f;
    float y = 0.0f;
    int points = 0;
    bool bigExplosion = false;
    bool wasBoss = false;
};

struct EnemyEvents {
    bool playerDamaged = false;
    float damageKnockX = 0.0f;
    std::vector<EnemyShotRequest> shots;
    std::vector<EnemyKillEvent> kills;
};

class EnemyManager {
public:
    std::vector<Enemy> enemies;

    void PopulateFromLevel(const Level& level, MissionState& mission);
    EnemyEvents Update(const Level& level, const std::vector<Rectangle>& extraSolids,
                       Rectangle playerBox, bool playerDead, bool godMode,
                       const Palette& pal, float dt);

    // Damages an enemy by index; returns true if killed (and appends to outKills)
    bool DamageEnemy(size_t idx, int dmg, MissionState& mission, std::vector<EnemyKillEvent>& outKills);

    // Damages all enemies inside an explosion circle
    void DamageInRadius(float cx, float cy, float radius, int dmg,
                        MissionState& mission, std::vector<EnemyKillEvent>& outKills);

    void Draw(const Palette& pal, float camX, float camY, double simTime, bool showHitbox) const;

    // Returns pointer to active BossCore if present (for boss HP HUD bar)
    const Enemy* GetActiveBoss() const;
};

} // namespace saw
