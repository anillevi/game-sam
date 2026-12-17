#include "entities/enemies.hpp"
#include "engine/config.hpp"

#include <algorithm>
#include <cmath>

namespace saw {

namespace {

int PointsForEnemy(EnemyKind k) {
    switch (k) {
        case EnemyKind::Guard:        return 200;
        case EnemyKind::Watchdog:     return 250;
        case EnemyKind::Camera:       return 300;
        case EnemyKind::Sharpshooter: return 350;
        case EnemyKind::Ninja:        return 400;
        case EnemyKind::Robot:        return 500;
        case EnemyKind::BossCore:     return 5000;
        default:                      return 200;
    }
}

bool BlockedAt(const Level& level, const std::vector<Rectangle>& extraSolids,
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

bool HasFloorAt(const Level& level, const std::vector<Rectangle>& extraSolids, float px, float py) {
    const int tx = static_cast<int>(std::floor(px / TILE_SIZE));
    const int ty = static_cast<int>(std::floor(py / TILE_SIZE));
    const TileType t = level.GetTile(tx, ty);
    if (IsTileSolid(t) || IsTileOneWay(t)) return true;
    if (IsTileHazard(t)) return false;
    const Rectangle r{px - 1.0f, py - 1.0f, 2.0f, 2.0f};
    for (const auto& s : extraSolids) {
        if (CheckCollisionRecs(r, s)) return true;
    }
    return false;
}

bool HasLineOfSight(const Level& level, const std::vector<Rectangle>& extraSolids,
                    float x0, float y0, float x1, float y1) {
    const float dx = x1 - x0;
    const float dy = y1 - y0;
    const float dist = std::sqrt(dx * dx + dy * dy);
    const int steps = std::max(1, static_cast<int>(dist / 6.0f));
    for (int i = 1; i < steps; ++i) {
        const float t = static_cast<float>(i) / static_cast<float>(steps);
        const float px = x0 + dx * t;
        const float py = y0 + dy * t;
        const int tx = static_cast<int>(std::floor(px / TILE_SIZE));
        const int ty = static_cast<int>(std::floor(py / TILE_SIZE));
        if (IsTileSolid(level.GetTile(tx, ty))) return false;
        const Rectangle pt{px, py, 1.0f, 1.0f};
        for (const auto& s : extraSolids) {
            if (CheckCollisionRecs(pt, s)) return false;
        }
    }
    return true;
}

} // namespace

void EnemyManager::PopulateFromLevel(const Level& level, MissionState& mission) {
    enemies.clear();
    for (const auto& m : level.markers) {
        Enemy e;
        bool valid = true;
        switch (m.code) {
            case 'G': e.kind = EnemyKind::Guard;        e.hp = e.maxHp = 1; e.w = 10; e.h = 14; break;
            case 'K': e.kind = EnemyKind::Sharpshooter; e.hp = e.maxHp = 2; e.w = 10; e.h = 14; break;
            case 'N': e.kind = EnemyKind::Ninja;        e.hp = e.maxHp = 2; e.w = 10; e.h = 14; break;
            case 'B': e.kind = EnemyKind::Robot;        e.hp = e.maxHp = 3; e.w = 12; e.h = 14; break;
            case 'C': e.kind = EnemyKind::Watchdog;     e.hp = e.maxHp = 1;  e.w = 12; e.h = 9;  break;
            case 'Y': e.kind = EnemyKind::Camera;       e.hp = e.maxHp = 2;  e.w = 12; e.h = 10; break;
            case 'X': {
                e.kind = EnemyKind::BossCore;
                e.hp = e.maxHp = (level.episode == 3) ? 20 : (level.episode == 2 ? 16 : 12);
                e.w = 24; e.h = 24;
                break;
            }
            default: valid = false; break;
        }
        if (!valid) continue;
        e.x = static_cast<float>(m.tx * TILE_SIZE) + (TILE_SIZE - e.w) * 0.5f;
        e.y = (e.kind == EnemyKind::Camera || e.kind == EnemyKind::BossCore)
                  ? static_cast<float>(m.ty * TILE_SIZE)
                  : static_cast<float>((m.ty + 1) * TILE_SIZE) - e.h;
        e.facing = ((m.tx + m.ty) % 2 == 0) ? -1 : 1;
        e.aimAngle = (e.kind == EnemyKind::BossCore) ? e.y : 1.57f; // Store anchor Y for BossCore
        e.animTime = static_cast<float>((m.tx * 13 + m.ty * 7) % 100) * 0.05f;
        enemies.push_back(e);
        mission.enemiesTotal += 1;
    }
}

bool EnemyManager::DamageEnemy(size_t idx, int dmg, MissionState& mission, std::vector<EnemyKillEvent>& outKills) {
    if (idx >= enemies.size()) return false;
    Enemy& e = enemies[idx];
    if (!e.alive) return false;
    e.hp -= dmg;
    e.flashTimer = 0.12f;
    if (e.hp <= 0) {
        e.alive = false;
        const int pts = PointsForEnemy(e.kind);
        mission.score += pts;
        mission.enemiesDefeated += 1;
        const Vector2 c = e.GetCenter();
        outKills.push_back(EnemyKillEvent{
            c.x, c.y, pts,
            e.kind == EnemyKind::Robot || e.kind == EnemyKind::BossCore,
            e.kind == EnemyKind::BossCore
        });
        return true;
    }
    return false;
}

void EnemyManager::DamageInRadius(float cx, float cy, float radius, int dmg,
                                  MissionState& mission, std::vector<EnemyKillEvent>& outKills) {
    const float r2 = radius * radius;
    for (size_t i = 0; i < enemies.size(); ++i) {
        if (!enemies[i].alive) continue;
        const Vector2 c = enemies[i].GetCenter();
        const float dx = c.x - cx;
        const float dy = c.y - cy;
        if (dx * dx + dy * dy <= r2) {
            DamageEnemy(i, dmg, mission, outKills);
        }
    }
}

EnemyEvents EnemyManager::Update(const Level& level, const std::vector<Rectangle>& extraSolids,
                                 Rectangle playerBox, bool playerDead, bool godMode,
                                 const Palette& pal, float dt) {
    EnemyEvents ev{};
    const float pcx = playerBox.x + playerBox.width * 0.5f;
    const float pcy = playerBox.y + playerBox.height * 0.5f;

    for (auto& e : enemies) {
        if (!e.alive) continue;
        e.animTime += dt;
        if (e.flashTimer > 0.0f) e.flashTimer = std::max(0.0f, e.flashTimer - dt);
        if (e.cooldown > 0.0f) e.cooldown = std::max(0.0f, e.cooldown - dt);

        const Vector2 ec = e.GetCenter();
        const float dxP = pcx - ec.x;
        const float dyP = pcy - ec.y;
        const float distP = std::sqrt(dxP * dxP + dyP * dyP);

        if (e.kind == EnemyKind::BossCore) {
            const bool enraged = (e.hp <= e.maxHp / 2);
            const float hoverAmp = enraged ? 28.0f : 18.0f;
            const float hoverSpd = enraged ? 2.8f : 1.7f;
            const float anchorY = e.aimAngle;
            e.y = anchorY + std::sin(e.animTime * hoverSpd) * hoverAmp;

            // Gentle horizontal drift inside the arena when engaged
            if (!playerDead && distP < 240.0f) {
                e.alerted = true;
                const float driftSpd = enraged ? 26.0f : 14.0f;
                e.vx = static_cast<float>(e.facing) * driftSpd;
                e.x += e.vx * dt;
                if (BlockedAt(level, extraSolids, e.x, e.y, e.w, e.h)) {
                    e.x -= e.vx * dt;
                    e.facing = -e.facing;
                }

                if (e.telegraphTimer > 0.0f) {
                    e.telegraphTimer -= dt;
                    if (e.telegraphTimer <= 0.0f) {
                        const float baseAng = std::atan2(dyP, dxP);
                        const int epBonus = (level.episode >= 3) ? 2 : (level.episode == 2 ? 1 : 0);
                        const int bolts = (enraged ? 5 : 3) + epBonus;
                        const float spread = enraged ? 0.22f : 0.26f;
                        const float spd = (enraged ? 150.0f : 130.0f) + epBonus * 10.0f;
                        for (int i = 0; i < bolts; ++i) {
                            const float off = (static_cast<float>(i) - (bolts - 1) * 0.5f) * spread;
                            ev.shots.push_back(EnemyShotRequest{
                                ec.x, ec.y,
                                std::cos(baseAng + off) * spd,
                                std::sin(baseAng + off) * spd,
                                enraged ? pal.accentGold : pal.accentCrimson
                            });
                        }
                        e.cooldown = enraged ? 1.45f : 2.05f;
                    }
                } else if (e.cooldown <= 0.0f) {
                    e.telegraphTimer = enraged ? 0.40f : 0.55f;
                }
            } else {
                e.alerted = false;
            }

            if (!playerDead && !godMode && !ev.playerDamaged && CheckCollisionRecs(playerBox, e.GetBounds())) {
                ev.playerDamaged = true;
                ev.damageKnockX = (pcx < ec.x) ? -160.0f : 160.0f;
            }
            continue;
        }

        if (e.kind == EnemyKind::Camera) {
            // Sweeps between ~35 deg and ~145 deg (pointing downward)
            if (e.telegraphTimer > 0.0f) {
                e.telegraphTimer -= dt;
                if (e.telegraphTimer <= 0.0f) {
                    const float spd = 155.0f;
                    ev.shots.push_back(EnemyShotRequest{
                        ec.x, ec.y + 3.0f,
                        std::cos(e.aimAngle) * spd,
                        std::sin(e.aimAngle) * spd,
                        pal.accentCrimson
                    });
                    e.cooldown = 1.65f;
                    e.alerted = false;
                }
            } else {
                e.aimAngle = 1.57f + std::sin(e.animTime * 1.4f) * 0.95f;
                e.alerted = false;
                if (!playerDead && distP < 135.0f && dyP > 4.0f && e.cooldown <= 0.0f) {
                    const float angToP = std::atan2(dyP, dxP);
                    if (std::fabs(angToP - e.aimAngle) < 0.28f &&
                        HasLineOfSight(level, extraSolids, ec.x, ec.y + 3.0f, pcx, pcy)) {
                        e.aimAngle = angToP;
                        e.telegraphTimer = 0.45f;
                        e.alerted = true;
                    }
                }
            }
            continue;
        }

        // --- Ground enemy AI ---
        const bool sameRow = std::fabs(dyP) < 18.0f;
        const bool seesPlayer = !playerDead && sameRow && distP < 155.0f &&
                                HasLineOfSight(level, extraSolids, ec.x, ec.y, pcx, pcy);
        e.alerted = seesPlayer;

        float speed = 34.0f;
        switch (e.kind) {
            case EnemyKind::Guard:        speed = 36.0f; break;
            case EnemyKind::Sharpshooter: speed = 28.0f; break;
            case EnemyKind::Ninja:        speed = 64.0f; break;
            case EnemyKind::Robot:        speed = 24.0f; break;
            case EnemyKind::Watchdog:     speed = seesPlayer ? 92.0f : 32.0f; break;
            default: break;
        }

        bool pauseToShoot = false;
        if (e.kind == EnemyKind::Sharpshooter) {
            if (e.telegraphTimer > 0.0f) {
                pauseToShoot = true;
                e.telegraphTimer -= dt;
                if (e.telegraphTimer <= 0.0f) {
                    ev.shots.push_back(EnemyShotRequest{
                        ec.x + e.facing * 7.0f, ec.y - 1.0f,
                        static_cast<float>(e.facing) * 165.0f, 0.0f,
                        pal.accentCrimson
                    });
                    e.cooldown = 1.45f;
                }
            } else if (seesPlayer && e.cooldown <= 0.0f) {
                e.facing = (dxP >= 0.0f) ? 1 : -1;
                e.telegraphTimer = 0.42f;
                pauseToShoot = true;
            }
        }

        if (e.kind == EnemyKind::Watchdog && seesPlayer) {
            e.facing = (dxP >= 0.0f) ? 1 : -1;
        }

        if (e.kind == EnemyKind::Ninja && seesPlayer && e.onGround && distP < 110.0f && e.cooldown <= 0.0f) {
            e.facing = (dxP >= 0.0f) ? 1 : -1;
            e.vy = -215.0f;
            e.onGround = false;
            e.cooldown = 1.35f;
        }

        e.vx = pauseToShoot ? 0.0f : static_cast<float>(e.facing) * speed;

        // Turn around at walls, closed doors, hazards, or ledge edges when on ground
        if (e.onGround && !pauseToShoot) {
            const float probeX = (e.facing == 1) ? (e.x + e.w + 2.0f) : (e.x - 2.0f);
            const bool wallAhead = BlockedAt(level, extraSolids, probeX - 1.0f, e.y + 2.0f, 2.0f, e.h - 4.0f);
            const bool floorAhead = HasFloorAt(level, extraSolids, probeX, e.y + e.h + 3.0f);
            const int hazTx = static_cast<int>(std::floor(probeX / TILE_SIZE));
            const int hazTy = static_cast<int>(std::floor((e.y + e.h - 2.0f) / TILE_SIZE));
            const bool hazardAhead = IsTileHazard(level.GetTile(hazTx, hazTy));
            if (wallAhead || !floorAhead || hazardAhead) {
                e.facing = -e.facing;
                e.vx = static_cast<float>(e.facing) * speed;
            }
        }

        // Move X
        e.x += e.vx * dt;
        if (BlockedAt(level, extraSolids, e.x, e.y, e.w, e.h)) {
            if (e.vx > 0.0f) {
                e.x = static_cast<float>(static_cast<int>(std::floor((e.x + e.w - 0.001f) / TILE_SIZE)) * TILE_SIZE) - e.w;
            } else if (e.vx < 0.0f) {
                e.x = static_cast<float>((static_cast<int>(std::floor(e.x / TILE_SIZE)) + 1) * TILE_SIZE);
            }
            e.facing = -e.facing;
            e.vx = 0.0f;
        }

        // Gravity & Move Y
        e.vy = std::min(280.0f, e.vy + 760.0f * dt);
        const float prevBottom = e.y + e.h;
        e.y += e.vy * dt;
        e.onGround = false;

        if (e.vy >= 0.0f) {
            if (BlockedAt(level, extraSolids, e.x, e.y, e.w, e.h)) {
                e.y = static_cast<float>(static_cast<int>(std::floor((e.y + e.h - 0.001f) / TILE_SIZE)) * TILE_SIZE) - e.h;
                e.vy = 0.0f;
                e.onGround = true;
            } else {
                const int bty = static_cast<int>(std::floor((e.y + e.h - 0.001f) / TILE_SIZE));
                const float platTop = static_cast<float>(bty * TILE_SIZE);
                if (prevBottom <= platTop + 2.0f && e.y + e.h >= platTop) {
                    const int ltx = static_cast<int>(std::floor(e.x / TILE_SIZE));
                    const int rtx = static_cast<int>(std::floor((e.x + e.w - 0.001f) / TILE_SIZE));
                    for (int tx = ltx; tx <= rtx; ++tx) {
                        if (IsTileOneWay(level.GetTile(tx, bty))) {
                            e.y = platTop - e.h;
                            e.vy = 0.0f;
                            e.onGround = true;
                            break;
                        }
                    }
                }
            }
        } else if (e.vy < 0.0f && BlockedAt(level, extraSolids, e.x, e.y, e.w, e.h)) {
            e.y = static_cast<float>((static_cast<int>(std::floor(e.y / TILE_SIZE)) + 1) * TILE_SIZE);
            e.vy = 0.0f;
        }

        // Contact damage with player (slightly inset)
        if (!playerDead && !godMode && !ev.playerDamaged) {
            const Rectangle eb{e.x + 1.0f, e.y + 1.0f, e.w - 2.0f, e.h - 2.0f};
            if (CheckCollisionRecs(playerBox, eb)) {
                ev.playerDamaged = true;
                ev.damageKnockX = (pcx < ec.x) ? -135.0f : 135.0f;
            }
        }
    }

    return ev;
}

void EnemyManager::Draw(const Palette& pal, float camX, float camY, double simTime, bool showHitbox) const {
    const int ox = static_cast<int>(std::round(camX));
    const int oy = static_cast<int>(std::round(camY));

    for (const auto& e : enemies) {
        if (!e.alive) continue;
        const int x = static_cast<int>(std::round(e.x)) - ox;
        const int y = static_cast<int>(std::round(e.y)) - oy;
        const bool flash = e.flashTimer > 0.0f;
        const int step = (static_cast<int>(e.animTime * 8.0f) % 2 == 0) ? 0 : 1;

        auto drawPx = [&](int lx, int ly, int lw, int lh, Color c) {
            const int fx = (e.facing == 1) ? lx : (static_cast<int>(e.w) - lx - lw);
            DrawRectangle(x + fx, y + ly, lw, lh, flash ? WHITE : c);
        };

        switch (e.kind) {
            case EnemyKind::Guard: {
                drawPx(2, 0, 6, 2, pal.wallDark);     // Helmet
                drawPx(2, 2, 6, 3, pal.heroSkin);     // Face
                drawPx(5, 3, 2, 1, pal.bgDeep);       // Eye
                drawPx(2, 5, 6, 5, pal.wallLight);    // DVS gray uniform
                drawPx(2, 8, 6, 1, pal.accentCrimson);// Belt
                drawPx(1, 10, 3, 4 - step, pal.wallDark);
                drawPx(6, 10, 3, 3 + step, pal.wallDark);
                break;
            }
            case EnemyKind::Sharpshooter: {
                drawPx(2, 0, 6, 2, pal.accentCrimson); // Red beret
                drawPx(2, 2, 6, 3, pal.heroSkin);
                drawPx(5, 3, 2, 1, pal.accentCrimson); // Visor eye
                drawPx(2, 5, 6, 5, pal.brickBase);     // Dark crimson coat
                drawPx(6, 6, 5, 2, pal.wallLight);     // Rifle
                drawPx(1, 10, 3, 4 - step, pal.bgDeep);
                drawPx(6, 10, 3, 3 + step, pal.bgDeep);
                if (e.telegraphTimer > 0.0f) {
                    const int gx = (e.facing == 1) ? (x + 11) : (x - 1);
                    DrawCircle(gx, y + 6, 2.5f + std::sin(simTime * 35.0f), pal.accentGold);
                }
                break;
            }
            case EnemyKind::Ninja: {
                drawPx(2, 0, 6, 5, pal.bgDeep);       // Hood
                drawPx(2, 1, 6, 1, pal.accentCrimson);// Headband
                drawPx(0, 1, 2, 1, pal.accentCrimson);// Tail
                drawPx(5, 3, 3, 1, pal.heroSkin);     // Eye slit
                drawPx(2, 5, 6, 5, pal.bgMid);        // Stealth suit
                drawPx(2, 8, 6, 1, pal.accentCrimson);// Sash
                drawPx(1 + step, 10, 3, 4, pal.bgDeep);
                drawPx(6 - step, 10, 3, 4, pal.bgDeep);
                break;
            }
            case EnemyKind::Robot: {
                drawPx(2, 0, 8, 5, pal.wallLight);    // Metal head
                drawPx(5, 2, 4, 2, (static_cast<int>(simTime * 8.0) % 2 == 0) ? pal.accentCrimson : pal.accentGold);
                drawPx(1, 5, 10, 6, pal.wallBase);    // Armored torso
                drawPx(3, 7, 6, 2, pal.accentCyan);   // Core strip
                drawPx(1, 11, 10, 3, pal.wallDark);   // Treads
                DrawPixel(x + 3 + step, y + 12, pal.wallLight);
                DrawPixel(x + 8 - step, y + 12, pal.wallLight);
                break;
            }
            case EnemyKind::Watchdog: {
                drawPx(1, 3, 8, 4, pal.ladderWood);   // Body
                drawPx(8, 1, 4, 4, pal.ladderWood);   // Head
                drawPx(8, 0, 2, 2, pal.bgDeep);       // Ear
                drawPx(10, 2, 1, 1, e.alerted ? pal.accentCrimson : pal.bgDeep);
                drawPx(0, 2, 2, 1, pal.ladderRung);   // Tail
                drawPx(1 + step, 7, 2, 2, pal.bgDeep);
                drawPx(7 - step, 7, 2, 2, pal.bgDeep);
                break;
            }
            case EnemyKind::Camera: {
                const int cx = x + 6;
                const int cy = y + 5;
                // Sweeping vision cone
                const float coneLen = 68.0f;
                const float spread = 0.24f;
                Color coneCol = e.alerted ? ColorAlpha(pal.accentCrimson, 0.28f)
                                          : ColorAlpha(pal.accentGold, 0.14f);
                DrawTriangle(
                    Vector2{static_cast<float>(cx), static_cast<float>(cy)},
                    Vector2{cx + std::cos(e.aimAngle + spread) * coneLen, cy + std::sin(e.aimAngle + spread) * coneLen},
                    Vector2{cx + std::cos(e.aimAngle - spread) * coneLen, cy + std::sin(e.aimAngle - spread) * coneLen},
                    coneCol
                );
                // Mount & lens housing
                DrawRectangle(x + 4, y, 4, 3, pal.wallLight);
                DrawCircle(cx, cy, 4.5f, flash ? WHITE : pal.wallBase);
                DrawCircle(cx, cy, 2.8f, flash ? WHITE : (e.alerted ? pal.accentCrimson : pal.accentCyan));
                DrawPixel(cx + static_cast<int>(std::cos(e.aimAngle) * 2.0f),
                          cy + static_cast<int>(std::sin(e.aimAngle) * 2.0f),
                          WHITE);
                if (e.telegraphTimer > 0.0f) {
                    DrawCircleLines(cx, cy, 6.0f + std::sin(simTime * 35.0f), pal.accentGold);
                }
                break;
            }
            case EnemyKind::BossCore: {
                const int cx = x + 12;
                const int cy = y + 12;
                const bool enraged = (e.hp <= e.maxHp / 2);
                const float pulse = 1.5f * static_cast<float>(std::sin(simTime * (enraged ? 14.0 : 6.0)));
                // Outer armor ring & rotating fins
                DrawCircleLines(cx, cy, 14.0f + pulse, enraged ? pal.accentGold : pal.accentCrimson);
                for (int i = 0; i < 4; ++i) {
                    const float a = static_cast<float>(simTime * (enraged ? 3.2 : 1.5)) + i * 1.5708f;
                    DrawRectangle(cx + static_cast<int>(std::cos(a) * 11.0f) - 2,
                                  cy + static_cast<int>(std::sin(a) * 11.0f) - 2,
                                  4, 4, flash ? WHITE : pal.wallLight);
                }
                DrawCircle(cx, cy, 11.0f, flash ? WHITE : pal.wallDark);
                DrawCircle(cx, cy, 9.0f, flash ? WHITE : pal.wallBase);
                DrawCircle(cx, cy, 6.0f, flash ? WHITE : (enraged ? pal.accentGold : pal.accentCrimson));
                DrawCircle(cx, cy, 3.0f, WHITE);
                if (e.telegraphTimer > 0.0f) {
                    DrawCircleLines(cx, cy, 17.0f + std::sin(simTime * 40.0f) * 2.0f, WHITE);
                }
                break;
            }
        }

        // HP pips for multi-HP enemies (BossCore uses its own big HUD bar)
        if (e.kind != EnemyKind::BossCore && e.maxHp > 1 && e.hp < e.maxHp) {
            const int bw = e.maxHp * 4 - 1;
            const int bx = x + (static_cast<int>(e.w) - bw) / 2;
            for (int i = 0; i < e.maxHp; ++i) {
                DrawRectangle(bx + i * 4, y - 4, 3, 2, (i < e.hp) ? pal.accentCrimson : pal.wallDark);
            }
        }

        if (showHitbox) {
            DrawRectangleLines(x, y, static_cast<int>(e.w), static_cast<int>(e.h), ORANGE);
        }
    }
}

const Enemy* EnemyManager::GetActiveBoss() const {
    for (const auto& e : enemies) {
        if (e.alive && e.kind == EnemyKind::BossCore) return &e;
    }
    return nullptr;
}

} // namespace saw
