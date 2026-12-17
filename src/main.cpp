#include "raylib.h"
#include "engine/audio.hpp"
#include "engine/config.hpp"
#include "engine/palette.hpp"
#include "entities/enemies.hpp"
#include "entities/player.hpp"
#include "entities/world_objects.hpp"
#include "game/episode_data.hpp"
#include "game/overworld.hpp"
#include "systems/mission.hpp"
#include "systems/save.hpp"
#include "world/camera.hpp"
#include "world/level.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

namespace {

enum class GameScreen {
    Title,
    SaveSlots,
    NewGame,
    Briefing,
    Overworld,
    Playing,
    EpisodeVictory,
    Settings,
    HighScores
};

const char* DiffShort(saw::Difficulty d) {
    switch (d) {
        case saw::Difficulty::Easy: return "EASY";
        case saw::Difficulty::Hard: return "HARD";
        default: return "NORMAL";
    }
}

const char* DiffLong(saw::Difficulty d) {
    switch (d) {
        case saw::Difficulty::Easy: return "EASY (4 HP)";
        case saw::Difficulty::Hard: return "HARD (2 HP)";
        default: return "NORMAL (3 HP)";
    }
}

bool MenuUp() {
    return IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W) ||
           (IsGamepadAvailable(0) && IsGamepadButtonPressed(0, GAMEPAD_BUTTON_LEFT_FACE_UP));
}
bool MenuDown() {
    return IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S) ||
           (IsGamepadAvailable(0) && IsGamepadButtonPressed(0, GAMEPAD_BUTTON_LEFT_FACE_DOWN));
}
bool MenuLeft() {
    return IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A) ||
           (IsGamepadAvailable(0) && IsGamepadButtonPressed(0, GAMEPAD_BUTTON_LEFT_FACE_LEFT));
}
bool MenuRight() {
    return IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D) ||
           (IsGamepadAvailable(0) && IsGamepadButtonPressed(0, GAMEPAD_BUTTON_LEFT_FACE_RIGHT));
}
bool MenuConfirm() {
    return IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE) ||
           (IsGamepadAvailable(0) && (IsGamepadButtonPressed(0, GAMEPAD_BUTTON_RIGHT_FACE_DOWN) ||
                                      IsGamepadButtonPressed(0, GAMEPAD_BUTTON_MIDDLE_RIGHT)));
}
bool MenuBack() {
    return IsKeyPressed(KEY_ESCAPE) ||
           (IsGamepadAvailable(0) && IsGamepadButtonPressed(0, GAMEPAD_BUTTON_RIGHT_FACE_RIGHT));
}

void DrawRadarBackdrop(const saw::Palette& pal, double simTime) {
    ClearBackground(pal.bgDeep);
    const int scroll = static_cast<int>(simTime * 10.0) % 16;
    for (int x = -16 + scroll; x < saw::VIRTUAL_W; x += 16) DrawLine(x, 0, x, saw::VIRTUAL_H, pal.gridLine);
    for (int y = -16 + scroll; y < saw::VIRTUAL_H; y += 16) DrawLine(0, y, saw::VIRTUAL_W, y, pal.gridLine);

    const int rx = saw::VIRTUAL_W / 2;
    const int ry = 132;
    DrawCircle(rx, ry, 92.0f, ColorAlpha(pal.bgMid, 0.72f));
    DrawCircleLines(rx, ry, 92.0f, pal.radarRing);
    DrawCircleLines(rx, ry, 62.0f, pal.radarRing);
    DrawCircleLines(rx, ry, 32.0f, pal.radarRing);
    DrawLine(rx - 96, ry, rx + 96, ry, ColorAlpha(pal.radarRing, 0.55f));
    DrawLine(rx, ry - 96, rx, ry + 96, ColorAlpha(pal.radarRing, 0.55f));

    const float angle = static_cast<float>(simTime * 1.4);
    for (int i = 0; i < 16; ++i) {
        float a = angle - i * 0.035f;
        float alpha = (1.0f - static_cast<float>(i) / 16.0f) * 0.30f;
        DrawLine(rx, ry,
                 rx + static_cast<int>(std::cos(a) * 90.0f),
                 ry + static_cast<int>(std::sin(a) * 90.0f),
                 ColorAlpha(pal.radarGlow, alpha));
    }
}

void DrawSunilaBadge(int cx, int cy, int px, const saw::Palette& pal, double time) {
    static const char* sprite[14] = {
        "....HHHH....",
        "...HHHHHH...",
        "..HHSSSSHH..",
        "..HSCSCSHH..",
        "..HSSSSSSH..",
        "..HH.SS.HH..",
        "...TTTTTT...",
        "..TTTTTTTT..",
        "..T.TTTT.TT.",
        "..T.GGGG.T..",
        "....TTTT....",
        "...TT..TT...",
        "...TT..TT...",
        "..HH....HH..",
    };

    const int bob = static_cast<int>(std::round(std::sin(time * 3.2) * 1.0));
    const int ox = cx - (12 * px) / 2;
    const int oy = cy - (14 * px) / 2 + bob;
    for (int y = 0; y < 14; ++y) {
        for (int x = 0; x < 12; ++x) {
            Color c = BLANK;
            switch (sprite[y][x]) {
                case 'H': c = pal.heroHair; break;
                case 'S': c = pal.heroSkin; break;
                case 'C': c = pal.accentCyan; break;
                case 'T': c = pal.heroSuit; break;
                case 'G': c = pal.heroTrim; break;
                default: break;
            }
            if (c.a > 0) DrawRectangle(ox + x * px, oy + y * px, px, px, c);
        }
    }
}

void DrawBlockSAW(int centerX, int topY, int px, const saw::Palette& pal) {
    static const char* letters[5] = {
        ".XXXX.  ..XX..  X...X",
        "X.....  .X..X.  X...X",
        ".XXX..  XXXXXX  X.X.X",
        "....X.  X....X  XX.XX",
        "XXXX..  X....X  X...X",
    };

    const int startX = centerX - (21 * px) / 2;
    for (int y = 0; y < 5; ++y) {
        for (int x = 0; x < 21; ++x) {
            if (letters[y][x] == 'X') {
                DrawRectangle(startX + x * px + 2, topY + y * px + 2, px, px, pal.bgDeep);
                Color c = (y < 2) ? pal.accentGold : (y < 4 ? pal.accentCrimson : pal.accentGold);
                DrawRectangle(startX + x * px, topY + y * px, px, px, c);
                DrawRectangle(startX + x * px, topY + y * px, px, 1, ColorAlpha(WHITE, 0.25f));
            }
        }
    }
}

void DrawCenteredPanel(int w, int h, Color border, const saw::Palette& pal, int& outX, int& outY) {
    outX = (saw::VIRTUAL_W - w) / 2;
    outY = (saw::VIRTUAL_H - h) / 2;
    DrawRectangle(outX, outY, w, h, pal.panelBg);
    DrawRectangleLines(outX, outY, w, h, border);
    DrawRectangleLines(outX + 2, outY + 2, w - 4, h - 4, ColorAlpha(border, 0.4f));
}

void DrawParallaxBackground(const saw::Palette& pal, float camX, float camY, double simTime) {
    ClearBackground(pal.bgDeep);
    const int gx = -static_cast<int>(std::floor(camX * 0.35f)) % 32;
    const int gy = -static_cast<int>(std::floor(camY * 0.35f)) % 32;
    for (int x = gx - 32; x < saw::VIRTUAL_W + 32; x += 32) DrawLine(x, 0, x, saw::VIRTUAL_H, ColorAlpha(pal.gridLine, 0.50f));
    for (int y = gy - 32; y < saw::VIRTUAL_H + 32; y += 32) DrawLine(0, y, saw::VIRTUAL_W, y, ColorAlpha(pal.gridLine, 0.50f));

    // Distant bunker silhouette pillars with blinking security beacons
    const int px = -static_cast<int>(std::floor(camX * 0.2f)) % 96;
    const bool blink = (static_cast<int>(simTime * 2.2) % 2 == 0);
    for (int x = px - 96; x < saw::VIRTUAL_W + 96; x += 96) {
        DrawRectangle(x + 20, 0, 14, saw::VIRTUAL_H, ColorAlpha(pal.bgMid, 0.58f));
        DrawRectangle(x + 24, 0, 2, saw::VIRTUAL_H, ColorAlpha(pal.gridLine, 0.35f));
        DrawRectangle(x + 26, 46, 2, 2, ColorAlpha(pal.accentCrimson, blink ? 0.65f : 0.18f));
    }

    // Subtle drifting ambient dust motes
    for (int i = 0; i < 18; ++i) {
        const int mx = static_cast<int>(i * 67 + simTime * (6 + (i % 5)) - camX * 0.12f) % saw::VIRTUAL_W;
        const int my = static_cast<int>(i * 43 + std::sin(simTime * 0.8 + i) * 10.0) % saw::VIRTUAL_H;
        const int wx = (mx < 0) ? (mx + saw::VIRTUAL_W) : mx;
        const int wy = (my < 0) ? (my + saw::VIRTUAL_H) : my;
        DrawPixel(wx, wy, ColorAlpha(pal.textMuted, 0.28f));
    }
}

