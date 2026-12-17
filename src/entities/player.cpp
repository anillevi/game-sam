#include "entities/player.hpp"
#include "engine/config.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace saw {

namespace {

constexpr float MOVE_SPEED = 112.0f;
constexpr float GROUND_ACCEL = 1150.0f;
constexpr float GROUND_DECEL = 1350.0f;
constexpr float AIR_ACCEL = 800.0f;
constexpr float AIR_DECEL = 380.0f;

constexpr float JUMP_VEL = -265.0f;
constexpr float GRAVITY = 760.0f;
constexpr float FALL_GRAVITY_MULT = 1.35f;
constexpr float MAX_FALL_SPEED = 310.0f;
constexpr float JUMP_CUT_MULT = 0.5f;

constexpr float COYOTE_TIME = 0.10f;
constexpr float JUMP_BUFFER_TIME = 0.10f;
constexpr float DROP_THROUGH_TIME = 0.18f;
constexpr float LADDER_SPEED = 76.0f;
constexpr int CORNER_NUDGE_PX = 3;

float RandRange(float lo, float hi) {
    return lo + (static_cast<float>(std::rand() % 1001) / 1000.0f) * (hi - lo);
}

float MoveToward(float current, float target, float maxDelta) {
    if (std::fabs(target - current) <= maxDelta) return target;
    return current + ((target > current) ? maxDelta : -maxDelta);
}

bool RectOverlapsSolid(const Level& level, const std::vector<Rectangle>& extraSolids,
                       float rx, float ry, float rw, float rh) {
    const int left = static_cast<int>(std::floor(rx / TILE_SIZE));
    const int right = static_cast<int>(std::floor((rx + rw - 0.001f) / TILE_SIZE));
    const int top = static_cast<int>(std::floor(ry / TILE_SIZE));
    const int bottom = static_cast<int>(std::floor((ry + rh - 0.001f) / TILE_SIZE));

    for (int ty = top; ty <= bottom; ++ty) {
        for (int tx = left; tx <= right; ++tx) {
            if (IsTileSolid(level.GetTile(tx, ty))) return true;
        }
    }
    const Rectangle r{rx, ry, rw, rh};
    for (const auto& s : extraSolids) {
        if (CheckCollisionRecs(r, s)) return true;
    }
    return false;
}

} // namespace

PlayerInput PollPlayerInput() {
    PlayerInput in{};
    const bool left = IsKeyDown(KEY_LEFT) || IsKeyDown(KEY_A);
    const bool right = IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_D);
    const bool up = IsKeyDown(KEY_UP) || IsKeyDown(KEY_W);
    const bool down = IsKeyDown(KEY_DOWN) || IsKeyDown(KEY_S);

    if (left) in.moveX -= 1.0f;
    if (right) in.moveX += 1.0f;
    if (up) in.moveY -= 1.0f;
    if (down) in.moveY += 1.0f;

    // Jump: Space, Z, or classic DOS Left/Right Ctrl
    in.jumpPressed = IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_Z) ||
                     IsKeyPressed(KEY_LEFT_CONTROL) || IsKeyPressed(KEY_RIGHT_CONTROL);
    in.jumpHeld = IsKeyDown(KEY_SPACE) || IsKeyDown(KEY_Z) ||
                  IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL);
    in.jumpReleased = IsKeyReleased(KEY_SPACE) || IsKeyReleased(KEY_Z) ||
                      IsKeyReleased(KEY_LEFT_CONTROL) || IsKeyReleased(KEY_RIGHT_CONTROL);

    // Shoot: X, Left/Right Shift, Left/Right Alt (classic DOS), or J
    in.shootPressed = IsKeyPressed(KEY_X) || IsKeyPressed(KEY_J) ||
                      IsKeyPressed(KEY_LEFT_SHIFT) || IsKeyPressed(KEY_RIGHT_SHIFT) ||
                      IsKeyPressed(KEY_LEFT_ALT) || IsKeyPressed(KEY_RIGHT_ALT);

    // Basic gamepad support (gamepad 0)
    if (IsGamepadAvailable(0)) {
        const float axisX = GetGamepadAxisMovement(0, GAMEPAD_AXIS_LEFT_X);
        const float axisY = GetGamepadAxisMovement(0, GAMEPAD_AXIS_LEFT_Y);
        if (axisX < -0.25f || IsGamepadButtonDown(0, GAMEPAD_BUTTON_LEFT_FACE_LEFT)) in.moveX = -1.0f;
        if (axisX > 0.25f || IsGamepadButtonDown(0, GAMEPAD_BUTTON_LEFT_FACE_RIGHT)) in.moveX = 1.0f;
        if (axisY < -0.35f || IsGamepadButtonDown(0, GAMEPAD_BUTTON_LEFT_FACE_UP)) in.moveY = -1.0f;
        if (axisY > 0.35f || IsGamepadButtonDown(0, GAMEPAD_BUTTON_LEFT_FACE_DOWN)) in.moveY = 1.0f;

        if (IsGamepadButtonPressed(0, GAMEPAD_BUTTON_RIGHT_FACE_DOWN)) in.jumpPressed = true;
        if (IsGamepadButtonDown(0, GAMEPAD_BUTTON_RIGHT_FACE_DOWN)) in.jumpHeld = true;
        if (IsGamepadButtonReleased(0, GAMEPAD_BUTTON_RIGHT_FACE_DOWN)) in.jumpReleased = true;
        if (IsGamepadButtonPressed(0, GAMEPAD_BUTTON_RIGHT_FACE_LEFT)) in.shootPressed = true;
    }

    return in;
}

