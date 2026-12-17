#pragma once

#include "raylib.h"
#include "engine/palette.hpp"
#include "world/level.hpp"

#include <vector>

namespace saw {

struct DustParticle {
    float x = 0.0f;
    float y = 0.0f;
    float vx = 0.0f;
    float vy = 0.0f;
    float life = 0.0f;
    float maxLife = 0.25f;
    float size = 2.0f;
    bool useCrimson = false;
};

struct PlayerInput {
    float moveX = 0.0f;     // -1, 0, +1
    float moveY = 0.0f;     // -1 (up), 0, +1 (down)
    bool jumpPressed = false;
    bool jumpHeld = false;
    bool jumpReleased = false;
    bool shootPressed = false;
};

struct PlayerUpdateEvents {
    bool hitHazard = false;
    bool landedHard = false;
    bool jumped = false;
    bool firedShot = false;
    Vector2 muzzlePos{0.0f, 0.0f};
};

struct Player {
    // Hitbox position (top-left) and size in world pixels
    float x = 0.0f;
    float y = 0.0f;
    float w = 10.0f;
    float h = 14.0f;

    float vx = 0.0f;
    float vy = 0.0f;

    int facing = 1; // +1 right, -1 left
    bool onGround = false;
    bool wasOnGround = false;
    bool onLadder = false;

    float coyoteTimer = 0.0f;
    float jumpBufferTimer = 0.0f;
    float dropThroughTimer = 0.0f;
    float invulnTimer = 0.0f;
    float fireCooldown = 0.0f;
    float shootAnimTimer = 0.0f;
    float animTime = 0.0f;
    float runDustTimer = 0.0f;
    bool dead = false;

    std::vector<DustParticle> particles;

    void Spawn(Vector2 pos);
    void ApplyDamage(float knockX, bool fatal);
    bool IsInvulnerable() const { return invulnTimer > 0.0f || dead; }
    Rectangle GetBounds() const { return Rectangle{x, y, w, h}; }
    Vector2 GetCenter() const { return Vector2{x + w * 0.5f, y + h * 0.5f}; }

    PlayerUpdateEvents Update(const Level& level, const std::vector<Rectangle>& extraSolids,
                              const PlayerInput& input, bool canShoot, bool godMode,
                              bool hasBoots, float dt);
    void Draw(const Palette& pal, float camX, float camY, bool showHitbox, bool godMode) const;

private:
    void EmitDust(float px, float py, int count, float spreadX, float speedY, bool crimson = false);
    void UpdateParticles(float dt);
    bool OverlapsLadder(const Level& level) const;
    bool OverlapsHazard(const Level& level) const;
};

PlayerInput PollPlayerInput();

} // namespace saw
