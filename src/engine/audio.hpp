#pragma once

#include "raylib.h"

#include <cstdint>

namespace saw {

enum class SfxId : uint8_t {
    MenuMove = 0,
    MenuSelect,
    MenuBack,
    Jump,
    Shoot,
    EmptyClick,
    Pickup,
    KeyPickup,
    SawBonus,
    DoorUnlock,
    TerminalHack,
    RadarHit,
    Explosion,
    Teleport,
    PlayerHurt,
    PlayerDie,
    EnemyHit,
    EnemyDie,
    MissionClear,
    Count
};

enum class MusicTrack : uint8_t {
    None = 0,
    Title,
    Overworld,
    Action,
    Fortress
};

class AudioEngine {
public:
    bool initialized = false;
    bool pcSpeakerMode = false;
    bool muted = false;
    float sfxVolume = 0.8f;
    float musicVolume = 0.65f;

    void Init();
    void Shutdown();

    void ApplySettings(bool pcSpeaker, int sfxVolPct, int musicVolPct);
    void ToggleMute();

    void PlaySfx(SfxId id);
    void SetTrack(MusicTrack track);
    void UpdateMusic(); // Call once per frame to feed the procedural synth stream

private:
    static constexpr int kSfxCount = static_cast<int>(SfxId::Count);
    Sound modernSfx[kSfxCount]{};
    Sound pcSfx[kSfxCount]{};

    AudioStream stream{};
    bool streamReady = false;
    MusicTrack currentTrack = MusicTrack::None;
    double songTime = 0.0;
    double bassPhase = 0.0;
    double leadPhase = 0.0;
    double arpPhase = 0.0;
    uint32_t noiseState = 0x12345678u;

    void BuildAllSfx();
    void FillMusicBuffer(int16_t* buf, int numSamples);
};

} // namespace saw