void Player::Spawn(Vector2 pos) {
    x = pos.x;
    y = pos.y;
    vx = 0.0f;
    vy = 0.0f;
    facing = 1;
    onGround = false;
    wasOnGround = false;
    onLadder = false;
    coyoteTimer = 0.0f;
    jumpBufferTimer = 0.0f;
    dropThroughTimer = 0.0f;
    invulnTimer = 0.6f;
    fireCooldown = 0.0f;
    shootAnimTimer = 0.0f;
    dead = false;
    EmitDust(x + w * 0.5f, y + h, 8, 55.0f, -45.0f, false);
}

void Player::ApplyDamage(float knockX, bool fatal) {
    EmitDust(x + w * 0.5f, y + h * 0.5f, fatal ? 18 : 10, 95.0f, -85.0f, true);
    if (fatal) {
        dead = true;
        vx = 0.0f;
        vy = 0.0f;
    } else {
        invulnTimer = 1.15f;
        onLadder = false;
        vx = knockX;
        vy = -155.0f;
        onGround = false;
    }
}

void Player::EmitDust(float px, float py, int count, float spreadX, float speedY, bool crimson) {
    for (int i = 0; i < count; ++i) {
        DustParticle p;
        p.x = px + RandRange(-2.0f, 2.0f);
        p.y = py + RandRange(-1.0f, 1.0f);
        p.vx = RandRange(-spreadX, spreadX);
        p.vy = RandRange(speedY * 1.2f, speedY * 0.2f);
        p.maxLife = RandRange(0.18f, 0.34f);
        p.life = p.maxLife;
        p.size = RandRange(1.0f, 2.5f);
        p.useCrimson = crimson;
        particles.push_back(p);
    }
}

void Player::UpdateParticles(float dt) {
    for (auto& p : particles) {
        p.x += p.vx * dt;
        p.y += p.vy * dt;
        p.vx *= std::max(0.0f, 1.0f - dt * 6.0f);
        p.vy += 90.0f * dt;
        p.life -= dt;
    }
    particles.erase(
        std::remove_if(particles.begin(), particles.end(),
                       [](const DustParticle& p) { return p.life <= 0.0f; }),
        particles.end()
    );
}

bool Player::OverlapsLadder(const Level& level) const {
    const int cx = static_cast<int>(std::floor((x + w * 0.5f) / TILE_SIZE));
    const int top = static_cast<int>(std::floor((y + 2.0f) / TILE_SIZE));
    const int bottom = static_cast<int>(std::floor((y + h - 1.0f) / TILE_SIZE));
    for (int ty = top; ty <= bottom; ++ty) {
        if (IsTileClimbable(level.GetTile(cx, ty))) return true;
    }
    return false;
}