void DrawPlayingHUD(const saw::Level& level, const saw::Player& player,
                    const saw::MissionState& mission, const saw::SaveSlot& slot,
                    const saw::Palette& pal, bool showDebug) {
    constexpr int hudH = 20;
    constexpr int fs = 10;
    DrawRectangle(0, 0, saw::VIRTUAL_W, hudH, pal.panelBg);
    DrawLine(0, hudH, saw::VIRTUAL_W, hudH, pal.panelBorder);

    int cx = 6;
    for (int i = 0; i < mission.maxHp; ++i) {
        Color c = mission.godMode ? pal.accentGold
                : (i < mission.hp ? pal.accentCrimson : pal.wallDark);
        DrawRectangle(cx, 5, 8, 9, c);
        DrawRectangleLines(cx, 5, 8, 9, pal.bgDeep);
        if (i < mission.hp || mission.godMode) DrawRectangle(cx + 1, 6, 3, 2, ColorAlpha(WHITE, 0.45f));
        cx += 10;
    }
    cx += 5;

    char ammoBuf[24];
    std::snprintf(ammoBuf, sizeof(ammoBuf), "AM:%02d", mission.ammo);
    DrawText(ammoBuf, cx, 5, fs, mission.ammo > 0 ? pal.accentGold : pal.accentCrimson);
    cx += MeasureText(ammoBuf, fs) + 8;

    if (slot.classicLives) {
        char lifeBuf[16];
        std::snprintf(lifeBuf, sizeof(lifeBuf), "x%d", slot.lives);
        DrawText(lifeBuf, cx, 5, fs, pal.textPrimary);
        cx += MeasureText(lifeBuf, fs) + 6;
    }

    auto drawBadge = [&](const char* label, bool active, Color activeCol) {
        const int w = MeasureText(label, fs) + 6;
        DrawRectangle(cx, 4, w, 12, active ? ColorAlpha(activeCol, 0.25f) : ColorAlpha(BLACK, 0.4f));
        DrawRectangleLines(cx, 4, w, 12, active ? activeCol : pal.wallDark);
        DrawText(label, cx + 3, 5, fs, active ? activeCol : pal.wallBase);
        cx += w + 4;
    };
    drawBadge("RAD", mission.radarDestroyed, pal.radarGlow);
    drawBadge("DSK", mission.floppyDisks > 0, pal.accentCyan);
    drawBadge("TNT", mission.hasDynamite, pal.accentCrimson);
    if (mission.hasGlasses) drawBadge("VIS", true, pal.accentCyan);
    if (mission.hasBoots) drawBadge("BTS", true, pal.accentGold);
    cx += 2;

    for (int k = 0; k < 4; ++k) {
        if (mission.keys[k] <= 0) continue;
        const auto kc = static_cast<saw::KeyColor>(k);
        const Color col = saw::GetKeyTint(kc, pal);
        DrawRectangle(cx, 5, 11, 10, col);
        saw::DrawKeySymbol(cx + 5, 10, kc, pal.bgDeep);
        cx += 13;
    }

    char scoreBuf[32];
    std::snprintf(scoreBuf, sizeof(scoreBuf), "%06d", mission.score);
    const int scoreX = saw::VIRTUAL_W - MeasureText(scoreBuf, fs) - 6;
    DrawText(scoreBuf, scoreX, 5, fs, pal.textPrimary);

    const char letters[3] = {'S', 'A', 'W'};
    const bool got[3] = {mission.gotS, mission.gotA, mission.gotW};
    int lx = scoreX - 44;
    for (int i = 0; i < 3; ++i) {
        Color col = got[i] ? (mission.sawBonusAwarded ? pal.radarGlow : pal.accentGold) : pal.wallDark;
        DrawRectangle(lx, 4, 11, 12, got[i] ? ColorAlpha(col, 0.25f) : ColorAlpha(BLACK, 0.4f));
        DrawRectangleLines(lx, 4, 11, 12, col);
        char s[2] = {letters[i], '\0'};
        DrawText(s, lx + 3, 5, fs, col);
        lx += 13;
    }

    if (showDebug) {
        DrawRectangle(6, 26, 290, 82, ColorAlpha(BLACK, 0.82f));
        DrawRectangleLines(6, 26, 290, 82, pal.accentCyan);
        char l0[80], l1[64], l2[64];
        std::snprintf(l0, sizeof(l0), "EP%d-L%d: %s  FPS:%d",
                      level.episode, level.number, level.name.c_str(), GetFPS());
        std::snprintf(l1, sizeof(l1), "POS: %.0f,%.0f  VEL: %.0f,%.0f  GND:%d",
                      player.x, player.y, player.vx, player.vy, player.onGround ? 1 : 0);
        std::snprintf(l2, sizeof(l2), "LOOT:%d/%d  FOES:%d/%d  %.1fs",
                      mission.lootCollected, mission.lootTotal,
                      mission.enemiesDefeated, mission.enemiesTotal,
                      mission.elapsedSeconds);
        DrawText(l0, 12, 31, fs, pal.accentGold);
        DrawText(l1, 12, 45, fs, pal.textPrimary);
        DrawText(l2, 12, 59, fs, pal.radarGlow);
        DrawText("Shoot: X/Shift/Alt  Drop: Down+Space", 12, 74, fs, pal.textMuted);
        DrawText("[R] Retry  [F5] Reload  [ESC] Pause", 12, 88, fs, pal.textMuted);
    }
}

void DrawToast(const std::string& text, float timer, const saw::Palette& pal) {
    if (timer <= 0.0f || text.empty()) return;
    const int tw = MeasureText(text.c_str(), 10);
    const int tx = (saw::VIRTUAL_W - tw) / 2;
    DrawRectangle(tx - 8, 26, tw + 16, 18, pal.panelBg);
    DrawRectangleLines(tx - 8, 26, tw + 16, 18, pal.accentGold);
    DrawText(text.c_str(), tx, 30, 10, pal.accentGold);
}

void DrawEndOverlay(const saw::Level& level, const saw::MissionState& mission,
                    const saw::SaveSlot& slot, const saw::Palette& pal) {
    DrawRectangle(0, 0, saw::VIRTUAL_W, saw::VIRTUAL_H, ColorAlpha(BLACK, 0.62f));
    const bool gameOver = mission.missionFailed && slot.classicLives && slot.lives <= 0;
    const int bw = 286;
    const int bh = mission.missionComplete ? 154 : 104;
    int bx = 0, by = 0;
    const Color border = mission.missionComplete ? pal.radarGlow : pal.accentCrimson;
    DrawCenteredPanel(bw, bh, border, pal, bx, by);

    const char* heading = mission.missionComplete ? "MISSION COMPLETE!"
                        : (gameOver ? "GAME OVER" : "MISSION FAILED");
    DrawText(heading, bx + (bw - MeasureText(heading, 16)) / 2, by + 14, 16, border);

    if (mission.missionComplete) {
        const int secs = static_cast<int>(mission.elapsedSeconds);
        const bool beatPar = secs <= level.parTimeSeconds;
        char b1[64], b2[64], b3[64], b4[64];
        std::snprintf(b1, sizeof(b1), "SCORE: %06d   (TOTAL: %06d)", mission.score, slot.totalScore);
        std::snprintf(b2, sizeof(b2), "TIME:  %d:%02d  (PAR %d:%02d)%s",
                      secs / 60, secs % 60, level.parTimeSeconds / 60, level.parTimeSeconds % 60,
                      beatPar ? " *" : "");
        std::snprintf(b3, sizeof(b3), "LOOT:  %d / %d    FOES: %d / %d",
                      mission.lootCollected, mission.lootTotal,
                      mission.enemiesDefeated, mission.enemiesTotal);
        std::snprintf(b4, sizeof(b4), "S-A-W: %s",
                      mission.sawBonusAwarded ? "PERFECT ORDER! (+10,000)"
                      : (mission.gotS && mission.gotA && mission.gotW ? "FOUND (OUT OF ORDER)" : "INCOMPLETE"));

        DrawText(b1, bx + 22, by + 44, 10, pal.accentGold);
        DrawText(b2, bx + 22, by + 60, 10, beatPar ? pal.radarGlow : pal.textPrimary);
        DrawText(b3, bx + 22, by + 76, 10, pal.textPrimary);
        DrawText(b4, bx + 22, by + 92, 10, mission.sawBonusAwarded ? pal.accentGold : pal.textMuted);

        const char* saved = "PROGRESS AUTO-SAVED!";
        DrawText(saved, bx + (bw - MeasureText(saved, 10)) / 2, by + 112, 10, pal.radarGlow);
        const char* hint = "[ENTER] Island Map    [R] Replay";
        DrawText(hint, bx + (bw - MeasureText(hint, 10)) / 2, by + 130, 10, pal.accentCyan);
    } else if (gameOver) {
        const char* sub = "Out of lives! Progress saved on Island Map.";
        DrawText(sub, bx + (bw - MeasureText(sub, 10)) / 2, by + 46, 10, pal.textMuted);
        const char* hint = "[ENTER] Continue (3 Lives)   [ESC] Title";
        DrawText(hint, bx + (bw - MeasureText(hint, 10)) / 2, by + 74, 10, pal.accentGold);
    } else {
        char sub[64];
        if (slot.classicLives) std::snprintf(sub, sizeof(sub), "Lives remaining: %d", slot.lives);
        else std::snprintf(sub, sizeof(sub), "Agent Sunila was spotted! Unlimited retries.");
        DrawText(sub, bx + (bw - MeasureText(sub, 10)) / 2, by + 46, 10, pal.textMuted);
        const char* hint = "[ENTER / R] Retry    [ESC] Island Map";
        DrawText(hint, bx + (bw - MeasureText(hint, 10)) / 2, by + 74, 10, pal.accentGold);
    }
}

} // namespace

