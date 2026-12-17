#include "entities/world_objects.hpp"
#include "engine/config.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <queue>

namespace saw {

namespace {

float RandF(float lo, float hi) {
    return lo + (static_cast<float>(std::rand() % 1001) / 1000.0f) * (hi - lo);
}

Rectangle TileRect(int tx, int ty) {
    return Rectangle{
        static_cast<float>(tx * TILE_SIZE),
        static_cast<float>(ty * TILE_SIZE),
        static_cast<float>(TILE_SIZE),
        static_cast<float>(TILE_SIZE)
    };
}

} // namespace

void WorldObjects::PopulateFromLevel(const Level& level, MissionState& mission) {
    pickups.clear();
    doors.clear();
    lasers.clear();
    terminals.clear();
    radars.clear();
    barrels.clear();
    teleporters.clear();
    crumbles.clear();
    invisibles.clear();
    exits.clear();
    bullets.clear();
    sparks.clear();
    rings.clear();
    popups.clear();
    muzzleFlashTimer = 0.0f;
    promptCooldown = 0.0f;
    teleportCooldown = 0.0f;

    auto addPickup = [&](PickupKind kind, int tx, int ty, bool isLoot = false) {
        Pickup p;
        p.kind = kind;
        p.x = static_cast<float>(tx * TILE_SIZE);
        p.y = static_cast<float>(ty * TILE_SIZE);
        p.bobOffset = static_cast<float>((tx * 17 + ty * 31) % 628) * 0.01f;
        pickups.push_back(p);
        if (isLoot) mission.lootTotal += 1;
    };

    for (const auto& m : level.markers) {
        switch (m.code) {
            case 'R': radars.push_back(RadarDish{m.tx, m.ty}); break;
            case 'O': barrels.push_back(Barrel{m.tx, m.ty}); break;
            case 'P':
            case 'Q': teleporters.push_back(Teleporter{m.code, m.tx, m.ty}); break;
            case 'v': crumbles.push_back(CrumbleBlock{m.tx, m.ty}); break;
            case '?': invisibles.push_back(InvisibleBlock{m.tx, m.ty}); break;
            case 'E': exits.push_back(ExitDoor{m.tx, m.ty}); break;
            case 'T': terminals.push_back(Terminal{m.tx, m.ty}); break;
            case '|': lasers.push_back(LaserBarrier{m.tx, m.ty, true}); break;
            case '1': doors.push_back(LockedDoor{KeyColor::Red, m.tx, m.ty}); break;
            case '2': doors.push_back(LockedDoor{KeyColor::Blue, m.tx, m.ty}); break;
            case '3': doors.push_back(LockedDoor{KeyColor::Yellow, m.tx, m.ty}); break;
            case '4': doors.push_back(LockedDoor{KeyColor::Green, m.tx, m.ty}); break;
            case 'r': addPickup(PickupKind::KeyRed, m.tx, m.ty); break;
            case 'b': addPickup(PickupKind::KeyBlue, m.tx, m.ty); break;
            case 'y': addPickup(PickupKind::KeyYellow, m.tx, m.ty); break;
            case 'g': addPickup(PickupKind::KeyGreen, m.tx, m.ty); break;
            case 'f': addPickup(PickupKind::FloppyDisk, m.tx, m.ty); break;
            case 'D': addPickup(PickupKind::Dynamite, m.tx, m.ty); break;
            case 'a': addPickup(PickupKind::Ammo, m.tx, m.ty); break;
            case '+': addPickup(PickupKind::Medkit, m.tx, m.ty); break;
            case 'm': addPickup(PickupKind::Briefcase, m.tx, m.ty, true); break;
            case '$': addPickup(PickupKind::MoneyBag, m.tx, m.ty, true); break;
            case 'w': addPickup(PickupKind::Watch, m.tx, m.ty, true); break;
            case 'S': addPickup(PickupKind::LetterS, m.tx, m.ty); break;
            case 'A': addPickup(PickupKind::LetterA, m.tx, m.ty); break;
            case 'W': addPickup(PickupKind::LetterW, m.tx, m.ty); break;
            case 'i': addPickup(PickupKind::SpyGlasses, m.tx, m.ty); break;
            case 'u': addPickup(PickupKind::SpeedBoots, m.tx, m.ty); break;
            default: break;
        }
    }

    // If a level has no radar dish (e.g., training ground), mark radar objective done
    if (radars.empty()) mission.radarDestroyed = true;
    if (lasers.empty()) mission.lasersDisabled = true;
}

void WorldObjects::SpawnPlayerBullet(float x, float y, int dir, const Palette& pal) {
    Bullet b;
    b.x = x;
    b.y = y;
    b.vx = static_cast<float>(dir) * 265.0f;
    b.vy = 0.0f;
    b.life = 0.9f;
    b.fromPlayer = true;
    b.alive = true;
    b.color = pal.accentGold;
    bullets.push_back(b);

    muzzleFlashTimer = 0.06f;
    muzzleX = x;
    muzzleY = y;
    muzzleDir = dir;
    SpawnSparks(x, y, 4, pal.accentGold, 55.0f, 40.0f);
}

void WorldObjects::SpawnEnemyBullet(float x, float y, float vx, float vy, Color color) {
    Bullet b;
    b.x = x;
    b.y = y;
    b.vx = vx;
    b.vy = vy;
    b.life = 1.6f;
    b.fromPlayer = false;
    b.alive = true;
    b.color = color;
    bullets.push_back(b);
}

void WorldObjects::SpawnSparks(float x, float y, int count, Color color, float speed, float grav) {
    for (int i = 0; i < count; ++i) {
        SparkParticle p;
        const float ang = RandF(0.0f, 6.28318f);
        const float spd = RandF(speed * 0.25f, speed);
        p.x = x;
        p.y = y;
        p.vx = std::cos(ang) * spd;
        p.vy = std::sin(ang) * spd - 20.0f;
        p.maxLife = RandF(0.18f, 0.42f);
        p.life = p.maxLife;
        p.size = RandF(1.0f, 2.5f);
        p.gravity = grav;
        p.color = color;
        sparks.push_back(p);
    }
}

void WorldObjects::SpawnExplosion(float x, float y, float radius, const Palette& pal) {
    rings.push_back(ExplosionRing{x, y, 3.0f, radius, 0.28f, 0.28f, pal.accentGold});
    rings.push_back(ExplosionRing{x, y, 2.0f, radius * 0.72f, 0.20f, 0.20f, WHITE});
    SpawnSparks(x, y, 18, pal.accentGold, 130.0f, 180.0f);
    SpawnSparks(x, y, 14, pal.accentCrimson, 110.0f, 140.0f);
    SpawnSparks(x, y, 8, pal.dust, 65.0f, -20.0f);
}

void WorldObjects::SpawnPopup(float x, float y, const std::string& text, Color color) {
    popups.push_back(FloatingText{x, y, -24.0f, 0.95f, 0.95f, text, color});
}

void WorldObjects::GetExtraSolids(std::vector<Rectangle>& outRects) const {
    outRects.clear();
    for (const auto& d : doors) {
        if (!d.open) outRects.push_back(TileRect(d.tx, d.ty));
    }
    for (const auto& c : crumbles) {
        if (c.state != CrumbleState::Broken) outRects.push_back(TileRect(c.tx, c.ty));
    }
    for (const auto& inv : invisibles) {
        outRects.push_back(TileRect(inv.tx, inv.ty));
    }
}

void WorldObjects::DamageRadarsInRadius(float cx, float cy, float radius, int dmg,
                                        MissionState& mission, const Palette& pal, WorldEvents& ev) {
    const float r2 = radius * radius;
    for (auto& r : radars) {
        if (r.destroyed) continue;
        const float rx = r.tx * TILE_SIZE + 8.0f;
        const float ry = r.ty * TILE_SIZE + 8.0f;
        if ((rx - cx) * (rx - cx) + (ry - cy) * (ry - cy) > r2) continue;
        r.hp -= dmg;
        r.flashTimer = 0.14f;
        if (r.hp <= 0) {
            r.destroyed = true;
            mission.score += 1000;
            SpawnExplosion(rx, ry, 28.0f, pal);
            SpawnPopup(rx, ry - 8.0f, "RADAR +1000", pal.accentGold);
            bool anyLeft = false;
            for (const auto& other : radars) {
                if (!other.destroyed) { anyLeft = true; break; }
            }
            if (!anyLeft) {
                mission.radarDestroyed = true;
                ev.toast = "RADAR DESTROYED! HEAD TO THE EXIT!";
                ev.toastDuration = 2.2f;
            }
        }
    }
}

void WorldObjects::DetonateBarrel(size_t idx, Rectangle playerBox, bool playerInvuln,
                                  MissionState& mission, const Palette& pal, WorldEvents& ev) {
    if (idx >= barrels.size() || !barrels[idx].intact) return;
    auto& b = barrels[idx];
    b.intact = false;
    b.fuseDelay = 0.0f;

    const float bx = b.tx * TILE_SIZE + 8.0f;
    const float by = b.ty * TILE_SIZE + 8.0f;
    constexpr float radius = 38.0f;

    mission.score += 100;
    SpawnExplosion(bx, by, radius, pal);
    SpawnPopup(bx, by - 8.0f, "BOOM! +100", pal.accentGold);
    ev.shakeDuration = std::max(ev.shakeDuration, 0.28f);
    ev.shakeIntensity = std::max(ev.shakeIntensity, 4.0f);
    ev.blasts.push_back(BlastEvent{bx, by, radius, 3});
    ev.sfx.push_back(SfxId::Explosion);

    // Queue chain-reaction on nearby barrels
    for (size_t i = 0; i < barrels.size(); ++i) {
        if (!barrels[i].intact || barrels[i].fuseDelay > 0.0f) continue;
        const float ox = barrels[i].tx * TILE_SIZE + 8.0f;
        const float oy = barrels[i].ty * TILE_SIZE + 8.0f;
        if ((ox - bx) * (ox - bx) + (oy - by) * (oy - by) <= (radius + 6.0f) * (radius + 6.0f)) {
            barrels[i].fuseDelay = 0.14f;
        }
    }

    DamageRadarsInRadius(bx, by, radius, 2, mission, pal, ev);

    const float pcx = playerBox.x + playerBox.width * 0.5f;
    const float pcy = playerBox.y + playerBox.height * 0.5f;
    if (!playerInvuln && !mission.godMode &&
        (pcx - bx) * (pcx - bx) + (pcy - by) * (pcy - by) <= radius * radius) {
        ev.playerDamaged = true;
        ev.damageKnockX = (pcx >= bx) ? 150.0f : -150.0f;
    }
}

bool WorldObjects::RectBlockedByDoor(Rectangle r) const {
    for (const auto& d : doors) {
        if (!d.open && CheckCollisionRecs(r, TileRect(d.tx, d.ty))) return true;
    }
    return false;
}

void WorldObjects::UnlockConnectedDoors(int startIdx, const Palette& pal) {
    const KeyColor kc = doors[static_cast<size_t>(startIdx)].color;
    std::queue<int> q;
    q.push(startIdx);
    doors[static_cast<size_t>(startIdx)].open = true;

    while (!q.empty()) {
        const int idx = q.front();
        q.pop();
        const auto& cur = doors[static_cast<size_t>(idx)];
        SpawnSparks(cur.tx * TILE_SIZE + 8.0f, cur.ty * TILE_SIZE + 8.0f, 8, GetKeyTint(kc, pal), 75.0f, 80.0f);

        for (size_t i = 0; i < doors.size(); ++i) {
            if (doors[i].open || doors[i].color != kc) continue;
            const int dx = std::abs(doors[i].tx - cur.tx);
            const int dy = std::abs(doors[i].ty - cur.ty);
            if (dx + dy == 1) {
                doors[i].open = true;
                q.push(static_cast<int>(i));
            }
        }
    }
}

WorldEvents WorldObjects::Update(const Level& level, Rectangle playerBox, bool playerOnGround,
                                 bool playerInvuln, MissionState& mission, const Palette& pal, float dt) {
    WorldEvents ev{};
    if (muzzleFlashTimer > 0.0f) muzzleFlashTimer = std::max(0.0f, muzzleFlashTimer - dt);
    if (promptCooldown > 0.0f) promptCooldown = std::max(0.0f, promptCooldown - dt);
    if (teleportCooldown > 0.0f) teleportCooldown = std::max(0.0f, teleportCooldown - dt);

    const float pcx = playerBox.x + playerBox.width * 0.5f;
    const float pcy = playerBox.y + playerBox.height * 0.5f;

    auto setToast = [&](const std::string& msg, float dur = 1.6f) {
        ev.toast = msg;
        ev.toastDuration = dur;
    };

    // --- 1. Pickups ---
    for (auto& p : pickups) {
        if (p.collected) continue;
        const Rectangle pr{p.x + 2.0f, p.y + 2.0f, 12.0f, 12.0f};
        if (!CheckCollisionRecs(playerBox, pr)) continue;

        p.collected = true;
        const float cx = p.x + 8.0f;
        const float cy = p.y + 8.0f;

        switch (p.kind) {
            case PickupKind::KeyRed:
                mission.keys[static_cast<int>(KeyColor::Red)]++;
                SpawnPopup(cx, cy - 4, "RED KEY", pal.accentCrimson);
                SpawnSparks(cx, cy, 8, pal.accentCrimson, 65.0f, 40.0f);
                ev.sfx.push_back(SfxId::KeyPickup);
                break;
            case PickupKind::KeyBlue:
                mission.keys[static_cast<int>(KeyColor::Blue)]++;
                SpawnPopup(cx, cy - 4, "BLUE KEY", pal.accentCyan);
                SpawnSparks(cx, cy, 8, pal.accentCyan, 65.0f, 40.0f);
                ev.sfx.push_back(SfxId::KeyPickup);
                break;
            case PickupKind::KeyYellow:
                mission.keys[static_cast<int>(KeyColor::Yellow)]++;
                SpawnPopup(cx, cy - 4, "YELLOW KEY", pal.accentGold);
                SpawnSparks(cx, cy, 8, pal.accentGold, 65.0f, 40.0f);
                ev.sfx.push_back(SfxId::KeyPickup);
                break;
            case PickupKind::KeyGreen:
                mission.keys[static_cast<int>(KeyColor::Green)]++;
                SpawnPopup(cx, cy - 4, "GREEN KEY", pal.radarGlow);
                SpawnSparks(cx, cy, 8, pal.radarGlow, 65.0f, 40.0f);
                ev.sfx.push_back(SfxId::KeyPickup);
                break;
            case PickupKind::FloppyDisk:
                mission.floppyDisks++;
                mission.score += 100;
                SpawnPopup(cx, cy - 4, "FLOPPY DISK", pal.accentCyan);
                SpawnSparks(cx, cy, 8, pal.accentCyan, 65.0f, 40.0f);
                setToast("FLOPPY DISK! HACK A COMPUTER TERMINAL");
                ev.sfx.push_back(SfxId::KeyPickup);
                break;
            case PickupKind::Dynamite:
                mission.hasDynamite = true;
                mission.score += 100;
                SpawnPopup(cx, cy - 4, "DYNAMITE!", pal.accentCrimson);
                SpawnSparks(cx, cy, 10, pal.accentGold, 75.0f, 40.0f);
                setToast("DYNAMITE! BLAST OPEN THE EXIT DOOR");
                ev.sfx.push_back(SfxId::KeyPickup);
                break;
            case PickupKind::Ammo:
                mission.ammo += 8;
                SpawnPopup(cx, cy - 4, "+8 AMMO", pal.accentGold);
                SpawnSparks(cx, cy, 6, pal.accentGold, 55.0f, 50.0f);
                ev.sfx.push_back(SfxId::Pickup);
                break;
            case PickupKind::Medkit:
                if (mission.hp < mission.maxHp) {
                    mission.hp++;
                    SpawnPopup(cx, cy - 4, "+1 HP", pal.radarGlow);
                } else {
                    mission.score += 200;
                    SpawnPopup(cx, cy - 4, "+200", pal.radarGlow);
                }
                SpawnSparks(cx, cy, 8, pal.radarGlow, 60.0f, 30.0f);
                ev.sfx.push_back(SfxId::Pickup);
                break;
            case PickupKind::Briefcase:
                mission.score += 250;
                mission.lootCollected++;
                SpawnPopup(cx, cy - 4, "+250", pal.accentGold);
                SpawnSparks(cx, cy, 6, pal.accentGold, 50.0f, 40.0f);
                ev.sfx.push_back(SfxId::Pickup);
                break;
            case PickupKind::MoneyBag:
                mission.score += 500;
                mission.lootCollected++;
                SpawnPopup(cx, cy - 4, "+500", pal.radarGlow);
                SpawnSparks(cx, cy, 10, pal.radarGlow, 70.0f, 40.0f);
                ev.sfx.push_back(SfxId::Pickup);
                break;
            case PickupKind::Watch:
                mission.score += 150;
                mission.lootCollected++;
                SpawnPopup(cx, cy - 4, "+150", pal.accentCyan);
                SpawnSparks(cx, cy, 6, pal.accentCyan, 50.0f, 40.0f);
                ev.sfx.push_back(SfxId::Pickup);
                break;
            case PickupKind::LetterS:
            case PickupKind::LetterA:
            case PickupKind::LetterW: {
                const char ch = (p.kind == PickupKind::LetterS) ? 'S'
                              : (p.kind == PickupKind::LetterA) ? 'A' : 'W';
                if (mission.CollectSawLetter(ch)) {
                    SpawnPopup(cx, cy - 8, "S-A-W +10000!", pal.accentGold);
                    SpawnSparks(cx, cy, 24, pal.accentGold, 120.0f, 60.0f);
                    setToast("S-A-W ORDER BONUS! +10,000 PTS!", 2.5f);
                    ev.shakeDuration = std::max(ev.shakeDuration, 0.16f);
                    ev.shakeIntensity = std::max(ev.shakeIntensity, 2.0f);
                    ev.sfx.push_back(SfxId::SawBonus);
                } else {
                    std::string s(1, ch);
                    SpawnPopup(cx, cy - 4, s + " +200", pal.accentGold);
                    SpawnSparks(cx, cy, 10, pal.accentGold, 75.0f, 40.0f);
                    ev.sfx.push_back(SfxId::KeyPickup);
                }
                break;
            }
            case PickupKind::SpyGlasses:
                mission.hasGlasses = true;
                mission.score += 250;
                SpawnPopup(cx, cy - 6, "SPY GLASSES!", pal.accentCyan);
                SpawnSparks(cx, cy, 14, pal.accentCyan, 90.0f, 30.0f);
                setToast("SPY GLASSES! HIDDEN BLOCKS REVEALED", 2.2f);
                ev.sfx.push_back(SfxId::KeyPickup);
                break;
            case PickupKind::SpeedBoots:
                mission.hasBoots = true;
                mission.score += 250;
                SpawnPopup(cx, cy - 6, "SPEED BOOTS!", pal.accentGold);
                SpawnSparks(cx, cy, 14, pal.accentGold, 90.0f, 30.0f);
                setToast("SPEED BOOTS! FASTER RUN & JUMP", 2.2f);
                ev.sfx.push_back(SfxId::KeyPickup);
                break;
        }
    }

    // --- 2. Locked Doors ---
    const Rectangle interactBox{playerBox.x - 2.0f, playerBox.y, playerBox.width + 4.0f, playerBox.height};
    for (size_t i = 0; i < doors.size(); ++i) {
        auto& d = doors[i];
        if (d.open) {
            d.openProgress = std::min(1.0f, d.openProgress + dt * 4.5f);
            continue;
        }
        if (CheckCollisionRecs(interactBox, TileRect(d.tx, d.ty))) {
            const int ki = static_cast<int>(d.color);
            if (mission.keys[ki] > 0) {
                mission.keys[ki]--;
                UnlockConnectedDoors(static_cast<int>(i), pal);
                SpawnPopup(d.tx * TILE_SIZE + 8.0f, d.ty * TILE_SIZE - 2.0f, "UNLOCKED!", GetKeyTint(d.color, pal));
                setToast(std::string(GetKeyName(d.color)) + " DOOR UNLOCKED!");
                ev.sfx.push_back(SfxId::DoorUnlock);
            } else if (promptCooldown <= 0.0f) {
                promptCooldown = 1.2f;
                setToast(std::string("NEED ") + GetKeyName(d.color) + " KEYCARD");
            }
        }
    }

    // --- 3. Computer Terminals ---
    for (auto& t : terminals) {
        if (t.hacked) continue;
        if (CheckCollisionRecs(playerBox, TileRect(t.tx, t.ty))) {
            if (mission.floppyDisks > 0) {
                mission.floppyDisks--;
                t.hacked = true;
                mission.lasersDisabled = true;
                mission.score += 300;
                for (auto& l : lasers) {
                    if (l.active) {
                        l.active = false;
                        SpawnSparks(l.tx * TILE_SIZE + 8.0f, l.ty * TILE_SIZE + 8.0f, 8, pal.accentCyan, 60.0f, 40.0f);
                    }
                }
                SpawnPopup(t.tx * TILE_SIZE + 8.0f, t.ty * TILE_SIZE - 4.0f, "HACKED +300", pal.radarGlow);
                SpawnSparks(t.tx * TILE_SIZE + 8.0f, t.ty * TILE_SIZE + 8.0f, 12, pal.radarGlow, 80.0f, 50.0f);
                setToast("TERMINAL HACKED! LASERS DISABLED", 2.0f);
                ev.shakeDuration = std::max(ev.shakeDuration, 0.14f);
                ev.shakeIntensity = std::max(ev.shakeIntensity, 1.8f);
                ev.sfx.push_back(SfxId::TerminalHack);
            } else if (promptCooldown <= 0.0f) {
                promptCooldown = 1.2f;
                setToast("NEED FLOPPY DISK TO HACK TERMINAL");
            }
        }
    }

    // --- 4. Active Laser Barriers ---
    if (!playerInvuln && !mission.godMode) {
        for (const auto& l : lasers) {
            if (!l.active) continue;
            const Rectangle lr{
                static_cast<float>(l.tx * TILE_SIZE + 6),
                static_cast<float>(l.ty * TILE_SIZE),
                4.0f,
                static_cast<float>(TILE_SIZE)
            };
            if (CheckCollisionRecs(playerBox, lr)) {
                ev.playerDamaged = true;
                ev.damageKnockX = (pcx < l.tx * TILE_SIZE + 8.0f) ? -140.0f : 140.0f;
                ev.shakeDuration = std::max(ev.shakeDuration, 0.22f);
                ev.shakeIntensity = std::max(ev.shakeIntensity, 3.0f);
                SpawnSparks(pcx, pcy, 12, pal.accentCrimson, 100.0f, 100.0f);
                break;
            }
        }
    }

    // --- 5. Bullets ---
    for (auto& b : bullets) {
        if (!b.alive) continue;
        b.x += b.vx * dt;
        b.y += b.vy * dt;
        b.life -= dt;
        if (b.life <= 0.0f) {
            b.alive = false;
            continue;
        }

        const Rectangle br{b.x - 2.0f, b.y - 2.0f, 4.0f, 4.0f};
        const int btx = static_cast<int>(std::floor(b.x / TILE_SIZE));
        const int bty = static_cast<int>(std::floor(b.y / TILE_SIZE));

        // Solid wall or closed door
        if (IsTileSolid(level.GetTile(btx, bty)) || RectBlockedByDoor(br)) {
            b.alive = false;
            SpawnSparks(b.x, b.y, 5, b.color, 65.0f, 90.0f);
            continue;
        }

        // Enemy bullet hits player
        if (!b.fromPlayer) {
            if (!playerInvuln && !mission.godMode && CheckCollisionRecs(br, playerBox)) {
                b.alive = false;
                ev.playerDamaged = true;
                ev.damageKnockX = (b.vx >= 0.0f) ? 125.0f : -125.0f;
                ev.shakeDuration = std::max(ev.shakeDuration, 0.20f);
                ev.shakeIntensity = std::max(ev.shakeIntensity, 2.8f);
                SpawnSparks(b.x, b.y, 10, pal.accentCrimson, 90.0f, 100.0f);
            }
            continue;
        }

        // Player bullet hits explosive barrel
        bool hitBarrel = false;
        for (size_t bi = 0; bi < barrels.size(); ++bi) {
            if (!barrels[bi].intact) continue;
            const Rectangle barr{
                static_cast<float>(barrels[bi].tx * TILE_SIZE + 2),
                static_cast<float>(barrels[bi].ty * TILE_SIZE + 2),
                12.0f, 14.0f
            };
            if (CheckCollisionRecs(br, barr)) {
                b.alive = false;
                hitBarrel = true;
                DetonateBarrel(bi, playerBox, playerInvuln, mission, pal, ev);
                break;
            }
        }
        if (hitBarrel) continue;

        // Hit Radar Dish
        if (b.fromPlayer) {
            for (auto& r : radars) {
                if (r.destroyed) continue;
                const Rectangle rr{
                    static_cast<float>(r.tx * TILE_SIZE + 1),
                    static_cast<float>(r.ty * TILE_SIZE + 1),
                    14.0f, 14.0f
                };
                if (CheckCollisionRecs(br, rr)) {
                    b.alive = false;
                    r.hp--;
                    r.flashTimer = 0.12f;
                    const float rx = r.tx * TILE_SIZE + 8.0f;
                    const float ry = r.ty * TILE_SIZE + 8.0f;
                    SpawnSparks(b.x, b.y, 8, pal.accentGold, 85.0f, 120.0f);

                    if (r.hp <= 0) {
                        r.destroyed = true;
                        mission.score += 1000;
                        SpawnExplosion(rx, ry, 28.0f, pal);
                        SpawnPopup(rx, ry - 8.0f, "RADAR +1000", pal.accentGold);
                        ev.shakeDuration = std::max(ev.shakeDuration, 0.30f);
                        ev.shakeIntensity = std::max(ev.shakeIntensity, 4.0f);
                        ev.sfx.push_back(SfxId::Explosion);

                        // Check if all radars in level are destroyed
                        bool anyLeft = false;
                        for (const auto& other : radars) {
                            if (!other.destroyed) { anyLeft = true; break; }
                        }
                        if (!anyLeft) {
                            mission.radarDestroyed = true;
                            setToast("RADAR DESTROYED! HEAD TO THE EXIT!", 2.2f);
                        }
                    } else {
                        ev.shakeDuration = std::max(ev.shakeDuration, 0.08f);
                        ev.shakeIntensity = std::max(ev.shakeIntensity, 1.4f);
                        ev.sfx.push_back(SfxId::RadarHit);
                    }
                    break;
                }
            }
        }
    }
    bullets.erase(
        std::remove_if(bullets.begin(), bullets.end(), [](const Bullet& b) { return !b.alive; }),
        bullets.end()
    );

    // --- 6. Radar visual timers ---
    for (auto& r : radars) {
        if (r.flashTimer > 0.0f) r.flashTimer = std::max(0.0f, r.flashTimer - dt);
        if (r.destroyed) {
            r.smokeTimer -= dt;
            if (r.smokeTimer <= 0.0f) {
                r.smokeTimer = RandF(0.18f, 0.38f);
                SpawnSparks(r.tx * TILE_SIZE + RandF(5.0f, 11.0f),
                            r.ty * TILE_SIZE + 12.0f,
                            1, pal.textMuted, 14.0f, -28.0f);
            }
        }
    }

    // --- 6b. Barrel chain-reaction timers ---
    for (size_t bi = 0; bi < barrels.size(); ++bi) {
        if (barrels[bi].intact && barrels[bi].fuseDelay > 0.0f) {
            barrels[bi].fuseDelay -= dt;
            if (barrels[bi].fuseDelay <= 0.0f) {
                DetonateBarrel(bi, playerBox, playerInvuln, mission, pal, ev);
            }
        }
    }

    // --- 6c. Crumbling floor blocks ---
    const Rectangle feetProbe{playerBox.x + 1.0f, playerBox.y + playerBox.height, playerBox.width - 2.0f, 3.0f};
    for (auto& c : crumbles) {
        if (c.state == CrumbleState::Solid) {
            if (playerOnGround && CheckCollisionRecs(feetProbe, TileRect(c.tx, c.ty))) {
                c.state = CrumbleState::Shaking;
                c.timer = 0.45f;
            }
        } else if (c.state == CrumbleState::Shaking) {
            c.timer -= dt;
            if (c.timer <= 0.0f) {
                c.state = CrumbleState::Broken;
                c.timer = 3.0f; // Regenerates so you can never soft-lock
                SpawnSparks(c.tx * TILE_SIZE + 8.0f, c.ty * TILE_SIZE + 8.0f, 10, pal.brickLight, 70.0f, 220.0f);
            }
        } else if (c.state == CrumbleState::Broken) {
            c.timer -= dt;
            if (c.timer <= 0.0f && !CheckCollisionRecs(playerBox, TileRect(c.tx, c.ty))) {
                c.state = CrumbleState::Solid;
                SpawnSparks(c.tx * TILE_SIZE + 8.0f, c.ty * TILE_SIZE + 8.0f, 5, pal.accentCyan, 35.0f, 20.0f);
            }
        }
    }

    // --- 6d. Teleporters ---
    if (teleportCooldown <= 0.0f) {
        for (size_t ti = 0; ti < teleporters.size(); ++ti) {
            const auto& tp = teleporters[ti];
            const Rectangle pad{
                static_cast<float>(tp.tx * TILE_SIZE + 3),
                static_cast<float>(tp.ty * TILE_SIZE + 4),
                10.0f, 12.0f
            };
            if (!CheckCollisionRecs(playerBox, pad)) continue;
            for (size_t tj = 0; tj < teleporters.size(); ++tj) {
                if (ti == tj || teleporters[tj].channel != tp.channel) continue;
                const auto& dst = teleporters[tj];
                ev.teleported = true;
                ev.teleportDest = Vector2{
                    static_cast<float>(dst.tx * TILE_SIZE + 3),
                    static_cast<float>(dst.ty * TILE_SIZE + 1)
                };
                teleportCooldown = 0.75f;
                ev.sfx.push_back(SfxId::Teleport);
                const Color col = (tp.channel == 'P') ? pal.accentCyan : pal.accentGold;
                SpawnSparks(tp.tx * TILE_SIZE + 8.0f, tp.ty * TILE_SIZE + 8.0f, 12, col, 80.0f, 20.0f);
                SpawnSparks(dst.tx * TILE_SIZE + 8.0f, dst.ty * TILE_SIZE + 8.0f, 12, col, 80.0f, 20.0f);
                break;
            }
            if (ev.teleported) break;
        }
    }

    // --- 7. Exit Doors & Dynamite Fuse ---
    for (auto& e : exits) {
        const Rectangle er = TileRect(e.tx, e.ty);
        const float ex = e.tx * TILE_SIZE + 8.0f;
        const float ey = e.ty * TILE_SIZE + 8.0f;

        if (e.state == ExitState::Sealed) {
            if (CheckCollisionRecs(playerBox, er)) {
                if (!mission.radarDestroyed) {
                    if (promptCooldown <= 0.0f) {
                        promptCooldown = 1.4f;
                        setToast("DESTROY THE RADAR DISH FIRST!");
                    }
                } else if (!mission.hasDynamite) {
                    if (promptCooldown <= 0.0f) {
                        promptCooldown = 1.4f;
                        setToast("FIND DYNAMITE TO BLAST EXIT!");
                    }
                } else {
                    mission.hasDynamite = false;
                    e.state = ExitState::Armed;
                    e.fuseTimer = e.maxFuse;
                    SpawnPopup(ex, ey - 8.0f, "TNT PLANTED!", pal.accentCrimson);
                    setToast("FUSE LIT! STEP BACK!", 1.8f);
                }
            }
        } else if (e.state == ExitState::Armed) {
            e.fuseTimer -= dt;
            e.sparkTimer -= dt;
            if (e.sparkTimer <= 0.0f) {
                e.sparkTimer = 0.06f;
                SpawnSparks(ex + 2.0f, ey + 2.0f, 2, pal.accentGold, 55.0f, 120.0f);
            }
            if (e.fuseTimer <= 0.0f) {
                e.state = ExitState::Open;
                mission.score += 500;
                SpawnExplosion(ex, ey, e.blastRadius + 6.0f, pal);
                SpawnPopup(ex, ey - 10.0f, "BOOM! +500", pal.accentGold);
                ev.blasts.push_back(BlastEvent{ex, ey, e.blastRadius + 4.0f, 5});
                ev.sfx.push_back(SfxId::Explosion);
                ev.shakeDuration = std::max(ev.shakeDuration, 0.38f);
                ev.shakeIntensity = std::max(ev.shakeIntensity, 5.5f);
                setToast("EXIT OPEN! ESCAPE NOW!", 2.0f);

                // Hurt Sunila if she stood too close to the blast!
                const float dx = pcx - ex;
                const float dy = pcy - ey;
                if (!playerInvuln && !mission.godMode && (dx * dx + dy * dy <= e.blastRadius * e.blastRadius)) {
                    ev.playerDamaged = true;
                    ev.damageKnockX = (dx >= 0.0f) ? 160.0f : -160.0f;
                }
            }
        } else if (e.state == ExitState::Open) {
            if (CheckCollisionRecs(playerBox, er) && !mission.missionComplete) {
                mission.missionComplete = true;
                ev.missionCleared = true;
            }
        }
    }

    // --- 8. Update VFX ---
    for (auto& s : sparks) {
        s.x += s.vx * dt;
        s.y += s.vy * dt;
        s.vy += s.gravity * dt;
        s.life -= dt;
    }
    sparks.erase(
        std::remove_if(sparks.begin(), sparks.end(), [](const SparkParticle& s) { return s.life <= 0.0f; }),
        sparks.end()
    );

    for (auto& r : rings) {
        r.life -= dt;
        const float t = 1.0f - std::clamp(r.life / r.maxLife, 0.0f, 1.0f);
        r.radius = 2.0f + (r.maxRadius - 2.0f) * t;
    }
    rings.erase(
        std::remove_if(rings.begin(), rings.end(), [](const ExplosionRing& r) { return r.life <= 0.0f; }),
        rings.end()
    );

    for (auto& ft : popups) {
        ft.y += ft.vy * dt;
        ft.vy *= std::max(0.0f, 1.0f - dt * 2.5f);
        ft.life -= dt;
    }
    popups.erase(
        std::remove_if(popups.begin(), popups.end(), [](const FloatingText& f) { return f.life <= 0.0f; }),
        popups.end()
    );

    return ev;
}

void WorldObjects::Draw(const Palette& pal, float camX, float camY, double simTime, bool hasGlasses) const {
    const int ox = static_cast<int>(std::round(camX));
    const int oy = static_cast<int>(std::round(camY));

    // --- Invisible Platforms ---
    for (const auto& inv : invisibles) {
        const int x = inv.tx * TILE_SIZE - ox;
        const int y = inv.ty * TILE_SIZE - oy;
        if (hasGlasses) {
            const float pulse = 0.55f + 0.35f * static_cast<float>(std::sin(simTime * 5.0 + inv.tx));
            DrawRectangle(x, y, TILE_SIZE, TILE_SIZE, ColorAlpha(pal.accentCyan, 0.22f));
            DrawRectangleLines(x, y, TILE_SIZE, TILE_SIZE, ColorAlpha(pal.accentCyan, pulse));
            DrawRectangle(x + 2, y + 2, TILE_SIZE - 4, 2, ColorAlpha(WHITE, pulse * 0.7f));
        } else if (static_cast<int>(simTime * 3.0 + inv.tx * 7 + inv.ty * 3) % 11 == 0) {
            // Subtle rare shimmer pixel so sharp-eyed players get a hint
            DrawPixel(x + 8, y + 2, ColorAlpha(pal.accentCyan, 0.35f));
        }
    }

    // --- Crumbling Floor Blocks ---
    for (const auto& c : crumbles) {
        if (c.state == CrumbleState::Broken) {
            if (c.timer < 0.8f) {
                const int x = c.tx * TILE_SIZE - ox;
                const int y = c.ty * TILE_SIZE - oy;
                DrawRectangleLines(x + 1, y + 1, TILE_SIZE - 2, TILE_SIZE - 2, ColorAlpha(pal.brickLight, 0.35f));
            }
            continue;
        }
        const int jitter = (c.state == CrumbleState::Shaking)
                               ? ((static_cast<int>(simTime * 48.0) % 2 == 0) ? -1 : 1)
                               : 0;
        const int x = c.tx * TILE_SIZE - ox + jitter;
        const int y = c.ty * TILE_SIZE - oy;
        DrawRectangle(x, y, TILE_SIZE, TILE_SIZE, pal.brickMortar);
        DrawRectangle(x + 1, y + 1, TILE_SIZE - 2, TILE_SIZE - 2, pal.brickBase);
        DrawRectangle(x + 1, y + 1, TILE_SIZE - 2, 2, pal.ladderRung);
        // Crack lines
        DrawLine(x + 3, y + 3, x + 8, y + 8, pal.bgDeep);
        DrawLine(x + 8, y + 8, x + 6, y + 14, pal.bgDeep);
        DrawLine(x + 8, y + 8, x + 13, y + 11, pal.bgDeep);
    }

    // --- Teleporters ---
    for (const auto& tp : teleporters) {
        const int x = tp.tx * TILE_SIZE - ox;
        const int y = tp.ty * TILE_SIZE - oy;
        const Color col = (tp.channel == 'P') ? pal.accentCyan : pal.accentGold;
        DrawRectangle(x + 2, y + 13, 12, 3, pal.wallLight);
        DrawRectangle(x + 4, y + 12, 8, 1, col);
        const float pulse = 0.5f + 0.5f * static_cast<float>(std::sin(simTime * 7.0));
        DrawCircle(x + 8, y + 7, 4.5f + pulse, ColorAlpha(col, 0.25f));
        DrawCircleLines(x + 8, y + 7, 4.5f + pulse, col);
        DrawPixel(x + 8, y + 7, WHITE);
    }

    // --- Explosive Barrels ---
    for (const auto& b : barrels) {
        if (!b.intact) continue;
        const int x = b.tx * TILE_SIZE - ox;
        const int y = b.ty * TILE_SIZE - oy;
        const bool warn = (b.fuseDelay > 0.0f && static_cast<int>(simTime * 28.0) % 2 == 0);
        DrawRectangle(x + 3, y + 2, 10, 14, warn ? WHITE : pal.accentCrimson);
        DrawRectangle(x + 2, y + 3, 12, 2, pal.wallDark);
        DrawRectangle(x + 2, y + 12, 12, 2, pal.wallDark);
        DrawRectangle(x + 5, y + 6, 6, 5, pal.accentGold);
        DrawPixel(x + 7, y + 7, pal.bgDeep);
        DrawPixel(x + 8, y + 8, pal.bgDeep);
        DrawPixel(x + 7, y + 9, pal.bgDeep);
    }

    // --- Exits ---
    for (const auto& e : exits) {
        const int x = e.tx * TILE_SIZE - ox;
        const int y = e.ty * TILE_SIZE - oy;
        if (e.state == ExitState::Open) {
            // Glowing emerald escape doorway
            DrawRectangle(x, y, TILE_SIZE, TILE_SIZE, pal.wallDark);
            DrawRectangle(x + 2, y + 2, TILE_SIZE - 4, TILE_SIZE - 2, pal.radarRing);
            const float pulse = 0.6f + 0.4f * static_cast<float>(std::sin(simTime * 7.0));
            DrawRectangle(x + 4, y + 4, TILE_SIZE - 8, TILE_SIZE - 4, ColorAlpha(pal.radarGlow, pulse));
            DrawText("E", x + 5, y + 3, 10, pal.bgDeep);
        } else {
            // Reinforced steel vault door
            DrawRectangle(x, y, TILE_SIZE, TILE_SIZE, pal.wallDark);
            DrawRectangle(x + 1, y + 1, TILE_SIZE - 2, TILE_SIZE - 2, pal.wallLight);
            DrawRectangle(x + 3, y + 3, TILE_SIZE - 6, TILE_SIZE - 6, pal.wallBase);
            DrawLine(x + 3, y + 3, x + 12, y + 12, pal.wallDark);
            DrawLine(x + 12, y + 3, x + 3, y + 12, pal.wallDark);
            // Small status light
            const bool blink = (static_cast<int>(simTime * 12.0) % 2 == 0);
            Color lamp = (e.state == ExitState::Armed && blink) ? pal.accentGold : pal.accentCrimson;
            DrawRectangle(x + 6, y + 1, 4, 2, lamp);

            if (e.state == ExitState::Armed) {
                // Planted TNT bundle + countdown ring
                DrawRectangle(x + 5, y + 9, 6, 5, pal.accentCrimson);
                DrawRectangle(x + 5, y + 11, 6, 1, pal.bgDeep);
                const float frac = std::clamp(e.fuseTimer / e.maxFuse, 0.0f, 1.0f);
                DrawRectangle(x, y - 5, TILE_SIZE, 3, BLACK);
                DrawRectangle(x, y - 5, static_cast<int>(TILE_SIZE * frac), 3,
                              blink ? WHITE : pal.accentCrimson);
                DrawCircleLines(x + 8, y + 8, e.blastRadius, ColorAlpha(pal.accentCrimson, blink ? 0.55f : 0.25f));
            }
        }
    }

    // --- Terminals ---
    for (const auto& t : terminals) {
        const int x = t.tx * TILE_SIZE - ox;
        const int y = t.ty * TILE_SIZE - oy;
        DrawRectangle(x + 2, y + 2, 12, 14, pal.wallDark);
        DrawRectangle(x + 3, y + 3, 10, 12, pal.wallBase);
        const bool blink = (static_cast<int>(simTime * 4.0) % 2 == 0);
        Color screen = t.hacked ? pal.radarGlow : (blink ? pal.accentCyan : pal.bgMid);
        DrawRectangle(x + 4, y + 4, 8, 5, screen);
        // Floppy slot & keyboard
        DrawRectangle(x + 4, y + 11, 4, 1, t.hacked ? pal.radarGlow : pal.accentCrimson);
        DrawRectangle(x + 4, y + 13, 8, 2, pal.wallLight);
    }

    // --- Radars ---
    for (const auto& r : radars) {
        const int x = r.tx * TILE_SIZE - ox;
        const int y = r.ty * TILE_SIZE - oy;
        // Pedestal
        DrawRectangle(x + 3, y + 13, 10, 3, pal.wallDark);
        DrawRectangle(x + 5, y + 11, 6, 2, pal.wallLight);
        if (r.destroyed) {
            // Scorched broken stump
            DrawRectangle(x + 6, y + 8, 4, 3, pal.wallDark);
            DrawPixel(x + 7, y + 7, pal.accentCrimson);
        } else {
            const bool flash = r.flashTimer > 0.0f;
            const int tilt = static_cast<int>(std::round(std::sin(simTime * 3.0) * 2.0));
            Color dishCol = flash ? WHITE : pal.textPrimary;
            Color rimCol = flash ? WHITE : pal.accentCyan;
            DrawLine(x + 8, y + 11, x + 8 + tilt, y + 6, pal.wallLight);
            DrawCircle(x + 8 + tilt, y + 5, 5.0f, rimCol);
            DrawCircle(x + 8 + tilt, y + 5, 3.5f, dishCol);
            DrawPixel(x + 8 + tilt * 2, y + 2, pal.accentCrimson);

            // 3 tiny HP pips above radar
            for (int i = 0; i < r.maxHp; ++i) {
                Color pip = (i < r.hp) ? pal.accentCrimson : pal.wallDark;
                DrawRectangle(x + 2 + i * 4, y - 4, 3, 2, pip);
            }
        }
    }

    // --- Locked Doors ---
    for (const auto& d : doors) {
        if (d.openProgress >= 0.99f) continue;
        const int x = d.tx * TILE_SIZE - ox;
        const int h = static_cast<int>(std::round(TILE_SIZE * (1.0f - d.openProgress)));
        const int y = d.ty * TILE_SIZE - oy;
        const Color tint = GetKeyTint(d.color, pal);

        DrawRectangle(x, y, TILE_SIZE, h, pal.wallDark);
        if (h > 2) {
            DrawRectangle(x + 2, y + 1, TILE_SIZE - 4, h - 2, tint);
            DrawRectangle(x + 4, y + 2, TILE_SIZE - 8, std::max(0, h - 4), pal.bgDeep);
        }
        if (h >= 10) {
            DrawKeySymbol(x + 8, y + h / 2, d.color, tint);
        }
    }

    // --- Lasers ---
    for (const auto& l : lasers) {
        const int x = l.tx * TILE_SIZE - ox;
        const int y = l.ty * TILE_SIZE - oy;
        // Top/bottom emitter caps
        DrawRectangle(x + 5, y, 6, 2, pal.wallLight);
        DrawRectangle(x + 5, y + TILE_SIZE - 2, 6, 2, pal.wallLight);
        if (l.active) {
            const float flicker = 0.7f + 0.3f * static_cast<float>(std::sin(simTime * 28.0 + l.ty));
            DrawRectangle(x + 6, y, 4, TILE_SIZE, ColorAlpha(pal.accentCrimson, flicker * 0.65f));
            DrawRectangle(x + 7, y, 2, TILE_SIZE, ColorAlpha(WHITE, flicker * 0.85f));
        }
    }

    // --- Pickups ---
    for (const auto& p : pickups) {
        if (p.collected) continue;
        const int bob = static_cast<int>(std::round(std::sin(simTime * 4.5 + p.bobOffset) * 1.5));
        const int x = static_cast<int>(p.x) - ox;
        const int y = static_cast<int>(p.y) - oy + bob;

        switch (p.kind) {
            case PickupKind::KeyRed:
            case PickupKind::KeyBlue:
            case PickupKind::KeyYellow:
            case PickupKind::KeyGreen: {
                const KeyColor kc = static_cast<KeyColor>(static_cast<int>(p.kind));
                const Color c = GetKeyTint(kc, pal);
                DrawRectangle(x + 3, y + 4, 10, 7, pal.bgDeep);
                DrawRectangle(x + 4, y + 5, 8, 5, c);
                DrawKeySymbol(x + 8, y + 7, kc, pal.bgDeep);
                break;
            }
            case PickupKind::FloppyDisk:
                DrawRectangle(x + 3, y + 3, 10, 10, pal.accentCyan);
                DrawRectangle(x + 5, y + 3, 6, 4, pal.textPrimary); // Metal shutter
                DrawRectangle(x + 5, y + 8, 6, 4, pal.bgDeep);      // Label
                DrawPixel(x + 11, y + 11, pal.bgDeep);
                break;
            case PickupKind::Dynamite:
                DrawRectangle(x + 4, y + 5, 2, 8, pal.accentCrimson);
                DrawRectangle(x + 7, y + 5, 2, 8, pal.accentCrimson);
                DrawRectangle(x + 10, y + 5, 2, 8, pal.accentCrimson);
                DrawRectangle(x + 4, y + 8, 8, 2, pal.bgDeep); // Tape band
                DrawLine(x + 8, y + 5, x + 10, y + 2, pal.textMuted);
                DrawPixel(x + 10, y + 2, (static_cast<int>(simTime * 16.0) % 2 == 0) ? pal.accentGold : WHITE);
                break;
            case PickupKind::Ammo:
                DrawRectangle(x + 3, y + 6, 10, 6, pal.wallDark);
                DrawRectangle(x + 4, y + 7, 8, 4, pal.accentGold);
                DrawRectangle(x + 4, y + 8, 8, 1, pal.bgDeep);
                break;
            case PickupKind::Medkit:
                DrawRectangle(x + 3, y + 4, 10, 8, pal.textPrimary);
                DrawRectangle(x + 7, y + 5, 2, 6, pal.accentCrimson);
                DrawRectangle(x + 5, y + 7, 6, 2, pal.accentCrimson);
                break;
            case PickupKind::Briefcase:
                DrawRectangle(x + 6, y + 4, 4, 2, pal.wallLight);
                DrawRectangle(x + 3, y + 6, 10, 7, pal.ladderWood);
                DrawRectangle(x + 3, y + 9, 10, 1, pal.accentGold);
                DrawRectangle(x + 7, y + 8, 2, 2, pal.accentGold);
                break;
            case PickupKind::MoneyBag:
                DrawRectangle(x + 6, y + 3, 4, 2, pal.accentGold);
                DrawCircle(x + 8, y + 9, 4.5f, pal.radarGlow);
                DrawText("$", x + 6, y + 5, 8, pal.bgDeep);
                break;
            case PickupKind::Watch:
                DrawRectangle(x + 7, y + 2, 2, 12, pal.wallLight);
                DrawCircle(x + 8, y + 8, 3.5f, pal.accentCyan);
                DrawCircle(x + 8, y + 8, 2.0f, pal.bgDeep);
                DrawPixel(x + 8, y + 7, pal.accentGold);
                break;
            case PickupKind::LetterS:
            case PickupKind::LetterA:
            case PickupKind::LetterW: {
                const char txt[2] = {
                    (p.kind == PickupKind::LetterS) ? 'S'
                    : (p.kind == PickupKind::LetterA) ? 'A' : 'W',
                    '\0'
                };
                DrawRectangle(x + 2, y + 2, 12, 12, pal.bgDeep);
                DrawRectangleLines(x + 2, y + 2, 12, 12, pal.accentGold);
                DrawText(txt, x + 5, y + 3, 10, pal.accentGold);
                break;
            }
            case PickupKind::SpyGlasses:
                DrawRectangle(x + 2, y + 6, 5, 4, pal.bgDeep);
                DrawRectangle(x + 9, y + 6, 5, 4, pal.bgDeep);
                DrawRectangle(x + 3, y + 7, 3, 2, pal.accentCyan);
                DrawRectangle(x + 10, y + 7, 3, 2, pal.accentCyan);
                DrawRectangle(x + 7, y + 7, 2, 1, pal.wallLight);
                break;
            case PickupKind::SpeedBoots:
                DrawRectangle(x + 4, y + 4, 4, 7, pal.accentGold);
                DrawRectangle(x + 4, y + 9, 8, 3, pal.accentCrimson);
                DrawPixel(x + 2, y + 8, pal.accentCyan);
                DrawPixel(x + 1, y + 10, pal.accentCyan);
                break;
        }
    }

    // --- Bullets & Muzzle Flash ---
    for (const auto& b : bullets) {
        if (!b.alive) continue;
        const int bx = static_cast<int>(std::round(b.x)) - ox;
        const int by = static_cast<int>(std::round(b.y)) - oy;
        if (b.fromPlayer) {
            DrawRectangle(bx - 2, by - 1, 5, 2, b.color);
            DrawRectangle(bx - 1, by - 1, 2, 1, WHITE);
        } else {
            DrawCircle(bx, by, 2.2f, b.color);
            DrawPixel(bx, by, WHITE);
        }
    }
    if (muzzleFlashTimer > 0.0f) {
        const int mx = static_cast<int>(std::round(muzzleX)) - ox;
        const int my = static_cast<int>(std::round(muzzleY)) - oy;
        DrawCircle(mx + muzzleDir * 2, my, 3.5f, WHITE);
        DrawCircle(mx + muzzleDir * 3, my, 2.0f, pal.accentGold);
    }

    // --- Explosion Rings ---
    for (const auto& r : rings) {
        const float alpha = std::clamp(r.life / r.maxLife, 0.0f, 1.0f);
        DrawCircle(static_cast<int>(std::round(r.x)) - ox,
                   static_cast<int>(std::round(r.y)) - oy,
                   r.radius, ColorAlpha(r.color, alpha * 0.55f));
        DrawCircleLines(static_cast<int>(std::round(r.x)) - ox,
                        static_cast<int>(std::round(r.y)) - oy,
                        r.radius, ColorAlpha(r.color, alpha));
    }

    // --- Sparks ---
    for (const auto& s : sparks) {
        const float alpha = std::clamp(s.life / s.maxLife, 0.0f, 1.0f);
        DrawRectangle(static_cast<int>(std::round(s.x)) - ox,
                      static_cast<int>(std::round(s.y)) - oy,
                      static_cast<int>(std::ceil(s.size)),
                      static_cast<int>(std::ceil(s.size)),
                      ColorAlpha(s.color, alpha));
    }

    // --- Floating Score Popups ---
    for (const auto& ft : popups) {
        const float alpha = std::clamp(ft.life / ft.maxLife, 0.0f, 1.0f);
        const int tw = MeasureText(ft.text.c_str(), 10);
        const int fx = static_cast<int>(std::round(ft.x)) - ox - tw / 2;
        const int fy = static_cast<int>(std::round(ft.y)) - oy;
        DrawText(ft.text.c_str(), fx + 1, fy + 1, 10, ColorAlpha(BLACK, alpha));
        DrawText(ft.text.c_str(), fx, fy, 10, ColorAlpha(ft.color, alpha));
    }
}

} // namespace saw