bool Player::OverlapsHazard(const Level& level) const {
    // Slightly forgiving inset hitbox so near-misses feel fair
    const float hx = x + 2.0f;
    const float hy = y + 3.0f;
    const float hw = w - 4.0f;
    const float hh = h - 4.0f;

    const int left = static_cast<int>(std::floor(hx / TILE_SIZE));
    const int right = static_cast<int>(std::floor((hx + hw - 0.001f) / TILE_SIZE));
    const int top = static_cast<int>(std::floor(hy / TILE_SIZE));
    const int bottom = static_cast<int>(std::floor((hy + hh - 0.001f) / TILE_SIZE));

    for (int ty = top; ty <= bottom; ++ty) {
        for (int tx = left; tx <= right; ++tx) {
            const TileType t = level.GetTile(tx, ty);
            if (!IsTileHazard(t)) continue;
            // Spikes occupy bottom 10px of the tile; acid occupies bottom 13px
            const float hazardTop = ty * TILE_SIZE + (t == TileType::Spike ? 7.0f : 4.0f);
            if (hy + hh > hazardTop) return true;
        }
    }
    return false;
}

PlayerUpdateEvents Player::Update(const Level& level, const std::vector<Rectangle>& extraSolids,
                                  const PlayerInput& input, bool canShoot, bool godMode,
                                  bool hasBoots, float dt) {
    PlayerUpdateEvents ev{};
    animTime += dt;
    UpdateParticles(dt);

    if (invulnTimer > 0.0f) invulnTimer = std::max(0.0f, invulnTimer - dt);
    if (dropThroughTimer > 0.0f) dropThroughTimer = std::max(0.0f, dropThroughTimer - dt);
    if (fireCooldown > 0.0f) fireCooldown = std::max(0.0f, fireCooldown - dt);
    if (shootAnimTimer > 0.0f) shootAnimTimer = std::max(0.0f, shootAnimTimer - dt);

    if (dead) return ev;

    wasOnGround = onGround;

    // Facing direction
    if (input.moveX < -0.1f) facing = -1;
    else if (input.moveX > 0.1f) facing = 1;

    // --- Ladder grab / climb ---
    const bool nearLadder = OverlapsLadder(level);
    if (nearLadder && std::fabs(input.moveY) > 0.1f) {
        onLadder = true;
    }
    if (!nearLadder) {
        onLadder = false;
    }

    const float speedMult = hasBoots ? 1.28f : 1.0f;
    const float jumpMult = hasBoots ? 1.07f : 1.0f;

    if (onLadder) {
        vx = MoveToward(vx, input.moveX * (MOVE_SPEED * speedMult * 0.65f), GROUND_ACCEL * dt);
        vy = input.moveY * LADDER_SPEED;
        coyoteTimer = COYOTE_TIME;
        onGround = false;

        if (input.jumpPressed) {
            onLadder = false;
            vy = JUMP_VEL * jumpMult * 0.9f;
            ev.jumped = true;
        }
    } else {
        // --- Horizontal movement ---
        const float targetVx = input.moveX * MOVE_SPEED * speedMult;
        const float accel = onGround
                                ? (std::fabs(targetVx) > 0.1f ? GROUND_ACCEL * speedMult : GROUND_DECEL * speedMult)
                                : (std::fabs(targetVx) > 0.1f ? AIR_ACCEL * speedMult : AIR_DECEL);
        vx = MoveToward(vx, targetVx, accel * dt);

        // --- Timers for coyote time & jump buffering ---
        if (onGround) coyoteTimer = COYOTE_TIME;
        else coyoteTimer = std::max(0.0f, coyoteTimer - dt);

        if (input.jumpPressed) jumpBufferTimer = JUMP_BUFFER_TIME;
        else jumpBufferTimer = std::max(0.0f, jumpBufferTimer - dt);

        // --- Drop through one-way platform (Down + Jump, works with jump buffer too) ---
        bool droppedThrough = false;
        if (onGround && input.moveY > 0.5f && jumpBufferTimer > 0.0f) {
            const int left = static_cast<int>(std::floor(x / TILE_SIZE));
            const int right = static_cast<int>(std::floor((x + w - 0.001f) / TILE_SIZE));
            const int below = static_cast<int>(std::floor((y + h + 2.0f) / TILE_SIZE));
            bool standingOnOneWay = false;
            bool standingOnSolid = false;
            for (int tx = left; tx <= right; ++tx) {
                TileType t = level.GetTile(tx, below);
                if (IsTileOneWay(t)) standingOnOneWay = true;
                if (IsTileSolid(t)) standingOnSolid = true;
            }
            if (standingOnOneWay && !standingOnSolid) {
                dropThroughTimer = DROP_THROUGH_TIME;
                onGround = false;
                coyoteTimer = 0.0f;
                jumpBufferTimer = 0.0f;
                y += 3.0f;
                vy = 60.0f;
                droppedThrough = true;
                EmitDust(x + w * 0.5f, y + h, 3, 28.0f, -10.0f);
            }
        }

        // --- Jump execution ---
        if (!droppedThrough && jumpBufferTimer > 0.0f && coyoteTimer > 0.0f) {
            vy = JUMP_VEL * jumpMult;
            onGround = false;
            coyoteTimer = 0.0f;
            jumpBufferTimer = 0.0f;
            ev.jumped = true;
            EmitDust(x + w * 0.5f, y + h, 5, 42.0f, -24.0f);
        }

        // --- Variable jump height ---
        if (input.jumpReleased && vy < -85.0f) {
            vy *= JUMP_CUT_MULT;
        }

        // --- Gravity ---
        const float grav = (vy > 0.0f) ? (GRAVITY * FALL_GRAVITY_MULT) : GRAVITY;
        vy = std::min(MAX_FALL_SPEED, vy + grav * dt);
    }

    // --- Pistol fire ---
    if (input.shootPressed && canShoot && fireCooldown <= 0.0f) {
        fireCooldown = 0.22f;
        shootAnimTimer = 0.14f;
        ev.firedShot = true;
        ev.muzzlePos = Vector2{
            (facing == 1) ? (x + w + 2.0f) : (x - 2.0f),
            y + 7.0f
        };
    }

    // --- Move & collide X ---
    x += vx * dt;
    if (RectOverlapsSolid(level, extraSolids, x, y, w, h)) {
        if (vx > 0.0f) {
            float snapped = x;
            // Snap cleanly left of colliding tile or door
            const int rightTile = static_cast<int>(std::floor((x + w - 0.001f) / TILE_SIZE));
            snapped = static_cast<float>(rightTile * TILE_SIZE) - w;
            for (const auto& s : extraSolids) {
                if (CheckCollisionRecs(Rectangle{x, y, w, h}, s)) {
                    snapped = std::min(snapped, s.x - w);
                }
            }
            x = snapped;
        } else if (vx < 0.0f) {
            const int leftTile = static_cast<int>(std::floor(x / TILE_SIZE));
            float snapped = static_cast<float>((leftTile + 1) * TILE_SIZE);
            for (const auto& s : extraSolids) {
                if (CheckCollisionRecs(Rectangle{x, y, w, h}, s)) {
                    snapped = std::max(snapped, s.x + s.width);
                }
            }
            x = snapped;
        }
        vx = 0.0f;
    }

    // --- Move & collide Y ---
    const float prevBottom = y + h;
    const float prevVy = vy;
    y += vy * dt;
    onGround = false;

    if (vy >= 0.0f) {
        // Check solid floors & closed doors
        if (RectOverlapsSolid(level, extraSolids, x, y, w, h)) {
            const int bottomTile = static_cast<int>(std::floor((y + h - 0.001f) / TILE_SIZE));
            float snapped = static_cast<float>(bottomTile * TILE_SIZE) - h;
            for (const auto& s : extraSolids) {
                if (CheckCollisionRecs(Rectangle{x, y, w, h}, s)) {
                    snapped = std::min(snapped, s.y - h);
                }
            }
            y = snapped;
            vy = 0.0f;
            onGround = true;
        } else if (dropThroughTimer <= 0.0f && !onLadder) {
            // Check one-way platforms (only if feet were at or above top surface last frame)
            const int left = static_cast<int>(std::floor(x / TILE_SIZE));
            const int right = static_cast<int>(std::floor((x + w - 0.001f) / TILE_SIZE));
            const int bottomTile = static_cast<int>(std::floor((y + h - 0.001f) / TILE_SIZE));
            const float platTop = static_cast<float>(bottomTile * TILE_SIZE);
            if (prevBottom <= platTop + 2.0f && y + h >= platTop) {
                for (int tx = left; tx <= right; ++tx) {
                    if (IsTileOneWay(level.GetTile(tx, bottomTile))) {
                        y = platTop - h;
                        vy = 0.0f;
                        onGround = true;
                        break;
                    }
                }
            }
        }
    } else if (vy < 0.0f) {
        // Check solid ceilings with gentle corner nudging
        if (RectOverlapsSolid(level, extraSolids, x, y, w, h)) {
            bool nudged = false;
            for (int d = 1; d <= CORNER_NUDGE_PX; ++d) {
                if (!RectOverlapsSolid(level, extraSolids, x + d, y, w, h)) {
                    x += d;
                    nudged = true;
                    break;
                }
                if (!RectOverlapsSolid(level, extraSolids, x - d, y, w, h)) {
                    x -= d;
                    nudged = true;
                    break;
                }
            }
            if (!nudged) {
                const int topTile = static_cast<int>(std::floor(y / TILE_SIZE));
                y = static_cast<float>((topTile + 1) * TILE_SIZE);
                vy = 0.0f;
            }
        }
    }

    // Landing feedback
    if (onGround && !wasOnGround && prevVy > 110.0f) {
        EmitDust(x + w * 0.5f, y + h, prevVy > 240.0f ? 6 : 3, 38.0f, -18.0f);
        if (prevVy > 270.0f) ev.landedHard = true;
    }

    // Subtle running footstep dust
    if (onGround && std::fabs(vx) > 85.0f) {
        runDustTimer -= dt;
        if (runDustTimer <= 0.0f) {
            runDustTimer = 0.14f;
            EmitDust(x + w * 0.5f - facing * 3.0f, y + h, 1, 14.0f, -14.0f);
        }
    }

    // Hazard check (damage applied by mission controller)
    if (!godMode && invulnTimer <= 0.0f && OverlapsHazard(level)) {
        ev.hitHazard = true;
    }

    return ev;
}