int main() {
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_VSYNC_HINT);
    InitWindow(saw::DEFAULT_WINDOW_W, saw::DEFAULT_WINDOW_H, saw::GAME_TITLE);
    SetWindowMinSize(saw::VIRTUAL_W, saw::VIRTUAL_H);
    SetExitKey(KEY_NULL);
    SetTargetFPS(60);

    RenderTexture2D canvas = LoadRenderTexture(saw::VIRTUAL_W, saw::VIRTUAL_H);
    SetTextureFilter(canvas.texture, TEXTURE_FILTER_POINT);

    saw::GameSettings settings;
    saw::LoadSettings(settings);

    saw::AudioEngine audio;
    audio.Init();
    audio.ApplySettings(settings.pcSpeakerAudio, settings.sfxVolume, settings.musicVolume);
    audio.SetTrack(saw::MusicTrack::Title);

    std::array<saw::SaveSlot, saw::NUM_SAVE_SLOTS> slots;
    auto reloadSlots = [&]() {
        for (int i = 0; i < saw::NUM_SAVE_SLOTS; ++i) saw::LoadSaveSlot(i, slots[static_cast<size_t>(i)]);
    };
    reloadSlots();

    int activeSlotIdx = 0;
    auto activeSlot = [&]() -> saw::SaveSlot& { return slots[static_cast<size_t>(activeSlotIdx)]; };

    std::vector<saw::HighScoreEntry> highScores = saw::LoadHighScores();

    GameScreen screen = GameScreen::Title;
    GameScreen settingsReturnScreen = GameScreen::Title;
    bool paused = false;
    bool showDebug = false;

    int titleCursor = 0;
    int slotCursor = 0;
    int newGameCursor = 0;
    int newEpisode = 1;
    saw::Difficulty newDiff = saw::Difficulty::Normal;
    bool newClassicLives = settings.classicLives;
    int settingsCursor = 0;
    int pauseCursor = 0;
    int activeMissionNum = 1;

    saw::Overworld overworld;
    saw::Level level;
    saw::Player player;
    saw::GameCamera camera;
    saw::MissionState mission;
    saw::WorldObjects world;
    saw::EnemyManager enemies;
    std::vector<Rectangle> extraSolids;

    std::string toastText;
    float toastTimer = 0.0f;
    auto setToast = [&](const std::string& msg, float dur = 1.8f) {
        toastText = msg;
        toastTimer = dur;
    };

    auto startMission = [&](int ep, int missionNum) -> bool {
        const auto& def = saw::GetEpisodeDef(ep);
        const auto& node = def.nodes[static_cast<size_t>(std::clamp(missionNum - 1, 0, 15))];
        std::string err;
        if (!saw::LoadLevel(node.filePath, level, err)) {
            setToast("FAILED TO LOAD MISSION", 2.0f);
            return false;
        }
        activeMissionNum = missionNum;
        const bool keepGod = mission.godMode;
        const int startAmmo = std::max(12, activeSlot().ammo);
        mission.Reset(activeSlot().difficulty, startAmmo);
        mission.godMode = keepGod;
        world.PopulateFromLevel(level, mission);
        enemies.PopulateFromLevel(level, mission);
        if (enemies.GetActiveBoss() != nullptr && world.radars.empty()) {
            mission.radarDestroyed = false; // Boss Core must be destroyed before exiting!
        }
        player.Spawn(level.playerSpawn);
        camera.SnapTo(player.GetCenter(), level);
        paused = false;
        setToast("MISSION " + std::to_string(missionNum) + ": " + level.name, 2.2f);
        return true;
    };

    auto recordMissionClear = [&]() {
        auto& s = activeSlot();
        auto& rec = s.records[s.currentEpisode - 1][activeMissionNum - 1];
        rec.cleared = true;
        if (mission.score > rec.bestScore) rec.bestScore = mission.score;
        const int secs = static_cast<int>(mission.elapsedSeconds);
        if (rec.bestTimeSec == 0 || secs < rec.bestTimeSec) rec.bestTimeSec = secs;
        if (mission.sawBonusAwarded) rec.sawBonus = true;
        if (mission.lootTotal > 0 && mission.lootCollected >= mission.lootTotal) rec.allLoot = true;
        s.ammo = std::max(12, mission.ammo);
        s.RecomputeTotalScore();
        saw::WriteSaveSlot(s);
        saw::RecordHighScore("SUNILA", s.totalScore, s.CountClearedTotal());
        highScores = saw::LoadHighScores();
    };

    double accumulator = 0.0;
    double simTime = 0.0;
    float hitstopTimer = 0.0f;
    float flashTimer = 0.0f;
    Color flashColor = WHITE;
    bool running = true;
    bool pendingJumpPressed = false;
    bool pendingJumpReleased = false;
    bool pendingShootPressed = false;

    auto triggerFlash = [&](Color c, float dur) {
        flashColor = c;
        flashTimer = std::max(flashTimer, dur);
    };

    while (running && !WindowShouldClose()) {
        const bool cmdHeld = IsKeyDown(KEY_LEFT_SUPER) || IsKeyDown(KEY_RIGHT_SUPER);
        const bool altHeld = IsKeyDown(KEY_LEFT_ALT) || IsKeyDown(KEY_RIGHT_ALT);

        if ((cmdHeld && IsKeyPressed(KEY_Q)) || (altHeld && IsKeyPressed(KEY_F4))) break;
        if (IsKeyPressed(KEY_F11) || (cmdHeld && IsKeyPressed(KEY_F)) || (altHeld && IsKeyPressed(KEY_ENTER))) {
            ToggleFullscreen();
        }
        if (IsKeyPressed(KEY_P)) {
            settings.palette = (settings.palette == saw::PaletteMode::Enhanced)
                                   ? saw::PaletteMode::ClassicEGA
                                   : saw::PaletteMode::Enhanced;
            saw::SaveSettings(settings);
        }
        if (IsKeyPressed(KEY_C)) { settings.crtEnabled = !settings.crtEnabled; saw::SaveSettings(settings); }
        if (IsKeyPressed(KEY_I)) { settings.integerScaling = !settings.integerScaling; saw::SaveSettings(settings); }
        if (IsKeyPressed(KEY_M) && screen != GameScreen::NewGame) {
            audio.ToggleMute();
            setToast(audio.muted ? "AUDIO MUTED" : "AUDIO ON", 1.0f);
        }
        if (IsKeyPressed(KEY_F1)) showDebug = !showDebug;

        saw::PlayerInput input = saw::PollPlayerInput();
        if (input.jumpPressed) pendingJumpPressed = true;
        if (input.jumpReleased) pendingJumpReleased = true;
        if (input.shootPressed) pendingShootPressed = true;

        const float frameDt = std::min(static_cast<float>(saw::MAX_FRAME_DT), GetFrameTime());
        simTime += frameDt;
        if (toastTimer > 0.0f) toastTimer = std::max(0.0f, toastTimer - frameDt);
        if (flashTimer > 0.0f) flashTimer = std::max(0.0f, flashTimer - frameDt);

        // Keep background music track synced to current screen
        if (screen == GameScreen::Title || screen == GameScreen::SaveSlots ||
            screen == GameScreen::NewGame || screen == GameScreen::HighScores ||
            screen == GameScreen::Briefing) {
            audio.SetTrack(saw::MusicTrack::Title);
        } else if (screen == GameScreen::Overworld) {
            audio.SetTrack(paused ? saw::MusicTrack::None : saw::MusicTrack::Overworld);
        } else if (screen == GameScreen::Playing) {
            if (paused || mission.missionComplete || mission.missionFailed) {
                audio.SetTrack(saw::MusicTrack::None);
            } else {
                audio.SetTrack(activeMissionNum == 16 ? saw::MusicTrack::Fortress : saw::MusicTrack::Action);
            }
        }
        audio.UpdateMusic();

        // --- Screen & Menu Updates ---
        if (screen != GameScreen::Playing && screen != GameScreen::Overworld) {
            if (MenuUp() || MenuDown()) audio.PlaySfx(saw::SfxId::MenuMove);
            if (MenuConfirm()) audio.PlaySfx(saw::SfxId::MenuSelect);
            if (MenuBack()) audio.PlaySfx(saw::SfxId::MenuBack);
        }
        if (screen == GameScreen::Title) {
            constexpr int nItems = 4;
            if (MenuUp()) titleCursor = (titleCursor + nItems - 1) % nItems;
            if (MenuDown()) titleCursor = (titleCursor + 1) % nItems;
            if (MenuBack()) break;
            if (MenuConfirm()) {
                if (titleCursor == 0) { reloadSlots(); screen = GameScreen::SaveSlots; }
                else if (titleCursor == 1) { settingsReturnScreen = GameScreen::Title; settingsCursor = 0; screen = GameScreen::Settings; }
                else if (titleCursor == 2) { highScores = saw::LoadHighScores(); screen = GameScreen::HighScores; }
                else if (titleCursor == 3) break;
            }
        } else if (screen == GameScreen::SaveSlots) {
            if (MenuUp()) slotCursor = (slotCursor + saw::NUM_SAVE_SLOTS - 1) % saw::NUM_SAVE_SLOTS;
            if (MenuDown()) slotCursor = (slotCursor + 1) % saw::NUM_SAVE_SLOTS;
            if (MenuBack()) screen = GameScreen::Title;
            if (IsKeyPressed(KEY_BACKSPACE) || IsKeyPressed(KEY_DELETE)) {
                saw::DeleteSaveSlot(slotCursor);
                reloadSlots();
                setToast("SLOT " + std::to_string(slotCursor + 1) + " ERASED", 1.2f);
            }
            if (MenuConfirm()) {
                activeSlotIdx = slotCursor;
                if (activeSlot().used) {
                    activeSlot().classicLives = settings.classicLives;
                    overworld.Enter(activeSlot().currentEpisode, 1);
                    screen = GameScreen::Overworld;
                    paused = false;
                } else {
                    newEpisode = 1;
                    newDiff = saw::Difficulty::Normal;
                    newClassicLives = settings.classicLives;
                    newGameCursor = 0;
                    screen = GameScreen::NewGame;
                }
            }
        } else if (screen == GameScreen::NewGame) {
            constexpr int nRows = 4;
            if (MenuUp()) newGameCursor = (newGameCursor + nRows - 1) % nRows;
            if (MenuDown()) newGameCursor = (newGameCursor + 1) % nRows;
            if (MenuBack()) screen = GameScreen::SaveSlots;
            if (newGameCursor == 0) {
                if (MenuLeft()) newEpisode = (newEpisode + 1) % 3 + 1;
                if (MenuRight()) newEpisode = (newEpisode % 3) + 1;
            } else if (newGameCursor == 1) {
                if (MenuLeft()) newDiff = static_cast<saw::Difficulty>((static_cast<int>(newDiff) + 2) % 3);
                if (MenuRight()) newDiff = static_cast<saw::Difficulty>((static_cast<int>(newDiff) + 1) % 3);
            } else if (newGameCursor == 2) {
                if (MenuLeft() || MenuRight() || MenuConfirm()) {
                    newClassicLives = !newClassicLives;
                }
            } else if (newGameCursor == 3 && MenuConfirm()) {
                if (!saw::GetEpisodeDef(newEpisode).available) {
                    setToast("EPISODE " + std::to_string(newEpisode) + " COMING IN PHASE 6!", 1.8f);
                } else {
                    activeSlot().InitNew(activeSlotIdx, newEpisode, newDiff, newClassicLives);
                    settings.classicLives = newClassicLives;
                    saw::SaveSettings(settings);
                    saw::WriteSaveSlot(activeSlot());
                    screen = GameScreen::Briefing;
                }
            }
        } else if (screen == GameScreen::Briefing) {
            if (MenuConfirm() || MenuBack()) {
                activeSlot().seenBriefing[activeSlot().currentEpisode - 1] = true;
                saw::WriteSaveSlot(activeSlot());
                overworld.Enter(activeSlot().currentEpisode, 1);
                screen = GameScreen::Overworld;
                paused = false;
            }
        } else if (screen == GameScreen::HighScores) {
            if (MenuBack() || MenuConfirm()) screen = GameScreen::Title;
        } else if (screen == GameScreen::Settings) {
            constexpr int nRows = 9;
            if (MenuUp()) settingsCursor = (settingsCursor + nRows - 1) % nRows;
            if (MenuDown()) settingsCursor = (settingsCursor + 1) % nRows;
            const bool toggle = MenuLeft() || MenuRight() || MenuConfirm();
            if (settingsCursor == 0 && toggle) {
                settings.palette = (settings.palette == saw::PaletteMode::Enhanced)
                                       ? saw::PaletteMode::ClassicEGA : saw::PaletteMode::Enhanced;
            } else if (settingsCursor == 1 && toggle) {
                settings.crtEnabled = !settings.crtEnabled;
            } else if (settingsCursor == 2 && toggle) {
                settings.integerScaling = !settings.integerScaling;
            } else if (settingsCursor == 3 && toggle) {
                settings.classicLives = !settings.classicLives;
                if (activeSlot().used) {
                    activeSlot().classicLives = settings.classicLives;
                    saw::WriteSaveSlot(activeSlot());
                }
            } else if (settingsCursor == 4 && toggle) {
                settings.pcSpeakerAudio = !settings.pcSpeakerAudio;
                audio.ApplySettings(settings.pcSpeakerAudio, settings.sfxVolume, settings.musicVolume);
                audio.PlaySfx(saw::SfxId::Pickup);
            } else if (settingsCursor == 5 && (MenuLeft() || MenuRight())) {
                settings.sfxVolume = std::clamp(settings.sfxVolume + (MenuRight() ? 10 : -10), 0, 100);
                audio.ApplySettings(settings.pcSpeakerAudio, settings.sfxVolume, settings.musicVolume);
                audio.PlaySfx(saw::SfxId::Pickup);
            } else if (settingsCursor == 6 && (MenuLeft() || MenuRight())) {
                settings.musicVolume = std::clamp(settings.musicVolume + (MenuRight() ? 10 : -10), 0, 100);
                audio.ApplySettings(settings.pcSpeakerAudio, settings.sfxVolume, settings.musicVolume);
            } else if (settingsCursor == 7 && toggle) {
                settings.screenShake = !settings.screenShake;
            } else if ((settingsCursor == 8 && MenuConfirm()) || MenuBack()) {
                saw::SaveSettings(settings);
                audio.ApplySettings(settings.pcSpeakerAudio, settings.sfxVolume, settings.musicVolume);
                screen = settingsReturnScreen;
            }
        } else if (screen == GameScreen::Overworld) {
            if (paused) {
                constexpr int nPause = 4;
                if (MenuUp()) pauseCursor = (pauseCursor + nPause - 1) % nPause;
                if (MenuDown()) pauseCursor = (pauseCursor + 1) % nPause;
                if (MenuBack()) paused = false;
                if (MenuConfirm()) {
                    if (pauseCursor == 0) paused = false;
                    else if (pauseCursor == 1) {
                        const int nextEp = (activeSlot().currentEpisode % saw::NUM_EPISODES) + 1;
                        activeSlot().currentEpisode = nextEp;
                        saw::WriteSaveSlot(activeSlot());
                        overworld.Enter(nextEp, 1);
                        paused = false;
                        setToast("SWITCHED TO EPISODE " + std::to_string(nextEp), 1.6f);
                    }
                    else if (pauseCursor == 2) { settingsReturnScreen = GameScreen::Overworld; settingsCursor = 0; screen = GameScreen::Settings; }
                    else if (pauseCursor == 3) { saw::WriteSaveSlot(activeSlot()); paused = false; screen = GameScreen::Title; }
                }
            } else {
                saw::OverworldResult ow = overworld.Update(activeSlot(), frameDt);
                if (!ow.toast.empty()) setToast(ow.toast, 1.8f);
                if (ow.openPause) { paused = true; pauseCursor = 0; }
                else if (ow.enterMission) {
                    if (startMission(activeSlot().currentEpisode, ow.missionNumber)) {
                        pendingJumpPressed = pendingJumpReleased = pendingShootPressed = false;
                        screen = GameScreen::Playing;
                    }
                }
            }
        } else if (screen == GameScreen::Playing) {
            if (paused) {
                constexpr int nPause = 5;
                if (MenuUp()) pauseCursor = (pauseCursor + nPause - 1) % nPause;
                if (MenuDown()) pauseCursor = (pauseCursor + 1) % nPause;
                if (MenuBack()) paused = false;
                if (MenuConfirm()) {
                    if (pauseCursor == 0) paused = false;
                    else if (pauseCursor == 1) startMission(activeSlot().currentEpisode, activeMissionNum);
                    else if (pauseCursor == 2) { settingsReturnScreen = GameScreen::Playing; settingsCursor = 0; screen = GameScreen::Settings; }
                    else if (pauseCursor == 3) {
                        saw::WriteSaveSlot(activeSlot());
                        overworld.Enter(activeSlot().currentEpisode, activeMissionNum);
                        paused = false;
                        screen = GameScreen::Overworld;
                    } else if (pauseCursor == 4) {
                        saw::WriteSaveSlot(activeSlot());
                        paused = false;
                        screen = GameScreen::Title;
                    }
                }
            } else if (mission.missionComplete) {
                if (MenuConfirm() || MenuBack()) {
                    if (activeMissionNum == 16) {
                        screen = GameScreen::EpisodeVictory;
                    } else {
                        overworld.Enter(activeSlot().currentEpisode, activeMissionNum);
                        screen = GameScreen::Overworld;
                    }
                } else if (IsKeyPressed(KEY_R)) {
                    startMission(activeSlot().currentEpisode, activeMissionNum);
                }
            } else if (mission.missionFailed) {
                const bool gameOver = activeSlot().classicLives && activeSlot().lives <= 0;
                if (MenuConfirm() || IsKeyPressed(KEY_R)) {
                    if (gameOver) {
                        activeSlot().lives = 3;
                        activeSlot().ammo = std::max(18, activeSlot().ammo);
                        saw::WriteSaveSlot(activeSlot());
                    }
                    startMission(activeSlot().currentEpisode, activeMissionNum);
                } else if (MenuBack()) {
                    if (gameOver) {
                        activeSlot().lives = 3;
                        saw::WriteSaveSlot(activeSlot());
                        screen = GameScreen::Title;
                    } else {
                        overworld.Enter(activeSlot().currentEpisode, activeMissionNum);
                        screen = GameScreen::Overworld;
                    }
                }
            } else {
                // Auto-pause if the player Alt-Tabs / clicks away from the window
                if (!IsWindowFocused()) { paused = true; pauseCursor = 0; }
                if (IsKeyPressed(KEY_ESCAPE)) { paused = true; pauseCursor = 0; }
                if (IsKeyPressed(KEY_R)) startMission(activeSlot().currentEpisode, activeMissionNum);
                if (IsKeyPressed(KEY_F5)) {
                    if (startMission(activeSlot().currentEpisode, activeMissionNum)) setToast("LEVEL HOT-RELOADED", 1.2f);
                }
                const std::string cheatMsg = mission.PollCheats();
                if (!cheatMsg.empty()) {
                    setToast(cheatMsg, 2.2f);
                    if (mission.missionComplete) recordMissionClear();
                }
            }
        } else if (screen == GameScreen::EpisodeVictory) {
            if (MenuConfirm() || MenuBack()) {
                auto& s = activeSlot();
                if (MenuConfirm() && s.currentEpisode < saw::NUM_EPISODES) {
                    s.currentEpisode += 1;
                    saw::WriteSaveSlot(s);
                    if (!s.seenBriefing[s.currentEpisode - 1]) {
                        screen = GameScreen::Briefing;
                    } else {
                        overworld.Enter(s.currentEpisode, 1);
                        screen = GameScreen::Overworld;
                    }
                } else {
                    overworld.Enter(s.currentEpisode, 16);
                    screen = GameScreen::Overworld;
                }
            }
        }

        const int activeEp = (screen == GameScreen::Playing) ? level.episode
                           : (screen == GameScreen::Overworld) ? overworld.episode
                           : (screen == GameScreen::NewGame) ? newEpisode
                           : 1;
        const saw::Palette pal = saw::GetPalette(settings.palette, activeEp);

        // --- Fixed 60 Hz Simulation Step (Playing) ---
        accumulator += frameDt;
        while (accumulator >= saw::FIXED_DT) {
            const float dt = static_cast<float>(saw::FIXED_DT);
            if (hitstopTimer > 0.0f) {
                hitstopTimer = std::max(0.0f, hitstopTimer - dt);
                accumulator -= saw::FIXED_DT;
                continue;
            }
            if (screen == GameScreen::Playing && !paused && !mission.missionComplete && !mission.missionFailed) {
                mission.elapsedSeconds += saw::FIXED_DT;

                // Fortress self-destruct countdown after Boss Core is destroyed
                if (mission.escapeTimer > 0.0f) {
                    mission.escapeTimer -= dt;
                    if (mission.escapeTimer <= 0.0f && !mission.godMode) {
                        mission.escapeTimer = 0.0f;
                        mission.hp = 0;
                        player.ApplyDamage(0.0f, true);
                        mission.missionFailed = true;
                        audio.PlaySfx(saw::SfxId::Explosion);
                        triggerFlash(pal.accentCrimson, 0.35f);
                        camera.AddShake(0.45f, 6.0f);
                        setToast("FORTRESS DETONATED! TOO SLOW!", 2.5f);
                        if (activeSlot().classicLives) {
                            activeSlot().lives = std::max(0, activeSlot().lives - 1);
                            saw::WriteSaveSlot(activeSlot());
                        }
                    }
                }

                saw::PlayerInput tickInput = input;
                tickInput.jumpPressed = pendingJumpPressed;
                tickInput.jumpReleased = pendingJumpReleased;
                tickInput.shootPressed = pendingShootPressed;
                pendingJumpPressed = pendingJumpReleased = pendingShootPressed = false;

                world.GetExtraSolids(extraSolids);
                const bool canShoot = mission.ammo > 0 || mission.godMode;
                saw::PlayerUpdateEvents pev = player.Update(
                    level, extraSolids, tickInput, canShoot, mission.godMode, mission.hasBoots, dt
                );

                if (pev.jumped) audio.PlaySfx(saw::SfxId::Jump);
                if (pev.firedShot) {
                    if (!mission.godMode) mission.ammo = std::max(0, mission.ammo - 1);
                    world.SpawnPlayerBullet(pev.muzzlePos.x, pev.muzzlePos.y, player.facing, pal);
                    if (settings.screenShake) camera.AddShake(0.04f, 0.8f);
                    audio.PlaySfx(saw::SfxId::Shoot);
                } else if (tickInput.shootPressed && !canShoot) {
                    setToast("OUT OF AMMO!", 0.9f);
                    audio.PlaySfx(saw::SfxId::EmptyClick);
                }

                auto hurtPlayer = [&](float knockX) {
                    if (mission.godMode || player.IsInvulnerable()) return;
                    mission.hp = std::max(0, mission.hp - 1);
                    const bool fatal = (mission.hp <= 0);
                    player.ApplyDamage(knockX, fatal);
                    if (settings.screenShake) camera.AddShake(fatal ? 0.35f : 0.22f, fatal ? 4.5f : 3.0f);
                    triggerFlash(pal.accentCrimson, fatal ? 0.28f : 0.16f);
                    audio.PlaySfx(fatal ? saw::SfxId::PlayerDie : saw::SfxId::PlayerHurt);
                    if (fatal) {
                        hitstopTimer = 0.05f;
                        mission.missionFailed = true;
                        if (activeSlot().classicLives) {
                            activeSlot().lives = std::max(0, activeSlot().lives - 1);
                            saw::WriteSaveSlot(activeSlot());
                        }
                    }
                };

                if (pev.hitHazard) hurtPlayer(static_cast<float>(-player.facing) * 90.0f);
                if (pev.landedHard) camera.AddShake(0.07f, 1.1f);

                saw::WorldEvents wev = world.Update(
                    level, player.GetBounds(), player.onGround, player.IsInvulnerable(), mission, pal, dt
                );
                if (wev.teleported) {
                    player.x = wev.teleportDest.x;
                    player.y = wev.teleportDest.y;
                    player.vx *= 0.3f;
                    player.vy = -40.0f;
                    camera.SnapTo(player.GetCenter(), level);
                }
                if (wev.playerDamaged) hurtPlayer(wev.damageKnockX);
                if (settings.screenShake && wev.shakeDuration > 0.0f) camera.AddShake(wev.shakeDuration, wev.shakeIntensity);
                if (!wev.toast.empty()) setToast(wev.toast, wev.toastDuration);
                for (saw::SfxId sid : wev.sfx) {
                    audio.PlaySfx(sid);
                    if (sid == saw::SfxId::Explosion) {
                        hitstopTimer = std::max(hitstopTimer, 0.035f);
                        triggerFlash(pal.accentGold, 0.14f);
                    }
                }
                if (wev.missionCleared) {
                    audio.PlaySfx(saw::SfxId::MissionClear);
                    recordMissionClear();
                }

                std::vector<saw::EnemyKillEvent> kills;
                for (const auto& blast : wev.blasts) {
                    enemies.DamageInRadius(blast.x, blast.y, blast.radius, blast.damage, mission, kills);
                }

                for (auto& b : world.bullets) {
                    if (!b.alive || !b.fromPlayer) continue;
                    const Rectangle br{b.x - 2.0f, b.y - 2.0f, 4.0f, 4.0f};
                    for (size_t ei = 0; ei < enemies.enemies.size(); ++ei) {
                        if (!enemies.enemies[ei].alive) continue;
                        if (CheckCollisionRecs(br, enemies.enemies[ei].GetBounds())) {
                            b.alive = false;
                            world.SpawnSparks(b.x, b.y, 7, pal.accentCrimson, 80.0f, 110.0f);
                            const bool killed = enemies.DamageEnemy(ei, 1, mission, kills);
                            audio.PlaySfx(killed ? saw::SfxId::EnemyDie : saw::SfxId::EnemyHit);
                            camera.AddShake(0.06f, 1.2f);
                            break;
                        }
                    }
                }
                world.bullets.erase(
                    std::remove_if(world.bullets.begin(), world.bullets.end(),
                                   [](const saw::Bullet& b) { return !b.alive; }),
                    world.bullets.end()
                );

                saw::EnemyEvents eev = enemies.Update(
                    level, extraSolids, player.GetBounds(), player.dead, mission.godMode, pal, dt
                );
                if (eev.playerDamaged) hurtPlayer(eev.damageKnockX);
                for (const auto& shot : eev.shots) {
                    world.SpawnEnemyBullet(shot.x, shot.y, shot.vx, shot.vy, shot.color);
                }

                for (const auto& k : kills) {
                    char buf[24];
                    std::snprintf(buf, sizeof(buf), "+%d", k.points);
                    world.SpawnPopup(k.x, k.y - 6.0f, buf, pal.accentGold);
                    if (k.wasBoss) {
                        world.SpawnExplosion(k.x, k.y, 44.0f, pal);
                        world.SpawnExplosion(k.x - 14.0f, k.y - 10.0f, 26.0f, pal);
                        world.SpawnExplosion(k.x + 14.0f, k.y + 8.0f, 26.0f, pal);
                        camera.AddShake(0.55f, 6.0f);
                        hitstopTimer = 0.08f;
                        triggerFlash(WHITE, 0.28f);
                        audio.PlaySfx(saw::SfxId::Explosion);
                        audio.PlaySfx(saw::SfxId::SawBonus);
                        mission.radarDestroyed = true;
                        mission.escapeTimer = 35.0f;
                        setToast("CORE DESTROYED! ESCAPE IN 35 SECONDS!", 3.2f);
                    } else if (k.bigExplosion) {
                        world.SpawnExplosion(k.x, k.y, 24.0f, pal);
                        camera.AddShake(0.20f, 3.0f);
                        hitstopTimer = std::max(hitstopTimer, 0.03f);
                        triggerFlash(WHITE, 0.10f);
                        audio.PlaySfx(saw::SfxId::Explosion);
                    } else {
                        world.SpawnSparks(k.x, k.y, 12, pal.accentCrimson, 95.0f, 150.0f);
                    }
                }

                camera.Update(player.GetCenter(), player.facing, level, dt);
            } else {
                pendingJumpPressed = pendingJumpReleased = pendingShootPressed = false;
                if (screen == GameScreen::Playing && !paused) {
                    world.Update(level, Rectangle{-1000, -1000, 0, 0}, false, true, mission, pal, dt);
                }
            }
            accumulator -= saw::FIXED_DT;
        }

        // --- Render ---
        BeginTextureMode(canvas);
        const int rx = saw::VIRTUAL_W / 2;

        if (screen == GameScreen::Title) {
            DrawRadarBackdrop(pal, simTime);
            DrawSunilaBadge(rx, 40, 3, pal, simTime);
            DrawBlockSAW(rx, 70, 9, pal);

            const char* sub = "SUNILA AGENT WOMAN!";
            const int sw = MeasureText(sub, 14);
            DrawRectangle(rx - sw / 2 - 10, 122, sw + 20, 20, pal.panelBg);
            DrawRectangleLines(rx - sw / 2 - 10, 122, sw + 20, 20, pal.panelBorder);
            DrawText(sub, rx - sw / 2, 126, 14, pal.textPrimary);

            const char* items[4] = {"PLAY GAME", "SETTINGS", "HIGH SCORES", "QUIT"};
            for (int i = 0; i < 4; ++i) {
                const bool sel = (i == titleCursor);
                char line[48];
                std::snprintf(line, sizeof(line), sel ? "> %s <" : "%s", items[i]);
                DrawText(line, rx - MeasureText(line, 10) / 2, 158 + i * 18, 10,
                         sel ? pal.accentGold : pal.textMuted);
            }
            DrawText(saw::GAME_VERSION, 8, 6, 10, pal.textMuted);
            const char* foot = "[Arrows/WASD] Move  [Enter/Space] Select  [F11] Full";
            DrawText(foot, rx - MeasureText(foot, 10) / 2, saw::VIRTUAL_H - 16, 10, pal.textMuted);
        } else if (screen == GameScreen::SaveSlots) {
            DrawRadarBackdrop(pal, simTime);
            int bx, by;
            DrawCenteredPanel(340, 156, pal.accentGold, pal, bx, by);
            const char* h = "SELECT MISSION SLOT";
            DrawText(h, rx - MeasureText(h, 14) / 2, by + 12, 14, pal.accentGold);

            for (int i = 0; i < saw::NUM_SAVE_SLOTS; ++i) {
                const auto& s = slots[static_cast<size_t>(i)];
                const bool sel = (i == slotCursor);
                const int ry = by + 40 + i * 30;
                DrawRectangle(bx + 16, ry, 308, 24, sel ? ColorAlpha(pal.accentCyan, 0.2f) : ColorAlpha(BLACK, 0.35f));
                DrawRectangleLines(bx + 16, ry, 308, 24, sel ? pal.accentCyan : pal.wallDark);

                char buf[96];
                if (s.used) {
                    std::snprintf(buf, sizeof(buf), "SLOT %d: EP%d  %d/48  %06d  %s",
                                  i + 1, s.currentEpisode, s.CountClearedTotal(), s.totalScore, DiffShort(s.difficulty));
                } else {
                    std::snprintf(buf, sizeof(buf), "SLOT %d: [ EMPTY - NEW CAMPAIGN ]", i + 1);
                }
                DrawText(buf, bx + 26, ry + 7, 10, sel ? WHITE : pal.textMuted);
            }
            const char* hint = "[ENTER] Load/New   [DEL] Erase   [ESC] Back";
            DrawText(hint, rx - MeasureText(hint, 10) / 2, by + 136, 10, pal.textMuted);
        } else if (screen == GameScreen::NewGame) {
            DrawRadarBackdrop(pal, simTime);
            int bx, by;
            DrawCenteredPanel(330, 154, pal.accentCyan, pal, bx, by);
            const char* h = "NEW CAMPAIGN SETUP";
            DrawText(h, rx - MeasureText(h, 14) / 2, by + 12, 14, pal.accentCyan);

            const auto& epDef = saw::GetEpisodeDef(newEpisode);
            char r0[64], r1[64], r2[64];
            std::snprintf(r0, sizeof(r0), "EPISODE:    < EP %d%s >", newEpisode, epDef.available ? "" : " (SOON)");
            std::snprintf(r1, sizeof(r1), "DIFFICULTY: < %s >", DiffLong(newDiff));
            std::snprintf(r2, sizeof(r2), "LIVES MODE: < %s >", newClassicLives ? "CLASSIC (3)" : "MODERN (INF)");
            const char* rows[4] = {r0, r1, r2, "[ DEPLOY AGENT SUNILA ]"};

            for (int i = 0; i < 4; ++i) {
                const bool sel = (i == newGameCursor);
                Color col = sel ? pal.accentGold : pal.textPrimary;
                if (i == 0 && !epDef.available) col = sel ? pal.accentCrimson : pal.textMuted;
                DrawText(rows[i], bx + 32, by + 44 + i * 20, 10, col);
            }
            DrawText(epDef.title, rx - MeasureText(epDef.title, 10) / 2, by + 130, 10, pal.radarGlow);
        } else if (screen == GameScreen::Briefing) {
            DrawRadarBackdrop(pal, simTime);
            const auto& epDef = saw::GetEpisodeDef(activeSlot().currentEpisode);
            int bx, by;
            DrawCenteredPanel(392, 162, pal.accentGold, pal, bx, by);
            DrawSunilaBadge(bx + 30, by + 32, 2, pal, simTime);
            const char* h = "TOP SECRET  //  MISSION BRIEFING";
            DrawText(h, rx - MeasureText(h, 12) / 2, by + 14, 12, pal.accentCrimson);
            DrawText(epDef.title, rx - MeasureText(epDef.title, 12) / 2, by + 34, 12, pal.accentGold);
            DrawLine(bx + 20, by + 52, bx + 360, by + 52, pal.wallDark);

            DrawText(epDef.briefingLine1, bx + 22, by + 64, 10, pal.textPrimary);
            DrawText(epDef.briefingLine2, bx + 22, by + 80, 10, pal.textPrimary);
            DrawText(epDef.briefingLine3, bx + 22, by + 96, 10, pal.textPrimary);

            if (static_cast<int>(simTime * 2.5) % 2 == 0) {
                const char* go = "PRESS ENTER TO PARACHUTE IN!";
                DrawText(go, rx - MeasureText(go, 10) / 2, by + 128, 10, pal.radarGlow);
            }
        } else if (screen == GameScreen::HighScores) {
            DrawRadarBackdrop(pal, simTime);
            int bx, by;
            DrawCenteredPanel(300, 162, pal.accentGold, pal, bx, by);
            const char* h = "TOP AGENT SCORES";
            DrawText(h, rx - MeasureText(h, 14) / 2, by + 12, 14, pal.accentGold);
            if (highScores.empty()) {
                const char* none = "NO MISSIONS COMPLETED YET!";
                DrawText(none, rx - MeasureText(none, 10) / 2, by + 76, 10, pal.textMuted);
            } else {
                for (size_t i = 0; i < highScores.size(); ++i) {
                    char buf[64];
                    std::snprintf(buf, sizeof(buf), "%zu. %-8s   %06d   (%d cleared)",
                                  i + 1, highScores[i].label.c_str(), highScores[i].score, highScores[i].cleared);
                    DrawText(buf, bx + 34, by + 42 + static_cast<int>(i) * 18, 10,
                             i == 0 ? pal.accentGold : pal.textPrimary);
                }
            }
            const char* hint = "[ENTER / ESC] Back";
            DrawText(hint, rx - MeasureText(hint, 10) / 2, by + 140, 10, pal.textMuted);
        } else if (screen == GameScreen::Settings) {
            DrawRadarBackdrop(pal, simTime);
            int bx, by;
            DrawCenteredPanel(340, 224, pal.accentCyan, pal, bx, by);
            const char* h = "SETTINGS";
            DrawText(h, rx - MeasureText(h, 14) / 2, by + 12, 14, pal.accentCyan);

            char r0[64], r1[64], r2[64], r3[64], r4[64], r5[64], r6[64], r7[64];
            std::snprintf(r0, sizeof(r0), "PALETTE:    < %s >", pal.name);
            std::snprintf(r1, sizeof(r1), "CRT LINES:  < %s >", settings.crtEnabled ? "ON" : "OFF");
            std::snprintf(r2, sizeof(r2), "SCALING:    < %s >", settings.integerScaling ? "INTEGER" : "FIT");
            std::snprintf(r3, sizeof(r3), "LIVES MODE: < %s >", settings.classicLives ? "CLASSIC (3)" : "MODERN (INF)");
            std::snprintf(r4, sizeof(r4), "AUDIO MODE: < %s >", settings.pcSpeakerAudio ? "PC SPEAKER" : "MODERN RETRO");
            std::snprintf(r5, sizeof(r5), "SFX VOL:    < %3d%% >", settings.sfxVolume);
            std::snprintf(r6, sizeof(r6), "MUSIC VOL:  < %3d%% >", settings.musicVolume);
            std::snprintf(r7, sizeof(r7), "SCRN SHAKE: < %s >", settings.screenShake ? "ON" : "OFF");
            const char* rows[9] = {r0, r1, r2, r3, r4, r5, r6, r7, "[ SAVE & BACK ]"};

            for (int i = 0; i < 9; ++i) {
                const bool sel = (i == settingsCursor);
                DrawText(rows[i], bx + 30, by + 38 + i * 19, 10, sel ? pal.accentGold : pal.textPrimary);
            }
        } else if (screen == GameScreen::Overworld) {
            overworld.Draw(activeSlot(), pal, simTime);
            if (paused) {
                DrawRectangle(0, 0, saw::VIRTUAL_W, saw::VIRTUAL_H, ColorAlpha(BLACK, 0.55f));
                int bx, by;
                DrawCenteredPanel(220, 122, pal.accentGold, pal, bx, by);
                const char* h = "ISLAND MENU";
                DrawText(h, rx - MeasureText(h, 12) / 2, by + 12, 12, pal.accentGold);
                const char* opts[4] = {"RESUME", "SWITCH EPISODE", "SETTINGS", "SAVE & TITLE"};
                for (int i = 0; i < 4; ++i) {
                    const bool sel = (i == pauseCursor);
                    DrawText(opts[i], rx - MeasureText(opts[i], 10) / 2, by + 38 + i * 18, 10,
                             sel ? pal.accentCyan : pal.textPrimary);
                }
            }
        } else if (screen == GameScreen::Playing) {
            float camX = 0.0f, camY = 0.0f;
            camera.shakeEnabled = settings.screenShake;
            camera.GetRenderOffset(camX, camY);
            DrawParallaxBackground(pal, camX, camY, simTime);
            saw::DrawLevel(level, pal, camX, camY, player.GetBounds(), simTime, mission.hasGlasses);
            world.Draw(pal, camX, camY, simTime, mission.hasGlasses);
            enemies.Draw(pal, camX, camY, simTime, showDebug);
            player.Draw(pal, camX, camY, showDebug, mission.godMode);
            DrawPlayingHUD(level, player, mission, activeSlot(), pal, showDebug);

            // Boss HP bar at bottom of screen when Boss Core is active
            if (const saw::Enemy* boss = enemies.GetActiveBoss()) {
                const int bw = 200;
                const int bx = (saw::VIRTUAL_W - bw) / 2;
                const int by = saw::VIRTUAL_H - 22;
                const float frac = std::clamp(static_cast<float>(boss->hp) / static_cast<float>(boss->maxHp), 0.0f, 1.0f);
                const char* bName = (level.episode == 3) ? "DR. NO BODY'S OMEGA CORE"
                                  : (level.episode == 2) ? "MAGMA REACTOR CORE"
                                                         : "D.V.S. LASER CORE";
                DrawText(bName, rx - MeasureText(bName, 10) / 2, by - 12, 10, pal.accentCrimson);
                DrawRectangle(bx, by, bw, 10, pal.panelBg);
                DrawRectangle(bx + 1, by + 1, static_cast<int>((bw - 2) * frac), 8,
                              frac <= 0.5f ? pal.accentGold : pal.accentCrimson);
                DrawRectangleLines(bx, by, bw, 10, pal.textPrimary);
            }

            // Self-destruct escape countdown banner
            if (mission.escapeTimer > 0.0f && !mission.missionComplete && !mission.missionFailed) {
                const bool blink = (static_cast<int>(simTime * 8.0) % 2 == 0);
                char ebuf[48];
                std::snprintf(ebuf, sizeof(ebuf), "SELF-DESTRUCT: %.1fs", mission.escapeTimer);
                const int ew = MeasureText(ebuf, 12);
                DrawRectangle(rx - ew / 2 - 8, 24, ew + 16, 18, pal.panelBg);
                DrawRectangleLines(rx - ew / 2 - 8, 24, ew + 16, 18, blink ? WHITE : pal.accentCrimson);
                DrawText(ebuf, rx - ew / 2, 27, 12, blink ? pal.accentGold : pal.accentCrimson);
            }

            if (mission.missionComplete || mission.missionFailed) {
                DrawEndOverlay(level, mission, activeSlot(), pal);
            } else if (paused) {
                DrawRectangle(0, 0, saw::VIRTUAL_W, saw::VIRTUAL_H, ColorAlpha(BLACK, 0.58f));
                int bx, by;
                DrawCenteredPanel(220, 138, pal.accentGold, pal, bx, by);
                const char* h = "PAUSED";
                DrawText(h, rx - MeasureText(h, 14) / 2, by + 12, 14, pal.accentGold);
                const char* opts[5] = {"RESUME", "RESTART MISSION", "SETTINGS", "ISLAND MAP", "SAVE & TITLE"};
                for (int i = 0; i < 5; ++i) {
                    const bool sel = (i == pauseCursor);
                    DrawText(opts[i], rx - MeasureText(opts[i], 10) / 2, by + 38 + i * 18, 10,
                             sel ? pal.accentCyan : pal.textPrimary);
                }
            }
        } else if (screen == GameScreen::EpisodeVictory) {
            const auto& epDef = saw::GetEpisodeDef(activeSlot().currentEpisode);
            const int ep = epDef.number;
            ClearBackground(ep == 2 ? Color{0x1A, 0x0C, 0x10, 0xFF} : Color{0x0E, 0x16, 0x30, 0xFF});
            DrawRectangle(0, 118, saw::VIRTUAL_W, 42,
                          ep == 2 ? Color{0x5A, 0x20, 0x1C, 0xFF} : Color{0x3A, 0x1F, 0x47, 0xFF});
            DrawCircle(350, 128, 30.0f, ep == 3 ? Color{0x56, 0xCF, 0xE1, 0xCC} : Color{0xFF, 0x9F, 0x43, 0xCC});
            for (int i = 0; i < 28; ++i) {
                const int sx = (i * 53 + 17) % saw::VIRTUAL_W;
                const int sy = (i * 29 + 11) % 108;
                if (static_cast<int>(simTime * 3.0 + i) % 3 != 0) DrawPixel(sx, sy, pal.textPrimary);
            }
            // Fireworks for Episode 3 Grand Finale!
            if (ep == 3) {
                const Color fwCols[3] = {pal.accentGold, pal.accentCyan, pal.radarGlow};
                for (int f = 0; f < 3; ++f) {
                    const int fx = 90 + f * 145;
                    const int fy = 122 + (f % 2) * 14;
                    const float phase = std::fmod(static_cast<float>(simTime * 1.1 + f * 0.37), 1.0f);
                    const float rad = phase * 26.0f;
                    const float a = std::clamp(1.0f - phase, 0.0f, 1.0f);
                    for (int k = 0; k < 8; ++k) {
                        const float ang = k * 0.7854f;
                        DrawCircle(fx + static_cast<int>(std::cos(ang) * rad),
                                   fy + static_cast<int>(std::sin(ang) * rad),
                                   1.8f, ColorAlpha(fwCols[f], a));
                    }
                }
            }
            // Distant exploding island fortress silhouette
            DrawEllipse(370, 158, 68, 22, Color{0x1A, 0x1C, 0x2C, 0xFF});
            DrawRectangle(356, 130, 28, 20, Color{0x14, 0x15, 0x22, 0xFF});
            for (int i = 0; i < 3; ++i) {
                const float r = 4.0f + std::fmod(static_cast<float>(simTime * 18.0 + i * 7.0), 14.0f);
                const float a = std::clamp(1.0f - r / 18.0f, 0.0f, 1.0f);
                DrawCircle(362 + i * 8, 128 - i * 4, r, ColorAlpha(pal.accentGold, a));
            }
            // Ocean water & waves
            DrawRectangle(0, 158, saw::VIRTUAL_W, 112, Color{0x0B, 0x2B, 0x48, 0xFF});
            for (int y = 166; y < saw::VIRTUAL_H; y += 14) {
                const int sh = static_cast<int>(simTime * 28.0 + y) % 48;
                for (int x = -48 + sh; x < saw::VIRTUAL_W + 48; x += 48) {
                    DrawLine(x, y, x + 10, y - 2, Color{0x23, 0x64, 0x8F, 0xFF});
                }
            }
            // Ep 2: Underwater scuba escape! Ep 1 & 3: Speedboat escape!
            const int agentX = 116 + static_cast<int>(std::sin(simTime * 1.4) * 14.0);
            const int agentY = 178 + static_cast<int>(std::sin(simTime * 4.5) * 2.0);
            if (ep == 2) {
                DrawSunilaBadge(agentX, agentY + 14, 1, pal, simTime);
                DrawCircleLines(agentX, agentY + 10, 4.0f, pal.accentCyan); // Scuba mask glow
                for (int b = 0; b < 5; ++b) {
                    const int by = agentY + 8 - (static_cast<int>(simTime * 22.0 + b * 7) % 28);
                    DrawCircleLines(agentX + 8 + b * 4, by, 1.8f, pal.accentCyan);
                }
            } else {
                for (int i = 0; i < 6; ++i) {
                    DrawLine(agentX + 46 + i * 8, agentY + 12, agentX + 52 + i * 10, agentY + 10 + (i % 3), WHITE);
                }
                DrawRectangle(agentX + 4, agentY + 6, 42, 8, pal.textPrimary);
                DrawRectangle(agentX, agentY + 8, 6, 4, pal.accentCrimson);
                DrawRectangle(agentX + 16, agentY, 16, 6, pal.accentCrimson);
                DrawRectangle(agentX + 20, agentY + 1, 8, 3, pal.accentCyan);
                DrawSunilaBadge(agentX + 34, agentY - 3, 1, pal, simTime);
            }

            // Victory banner
            const int bx = (saw::VIRTUAL_W - 386) / 2;
            const int by = 14;
            DrawRectangle(bx, by, 386, 88, pal.panelBg);
            DrawRectangleLines(bx, by, 386, 88, pal.accentGold);
            char vh[64];
            if (ep == 3) std::snprintf(vh, sizeof(vh), "TRILOGY COMPLETE! YOU WIN!");
            else std::snprintf(vh, sizeof(vh), "EPISODE %d COMPLETE!", ep);
            DrawText(vh, rx - MeasureText(vh, 16) / 2, by + 10, 16, pal.accentGold);
            DrawText(epDef.title, rx - MeasureText(epDef.title, 10) / 2, by + 30, 10, pal.radarGlow);
            const char* esc = (ep == 1) ? "Sunila recovered Blueprint 1/3 and escaped by boat!"
                            : (ep == 2) ? "Sunila recovered Blueprint 2/3 and escaped by scuba!"
                                        : "D.V.S. is defeated! Agent Sunila saved the world!";
            DrawText(esc, rx - MeasureText(esc, 10) / 2, by + 46, 10, pal.textPrimary);
            char vs[80];
            std::snprintf(vs, sizeof(vs), "TOTAL SCORE: %06d   |   CAMPAIGN: %d/48",
                          activeSlot().totalScore, activeSlot().CountClearedTotal());
            DrawText(vs, rx - MeasureText(vs, 10) / 2, by + 64, 10, pal.accentCyan);

            char cont[64];
            if (ep < saw::NUM_EPISODES) std::snprintf(cont, sizeof(cont), "[ENTER] Continue to Episode %d   [ESC] Island Map", ep + 1);
            else std::snprintf(cont, sizeof(cont), "[ENTER / ESC] Return to Island Map");
            DrawText(cont, rx - MeasureText(cont, 10) / 2, saw::VIRTUAL_H - 22, 10, pal.accentGold);
        }

        if (flashTimer > 0.0f) {
            const float a = std::clamp(flashTimer * 1.4f, 0.0f, 0.35f);
            DrawRectangle(0, 0, saw::VIRTUAL_W, saw::VIRTUAL_H, ColorAlpha(flashColor, a));
        }

        DrawToast(toastText, toastTimer, pal);

        if (settings.crtEnabled) {
            for (int y = 0; y < saw::VIRTUAL_H; y += 2) {
                DrawLine(0, y, saw::VIRTUAL_W, y, Color{0, 0, 0, 38});
            }
        }
        EndTextureMode();

        // --- Blit to OS window ---
        BeginDrawing();
        ClearBackground(BLACK);
        const float winW = static_cast<float>(GetScreenWidth());
        const float winH = static_cast<float>(GetScreenHeight());
        float scale = std::min(winW / saw::VIRTUAL_W, winH / saw::VIRTUAL_H);
        if (settings.integerScaling && scale >= 1.0f) scale = std::floor(scale);
        const float destW = saw::VIRTUAL_W * scale;
        const float destH = saw::VIRTUAL_H * scale;
        const float destX = std::floor((winW - destW) * 0.5f);
        const float destY = std::floor((winH - destH) * 0.5f);
        DrawTexturePro(canvas.texture,
                       Rectangle{0.0f, 0.0f, static_cast<float>(saw::VIRTUAL_W), -static_cast<float>(saw::VIRTUAL_H)},
                       Rectangle{destX, destY, destW, destH},
                       Vector2{0.0f, 0.0f}, 0.0f, WHITE);
        EndDrawing();
    }

    audio.Shutdown();
    UnloadRenderTexture(canvas);
    CloseWindow();
    return 0;
}
