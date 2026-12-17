#include "engine/audio.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <vector>

namespace saw {

namespace {

constexpr int SAMPLE_RATE = 22050;
constexpr int STREAM_CHUNK = 1024;

inline float MidiToHz(int midi) {
    if (midi <= 0) return 0.0f;
    return 440.0f * std::pow(2.0f, static_cast<float>(midi - 69) / 12.0f);
}

inline float Square(double phase, float duty = 0.5f) {
    const double frac = phase - std::floor(phase);
    return (frac < duty) ? 1.0f : -1.0f;
}

inline float Triangle(double phase) {
    const double frac = phase - std::floor(phase);
    return static_cast<float>(4.0 * std::fabs(frac - 0.5) - 1.0);
}

inline float NextNoise(uint32_t& state) {
    state = state * 1664525u + 1013904223u;
    return static_cast<float>((state >> 8) & 0xFFFFu) / 32768.0f - 1.0f;
}

Sound MakeSoundFromSamples(const std::vector<float>& samples) {
    const int n = static_cast<int>(samples.size());
    auto* pcm = static_cast<int16_t*>(RL_MALLOC(static_cast<size_t>(n) * sizeof(int16_t)));
    for (int i = 0; i < n; ++i) {
        const float clamped = std::clamp(samples[static_cast<size_t>(i)], -0.95f, 0.95f);
        pcm[i] = static_cast<int16_t>(clamped * 30000.0f);
    }
    Wave w{};
    w.frameCount = static_cast<unsigned int>(n);
    w.sampleRate = SAMPLE_RATE;
    w.sampleSize = 16;
    w.channels = 1;
    w.data = pcm;
    Sound s = LoadSoundFromWave(w);
    UnloadWave(w);
    return s;
}

// Helper: frequency sweep with optional noise mix
Sound SynthSweep(float dur, float f0, float f1, float amp, bool pcSquare,
                 float noiseMix = 0.0f, float duty = 0.5f, float decay = 1.6f) {
    const int n = std::max(1, static_cast<int>(dur * SAMPLE_RATE));
    std::vector<float> buf(static_cast<size_t>(n), 0.0f);
    double phase = 0.0;
    uint32_t rng = 0xCAFEBABEu;
    for (int i = 0; i < n; ++i) {
        const float t = static_cast<float>(i) / static_cast<float>(n);
        const float freq = f0 + (f1 - f0) * t;
        phase += static_cast<double>(std::max(20.0f, freq)) / SAMPLE_RATE;
        const float env = pcSquare ? (t < 0.92f ? 1.0f : (1.0f - t) / 0.08f)
                                   : std::pow(1.0f - t, decay);
        const float tone = pcSquare ? Square(phase, 0.5f)
                                    : (0.65f * Square(phase, duty) + 0.35f * Triangle(phase));
        const float nz = NextNoise(rng);
        buf[static_cast<size_t>(i)] = (tone * (1.0f - noiseMix) + nz * noiseMix) * env * amp;
    }
    return MakeSoundFromSamples(buf);
}

// Helper: quick sequence of notes (Hz, 0 = rest)
Sound SynthNotes(const std::vector<float>& freqs, float noteDur, float amp, bool pcSquare) {
    const int per = std::max(1, static_cast<int>(noteDur * SAMPLE_RATE));
    std::vector<float> buf(freqs.size() * static_cast<size_t>(per), 0.0f);
    double phase = 0.0;
    for (size_t ni = 0; ni < freqs.size(); ++ni) {
        const float f = freqs[ni];
        for (int i = 0; i < per; ++i) {
            const float t = static_cast<float>(i) / static_cast<float>(per);
            const float env = pcSquare ? (t < 0.85f ? 1.0f : 0.0f) : std::pow(1.0f - t, 1.1f);
            float v = 0.0f;
            if (f > 10.0f) {
                phase += static_cast<double>(f) / SAMPLE_RATE;
                v = pcSquare ? Square(phase, 0.5f)
                             : (0.55f * Square(phase, 0.25f) + 0.45f * Triangle(phase));
            }
            buf[ni * static_cast<size_t>(per) + static_cast<size_t>(i)] = v * env * amp;
        }
    }
    return MakeSoundFromSamples(buf);
}

// MIDI note sequences (16-step patterns, 0 = rest)
// Classic sneaky minor spy chromatic motif (E minor)
constexpr int kTitleBass[16]  = {40, 0, 40, 41, 42, 0, 41, 0, 40, 0, 40, 41, 42, 0, 43, 42};
constexpr int kTitleLead[16]  = {64, 0, 0, 67, 0, 0, 70, 0, 69, 0, 67, 0, 64, 0, 0, 0};

constexpr int kMapBass[16]    = {45, 0, 45, 0, 48, 0, 50, 0, 45, 0, 45, 0, 52, 0, 50, 48};
constexpr int kMapLead[16]    = {69, 0, 72, 0, 76, 0, 74, 72, 69, 0, 0, 72, 74, 0, 72, 0};

constexpr int kActBass[16]    = {40, 40, 52, 40, 43, 40, 45, 40, 46, 40, 45, 40, 43, 40, 42, 41};
constexpr int kActLead[16]    = {64, 0, 67, 71, 70, 0, 69, 0, 67, 0, 64, 0, 62, 64, 67, 0};

constexpr int kFortBass[16]   = {38, 38, 50, 38, 41, 38, 44, 38, 45, 38, 44, 38, 41, 38, 40, 39};
constexpr int kFortLead[16]   = {62, 0, 65, 68, 69, 0, 68, 65, 62, 0, 74, 0, 73, 0, 72, 0};

} // namespace

void AudioEngine::Init() {
    if (initialized) return;
    InitAudioDevice();
    if (!IsAudioDeviceReady()) return;
    initialized = true;

    BuildAllSfx();

    SetAudioStreamBufferSizeDefault(STREAM_CHUNK);
    stream = LoadAudioStream(SAMPLE_RATE, 16, 1);
    if (IsAudioStreamValid(stream)) {
        streamReady = true;
        SetAudioStreamVolume(stream, musicVolume);
        PlayAudioStream(stream);
    }
}

void AudioEngine::Shutdown() {
    if (!initialized) return;
    if (streamReady) {
        StopAudioStream(stream);
        UnloadAudioStream(stream);
        streamReady = false;
    }
    for (int i = 0; i < kSfxCount; ++i) {
        UnloadSound(modernSfx[i]);
        UnloadSound(pcSfx[i]);
    }
    CloseAudioDevice();
    initialized = false;
}

void AudioEngine::ApplySettings(bool pcSpeaker, int sfxVolPct, int musicVolPct) {
    pcSpeakerMode = pcSpeaker;
    sfxVolume = std::clamp(sfxVolPct, 0, 100) / 100.0f;
    musicVolume = std::clamp(musicVolPct, 0, 100) / 100.0f;
    if (streamReady) {
        SetAudioStreamVolume(stream, (muted || pcSpeakerMode) ? 0.0f : musicVolume * 0.55f);
    }
}

void AudioEngine::ToggleMute() {
    muted = !muted;
    if (streamReady) {
        SetAudioStreamVolume(stream, (muted || pcSpeakerMode) ? 0.0f : musicVolume * 0.55f);
    }
}

void AudioEngine::BuildAllSfx() {
    auto set = [&](SfxId id, Sound mod, Sound pc) {
        modernSfx[static_cast<int>(id)] = mod;
        pcSfx[static_cast<int>(id)] = pc;
    };

    set(SfxId::MenuMove,     SynthSweep(0.05f, 520, 660, 0.25f, false, 0.0f, 0.25f, 2.0f),
                             SynthSweep(0.03f, 600, 600, 0.20f, true));
    set(SfxId::MenuSelect,   SynthNotes({523, 784}, 0.055f, 0.30f, false),
                             SynthNotes({523, 784}, 0.045f, 0.22f, true));
    set(SfxId::MenuBack,     SynthNotes({440, 294}, 0.055f, 0.28f, false),
                             SynthNotes({440, 294}, 0.045f, 0.20f, true));

    set(SfxId::Jump,         SynthSweep(0.14f, 190, 520, 0.30f, false, 0.0f, 0.25f, 1.4f),
                             SynthSweep(0.10f, 240, 620, 0.20f, true));
    set(SfxId::Shoot,        SynthSweep(0.11f, 920, 140, 0.38f, false, 0.45f, 0.2f, 2.2f),
                             SynthSweep(0.07f, 1100, 180, 0.24f, true));
    set(SfxId::EmptyClick,   SynthSweep(0.04f, 320, 180, 0.25f, false, 0.3f, 0.5f, 3.0f),
                             SynthSweep(0.025f, 220, 160, 0.18f, true));

    set(SfxId::Pickup,       SynthNotes({659, 988}, 0.05f, 0.30f, false),
                             SynthNotes({659, 988}, 0.04f, 0.22f, true));
    set(SfxId::KeyPickup,    SynthNotes({587, 784, 1175}, 0.055f, 0.34f, false),
                             SynthNotes({587, 784, 1175}, 0.045f, 0.24f, true));
    set(SfxId::SawBonus,     SynthNotes({523, 659, 784, 1047, 784, 1047, 1319}, 0.065f, 0.38f, false),
                             SynthNotes({523, 659, 784, 1047, 1319}, 0.06f, 0.26f, true));

    set(SfxId::DoorUnlock,   SynthNotes({330, 440, 554, 659}, 0.05f, 0.32f, false),
                             SynthNotes({330, 440, 659}, 0.05f, 0.24f, true));
    set(SfxId::TerminalHack, SynthNotes({880, 660, 990, 740, 1175}, 0.045f, 0.32f, false),
                             SynthNotes({900, 600, 1000, 700, 1200}, 0.04f, 0.22f, true));
    set(SfxId::RadarHit,     SynthSweep(0.14f, 460, 120, 0.38f, false, 0.35f, 0.4f, 1.8f),
                             SynthSweep(0.09f, 500, 140, 0.25f, true));
    set(SfxId::Explosion,    SynthSweep(0.42f, 220, 38, 0.55f, false, 0.78f, 0.5f, 1.3f),
                             SynthSweep(0.28f, 380, 55, 0.28f, true, 0.35f));

    set(SfxId::Teleport,     SynthSweep(0.24f, 280, 1280, 0.32f, false, 0.1f, 0.15f, 1.2f),
                             SynthSweep(0.18f, 300, 1400, 0.24f, true));
    set(SfxId::PlayerHurt,   SynthSweep(0.22f, 320, 85, 0.42f, false, 0.25f, 0.5f, 1.5f),
                             SynthSweep(0.16f, 340, 90, 0.28f, true));
    set(SfxId::PlayerDie,    SynthNotes({392, 349, 311, 261, 196}, 0.09f, 0.38f, false),
                             SynthNotes({392, 330, 261, 196}, 0.09f, 0.26f, true));

    set(SfxId::EnemyHit,     SynthSweep(0.08f, 540, 190, 0.30f, false, 0.3f, 0.3f, 2.0f),
                             SynthSweep(0.05f, 520, 200, 0.22f, true));
    set(SfxId::EnemyDie,     SynthSweep(0.18f, 400, 75, 0.36f, false, 0.5f, 0.4f, 1.6f),
                             SynthSweep(0.12f, 420, 80, 0.24f, true));

    set(SfxId::MissionClear, SynthNotes({523, 659, 784, 0, 784, 1047}, 0.095f, 0.38f, false),
                             SynthNotes({523, 659, 784, 1047}, 0.095f, 0.26f, true));
}

void AudioEngine::PlaySfx(SfxId id) {
    if (!initialized || muted || sfxVolume <= 0.001f) return;
    const int idx = static_cast<int>(id);
    if (idx < 0 || idx >= kSfxCount) return;
    Sound& s = pcSpeakerMode ? pcSfx[idx] : modernSfx[idx];
    SetSoundVolume(s, sfxVolume);
    PlaySound(s);
}

void AudioEngine::SetTrack(MusicTrack track) {
    if (currentTrack == track) return;
    currentTrack = track;
    songTime = 0.0;
}

void AudioEngine::FillMusicBuffer(int16_t* buf, int numSamples) {
    if (currentTrack == MusicTrack::None || pcSpeakerMode || muted || musicVolume <= 0.001f) {
        std::fill(buf, buf + numSamples, static_cast<int16_t>(0));
        return;
    }

    const int* bass = kTitleBass;
    const int* lead = kTitleLead;
    double stepDur = 0.22; // ~136 BPM eighth notes
    switch (currentTrack) {
        case MusicTrack::Title:     bass = kTitleBass; lead = kTitleLead; stepDur = 0.24; break;
        case MusicTrack::Overworld: bass = kMapBass;   lead = kMapLead;   stepDur = 0.20; break;
        case MusicTrack::Action:    bass = kActBass;   lead = kActLead;   stepDur = 0.145; break;
        case MusicTrack::Fortress:  bass = kFortBass;  lead = kFortLead;  stepDur = 0.13; break;
        default: break;
    }

    for (int i = 0; i < numSamples; ++i) {
        const double stepPos = songTime / stepDur;
        const int step = static_cast<int>(stepPos) % 16;
        const int bar = (static_cast<int>(stepPos) / 16) % 4;
        const float frac = static_cast<float>(stepPos - std::floor(stepPos));

        // Subtle transpose on bar 3 for musical movement
        const int transpose = (bar == 3) ? 2 : 0;

        float mix = 0.0f;

        // Bass voice (punchy triangle)
        const int bMidi = bass[step];
        if (bMidi > 0) {
            bassPhase += static_cast<double>(MidiToHz(bMidi + transpose)) / SAMPLE_RATE;
            const float env = std::pow(1.0f - frac, 1.4f);
            mix += Triangle(bassPhase) * env * 0.28f;
        }

        // Lead voice (sleek 25% pulse wave)
        const int lMidi = lead[step];
        if (lMidi > 0) {
            leadPhase += static_cast<double>(MidiToHz(lMidi + transpose)) / SAMPLE_RATE;
            const float env = std::pow(1.0f - frac, 1.1f);
            mix += Square(leadPhase, 0.25f) * env * 0.14f;
        }

        // Soft hi-hat pulse on action/fortress tracks
        if ((currentTrack == MusicTrack::Action || currentTrack == MusicTrack::Fortress) &&
            (step % 2 == 1) && frac < 0.18f) {
            mix += NextNoise(noiseState) * (1.0f - frac / 0.18f) * 0.06f;
        }

        // Keep unused arpPhase quiet for future expansion
        (void)arpPhase;

        buf[i] = static_cast<int16_t>(std::clamp(mix, -0.9f, 0.9f) * 26000.0f);
        songTime += 1.0 / SAMPLE_RATE;
    }
}

void AudioEngine::UpdateMusic() {
    if (!initialized || !streamReady) return;
    if (IsAudioStreamProcessed(stream)) {
        int16_t buf[STREAM_CHUNK];
        FillMusicBuffer(buf, STREAM_CHUNK);
        UpdateAudioStream(stream, buf, STREAM_CHUNK);
    }
}

} // namespace saw