void Player::Draw(const Palette& pal, float camX, float camY, bool showHitbox, bool godMode) const {
    const int ox = static_cast<int>(std::round(camX));
    const int oy = static_cast<int>(std::round(camY));

    // Dust & spark particles
    for (const auto& p : particles) {
        const float alpha = std::clamp(p.life / p.maxLife, 0.0f, 1.0f);
        const Color c = p.useCrimson ? ColorAlpha(pal.accentCrimson, alpha)
                                     : ColorAlpha(pal.dust, alpha);
        DrawRectangle(static_cast<int>(std::round(p.x)) - ox,
                      static_cast<int>(std::round(p.y)) - oy,
                      static_cast<int>(std::ceil(p.size)),
                      static_cast<int>(std::ceil(p.size)),
                      c);
    }

    if (dead) return;
    if (invulnTimer > 0.0f && (static_cast<int>(animTime * 20.0f) % 2 == 0)) return;

    if (godMode) {
        DrawCircleLines(static_cast<int>(std::round(x + w * 0.5f)) - ox,
                        static_cast<int>(std::round(y + h * 0.5f)) - oy,
                        9.0f + std::sin(animTime * 8.0f),
                        ColorAlpha(pal.accentGold, 0.7f));
    }

    // 12x14 expressive procedural pixel sprite for Agent Sunila
    const bool running = onGround && std::fabs(vx) > 12.0f;
    const int runFrame = running ? (static_cast<int>(animTime * 11.0f) % 4) : 0;
    const int px = static_cast<int>(std::round(x)) - ox - 1;
    const int py = static_cast<int>(std::round(y)) - oy;

    // Helper that mirrors X inside the 12px sprite width when facing left
    auto drawPx = [&](int lx, int ly, int lw, int lh, Color c) {
        const int fx = (facing == 1) ? lx : (12 - lx - lw);
        DrawRectangle(px + fx, py + ly, lw, lh, c);
    };

    const int bob = (running && (runFrame == 1 || runFrame == 3)) ? -1 : 0;

    // Hair (flowing ponytail / sleek spy cut behind head)
    drawPx(3, 0 + bob, 6, 2, pal.heroHair);
    drawPx(2, 1 + bob, 2, 4, pal.heroHair);
    // Flowing ponytail tail
    const int ponyY = (!onGround && vy < 0.0f) ? 4 : ((!onGround && vy > 0.0f) ? 1 : 2 + bob);
    drawPx(0, ponyY, 2, 2, pal.heroHair);
    if (running) drawPx(-1, ponyY + 1, 2, 1, pal.heroHair);

    // Face & spy shades
    drawPx(4, 2 + bob, 5, 3, pal.heroSkin);
    drawPx(6, 3 + bob, 3, 1, pal.accentCyan); // Cool cyan shades
    drawPx(5, 5 + bob, 3, 1, pal.heroSkin);   // Neck/chin

    // Signature crimson trench coat + gold belt
    drawPx(3, 6 + bob, 6, 4, pal.heroSuit);
    drawPx(4, 6 + bob, 4, 1, pal.heroTrim);   // Collar glint
    drawPx(3, 9 + bob, 6, 1, pal.heroTrim);   // Gold belt

    // Arms (and extended spy pistol when firing!)
    if (shootAnimTimer > 0.0f) {
        drawPx(2, 6 + bob, 1, 3, pal.heroSuit);
        drawPx(9, 6 + bob, 3, 2, pal.heroSuit);
        drawPx(11, 6 + bob, 2, 1, pal.wallLight); // Silenced spy pistol barrel
    } else if (onLadder) {
        const int armShift = (static_cast<int>(animTime * 8.0f) % 2 == 0) ? 0 : 2;
        drawPx(2, 5 + armShift, 1, 3, pal.heroSuit);
        drawPx(9, 7 - armShift, 1, 3, pal.heroSuit);
    } else if (!onGround) {
        drawPx(2, 5, 1, 3, pal.heroSuit);
        drawPx(9, 5, 1, 3, pal.heroSuit);
    } else if (running) {
        const int swing = (runFrame == 1) ? 1 : (runFrame == 3 ? -1 : 0);
        drawPx(2, 6 + bob + swing, 1, 3, pal.heroSuit);
        drawPx(9, 6 + bob - swing, 1, 3, pal.heroSuit);
    } else {
        drawPx(2, 6 + bob, 1, 3, pal.heroSuit);
        drawPx(9, 6 + bob, 1, 3, pal.heroSuit);
    }

    // Legs & boots
    if (!onGround) {
        drawPx(3, 10, 2, 3, pal.heroSuit);
        drawPx(7, 10, 2, 2, pal.heroSuit);
        drawPx(3, 13, 3, 1, pal.heroHair);
        drawPx(7, 12, 3, 1, pal.heroHair);
    } else if (running) {
        const int step = (runFrame == 1) ? 1 : (runFrame == 3 ? -1 : 0);
        drawPx(3 + step, 10, 2, 3, pal.heroSuit);
        drawPx(7 - step, 10, 2, 3, pal.heroSuit);
        drawPx(3 + step, 13, 3, 1, pal.heroHair);
        drawPx(7 - step, 13, 3, 1, pal.heroHair);
    } else {
        drawPx(4, 10, 2, 3, pal.heroSuit);
        drawPx(6, 10, 2, 3, pal.heroSuit);
        drawPx(3, 13, 3, 1, pal.heroHair);
        drawPx(6, 13, 3, 1, pal.heroHair);
    }

    if (showHitbox) {
        DrawRectangleLines(
            static_cast<int>(std::round(x)) - ox,
            static_cast<int>(std::round(y)) - oy,
            static_cast<int>(w),
            static_cast<int>(h),
            LIME
        );
    }
}

} // namespace saw
