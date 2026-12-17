#pragma once

#include "raylib.h"
#include "engine/audio.hpp"
#include "engine/palette.hpp"
#include "systems/mission.hpp"
#include "world/level.hpp"

#include <string>
#include <vector>

namespace saw {

enum class PickupKind : uint8_t {
    KeyRed,
    KeyBlue,
    KeyYellow,
    KeyGreen,
    FloppyDisk,
    Dynamite,
    Ammo,
    Medkit,
    Briefcase,   // +250
    MoneyBag,    // +500
    Watch,       // +150
    LetterS,
    LetterA,
    LetterW,
    SpyGlasses,  // 'i' reveals invisible platforms & secret walls
    SpeedBoots,  // 'u' boosts run speed & slight jump height
};

struct Pickup {
    PickupKind kind = PickupKind::Briefcase;
    float x = 0.0f;
    float y = 0.0f;
    bool collected = false;
    float bobOffset = 0.0f;
};

struct LockedDoor {
    KeyColor color = KeyColor::Red;
    int tx = 0;
    int ty = 0;
    bool open = false;
    float openProgress = 0.0f;
};

struct LaserBarrier {
    int tx = 0;
    int ty = 0;
    bool active = true;
};

struct Terminal {
    int tx = 0;
    int ty = 0;
    bool hacked = false;
};

struct RadarDish {
    int tx = 0;
    int ty = 0;
    int hp = 3;
    int maxHp = 3;
    bool destroyed = false;
    float flashTimer = 0.0f;
    float smokeTimer = 0.0f;
};

struct Barrel {
    int tx = 0;
    int ty = 0;
    bool intact = true;
    float fuseDelay = 0.0f; // >0 when queued by chain-reaction blast
};

struct Teleporter {
    char channel = 'P'; // 'P' or 'Q'
    int tx = 0;
    int ty = 0;
};

enum class CrumbleState : uint8_t {
    Solid = 0,
    Shaking,
    Broken
};

struct CrumbleBlock {
    int tx = 0;
    int ty = 0;
    CrumbleState state = CrumbleState::Solid;
    float timer = 0.0f;
};

struct InvisibleBlock {
    int tx = 0;
    int ty = 0;
};

enum class ExitState : uint8_t {
    Sealed = 0,
    Armed,
    Open
};

struct ExitDoor {
    int tx = 0;
    int ty = 0;
    ExitState state = ExitState::Sealed;
    float fuseTimer = 0.0f;
    float maxFuse = 1.8f;
    float sparkTimer = 0.0f;
    float blastRadius = 32.0f;
};

struct Bullet {
    float x = 0.0f;
    float y = 0.0f;
    float vx = 0.0f;
    float vy = 0.0f;
    float life = 1.0f;
    bool fromPlayer = true;
    bool alive = true;
    Color color = YELLOW;
};

struct BlastEvent {
    float x = 0.0f;
    float y = 0.0f;
    float radius = 34.0f;
    int damage = 3;
};

struct WorldEvents {
    bool playerDamaged = false;
    float damageKnockX = 0.0f;
    float shakeDuration = 0.0f;
    float shakeIntensity = 0.0f;
    std::string toast;
    float toastDuration = 0.0f;
    bool missionCleared = false;
    bool teleported = false;
    Vector2 teleportDest{0.0f, 0.0f};
    std::vector<BlastEvent> blasts;
    std::vector<SfxId> sfx;
};

class WorldObjects {
public:
    std::vector<Pickup> pickups;
    std::vector<LockedDoor> doors;
    std::vector<LaserBarrier> lasers;
    std::vector<Terminal> terminals;
    std::vector<RadarDish> radars;
    std::vector<Barrel> barrels;
    std::vector<Teleporter> teleporters;
    std::vector<CrumbleBlock> crumbles;
    std::vector<InvisibleBlock> invisibles;
    std::vector<ExitDoor> exits;
    std::vector<Bullet> bullets;
    std::vector<SparkParticle> sparks;
    std::vector<ExplosionRing> rings;
    std::vector<FloatingText> popups;

    float muzzleFlashTimer = 0.0f;
    float muzzleX = 0.0f;
    float muzzleY = 0.0f;
    int muzzleDir = 1;
    float promptCooldown = 0.0f;
    float teleportCooldown = 0.0f;

    void PopulateFromLevel(const Level& level, MissionState& mission);
    void SpawnPlayerBullet(float x, float y, int dir, const Palette& pal);
    void SpawnEnemyBullet(float x, float y, float vx, float vy, Color color);
    void SpawnSparks(float x, float y, int count, Color color, float speed = 90.0f, float grav = 160.0f);
    void SpawnExplosion(float x, float y, float radius, const Palette& pal);
    void SpawnPopup(float x, float y, const std::string& text, Color color);

    // Returns currently blocking rects (closed doors, intact crumbles, invisible blocks)
    void GetExtraSolids(std::vector<Rectangle>& outRects) const;

    WorldEvents Update(const Level& level, Rectangle playerBox, bool playerOnGround,
                       bool playerInvuln, MissionState& mission, const Palette& pal, float dt);

    void Draw(const Palette& pal, float camX, float camY, double simTime, bool hasGlasses) const;

private:
    bool RectBlockedByDoor(Rectangle r) const;
    void UnlockConnectedDoors(int startIdx, const Palette& pal);
    void DetonateBarrel(size_t idx, Rectangle playerBox, bool playerInvuln,
                        MissionState& mission, const Palette& pal, WorldEvents& ev);
    void DamageRadarsInRadius(float cx, float cy, float radius, int dmg,
                              MissionState& mission, const Palette& pal, WorldEvents& ev);
};

} // namespace saw
