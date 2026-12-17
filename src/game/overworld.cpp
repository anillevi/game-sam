#include "game/overworld.hpp"
#include "engine/config.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace saw {

namespace {

// Dashed spy-trail connections between node indices (0..15)
constexpr int TRAIL_EDGES[][2] = {
    {0, 1}, {1, 2}, {0, 3}, {1, 4}, {2, 5},
    {3, 4}, {4, 5}, {3, 6}, {4, 7}, {5, 8},
    {6, 7}, {7, 8}, {6, 9}, {7, 10}, {8, 11},
    {9, 10}, {10, 11}, {9, 12}, {10, 13}, {11, 14},
    {12, 13}, {13, 14}, {13, 15}, {14, 15},
};

void DrawDashedLine(float x0, float y0, float x1, float y1, Color col) {
    const float dx = x1 - x0;
    const float dy = y1 - y0;
    const float len = std::sqrt(dx * dx + dy * dy);
    const int steps = std::max(1, static_cast<int>(len / 5.0f));
    for (int i = 0; i < steps; i += 2) {
        const float t0 = static_cast<float>(i) / steps;
        const float t1 = std::min(1.0f, static_cast<float>(i + 1) / steps);
        DrawLine(static_cast<int>(x0 + dx * t0), static_cast<int>(y0 + dy * t0),
                 static_cast<int>(x0 + dx * t1), static_cast<int>(y0 + dy * t1), col);
    }
}

void DrawMiniSunila(int cx, int cy, int facing, float anim, const Palette& pal) {
    const int bob = static_cast<int>(std::round(std::sin(anim * 12.0f) * 1.0f));
    // Soft ground shadow
    DrawEllipse(cx, cy + 5, 5.0f, 2.5f, ColorAlpha(BLACK, 0.45f));
    // Coat & boots
    DrawRectangle(cx - 3, cy - 2 + bob, 6, 5, pal.heroSuit);
    DrawRectangle(cx - 3, cy + 1 + bob, 6, 1, pal.heroTrim);
    DrawRectangle(cx - 2, cy + 3, 2, 2, pal.heroHair);
    DrawRectangle(cx + 1, cy + 3, 2, 2, pal.heroHair);
    // Head, hair & spy shades
    DrawRectangle(cx - 3, cy - 6 + bob, 6, 4, pal.heroHair);
    DrawRectangle(cx - 2, cy - 5 + bob, 4, 3, pal.heroSkin);
    DrawRectangle(cx + (facing == 1 ? -1 : -2), cy - 4 + bob, 3, 1, pal.accentCyan);
}

} // namespace

void Overworld::Enter(int ep, int nearMissionNumber) {
    episode = ep;
    RefreshAvailability();
    const auto& def = GetEpisodeDef(ep);
    const int idx = std::clamp(nearMissionNumber - 1, 0, 15);
    agentX = def.nodes[static_cast<size_t>(idx)].mapX;
    agentY = def.nodes[static_cast<size_t>(idx)].mapY + 12.0f;
    hoveredNode = idx;
}

void Overworld::RefreshAvailability() {
    const auto& def = GetEpisodeDef(episode);
    for (int i = 0; i < 16; ++i) {
        nodePlayable[static_cast<size_t>(i)] = DoesDataFileExist(def.nodes[static_cast<size_t>(i)].filePath);
    }
}

OverworldResult Overworld::Update(const SaveSlot& slot, float dt) {
    OverworldResult res{};
    if (IsKeyPressed(KEY_ESCAPE)) {
        res.openPause = true;
        return res;
    }

    // Dev shortcut to inspect Fortress 16 unlock
    if (IsKeyPressed(KEY_F7)) {
        devUnlockFortress = !devUnlockFortress;
        res.toast = devUnlockFortress ? "DEV: FORTRESS UNLOCKED" : "DEV: FORTRESS LOCK NORMAL";
    }

    // 4-way movement
    float mx = 0.0f, my = 0.0f;
    if (IsKeyDown(KEY_LEFT) || IsKeyDown(KEY_A)) mx -= 1.0f;
    if (IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_D)) mx += 1.0f;
    if (IsKeyDown(KEY_UP) || IsKeyDown(KEY_W)) my -= 1.0f;
    if (IsKeyDown(KEY_DOWN) || IsKeyDown(KEY_S)) my += 1.0f;
    if (IsGamepadAvailable(0)) {
        const float ax = GetGamepadAxisMovement(0, GAMEPAD_AXIS_LEFT_X);
        const float ay = GetGamepadAxisMovement(0, GAMEPAD_AXIS_LEFT_Y);
        if (std::fabs(ax) > 0.25f) mx = ax;
        if (std::fabs(ay) > 0.25f) my = ay;
        if (IsGamepadButtonDown(0, GAMEPAD_BUTTON_LEFT_FACE_LEFT)) mx = -1.0f;
        if (IsGamepadButtonDown(0, GAMEPAD_BUTTON_LEFT_FACE_RIGHT)) mx = 1.0f;
        if (IsGamepadButtonDown(0, GAMEPAD_BUTTON_LEFT_FACE_UP)) my = -1.0f;
        if (IsGamepadButtonDown(0, GAMEPAD_BUTTON_LEFT_FACE_DOWN)) my = 1.0f;
    }

    const float len = std::sqrt(mx * mx + my * my);
    if (len > 0.01f) {
        if (len > 1.0f) { mx /= len; my /= len; }
        constexpr float mapSpeed = 105.0f;
        agentX += mx * mapSpeed * dt;
        agentY += my * mapSpeed * dt;
        if (mx < -0.1f) facing = -1;
        else if (mx > 0.1f) facing = 1;
        walkAnim += dt;
    } else {
        walkAnim = 0.0f;
    }

    // Clamp to island bounding box
    agentX = std::clamp(agentX, 68.0f, 418.0f);
    agentY = std::clamp(agentY, 56.0f, 212.0f);

    // Quick-jump to next playable node with Tab
    const auto& def = GetEpisodeDef(episode);
    if (IsKeyPressed(KEY_TAB)) {
        int start = (hoveredNode >= 0) ? (hoveredNode + 1) % 16 : 0;
        for (int k = 0; k < 16; ++k) {
            int i = (start + k) % 16;
            if (nodePlayable[static_cast<size_t>(i)] || i == 15) {
                agentX = def.nodes[static_cast<size_t>(i)].mapX;
                agentY = def.nodes[static_cast<size_t>(i)].mapY + 10.0f;
                break;
            }
        }
    }

    // Find closest node within 19px
    hoveredNode = -1;
    float bestDist = 19.0f;
    for (int i = 0; i < 16; ++i) {
        const auto& n = def.nodes[static_cast<size_t>(i)];
        const float dx = agentX - n.mapX;
        const float dy = agentY - n.mapY;
        const float d = std::sqrt(dx * dx + dy * dy);
        if (d < bestDist) {
            bestDist = d;
            hoveredNode = i;
        }
    }

    // Enter selected mission
    const bool confirm = IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE) ||
                         (IsGamepadAvailable(0) && IsGamepadButtonPressed(0, GAMEPAD_BUTTON_RIGHT_FACE_DOWN));
    if (confirm && hoveredNode >= 0) {
        const int mNum = hoveredNode + 1;
        const bool isFortress = (mNum == 16);
        const bool unlocked = !isFortress || slot.IsFortressUnlocked(episode) || devUnlockFortress;
        if (!unlocked) {
            char buf[64];
            std::snprintf(buf, sizeof(buf), "FORTRESS LOCKED! CLEAR %d/15 RADARS", slot.CountCleared(episode));
            res.toast = buf;
        } else if (!nodePlayable[static_cast<size_t>(hoveredNode)]) {
            res.toast = "MISSION COMING IN PHASE 6! (TRY #1 OR #2)";
        } else {
            res.enterMission = true;
            res.missionNumber = mNum;
        }
    }

    return res;
}

void Overworld::Draw(const SaveSlot& slot, const Palette& pal, double simTime) const {
    const auto& def = GetEpisodeDef(episode);

    // 1. Ocean & terrain themed per episode
    const bool ega = (pal.name[0] == 'C');
    Color oceanDeep = ega ? Color{0x00, 0x00, 0xAA, 0xFF}
                    : (episode == 2 ? Color{0x24, 0x13, 0x1A, 0xFF}
                    : (episode == 3 ? Color{0x0C, 0x0B, 0x24, 0xFF}
                                    : Color{0x0D, 0x2B, 0x45, 0xFF}));
    Color oceanWave = ega ? Color{0x00, 0xAA, 0xAA, 0xFF}
                    : (episode == 2 ? Color{0x5C, 0x25, 0x20, 0xFF}
                    : (episode == 3 ? Color{0x25, 0x23, 0x57, 0xFF}
                                    : Color{0x1B, 0x52, 0x7A, 0xFF}));
    Color sandCol   = ega ? Color{0xFF, 0xFF, 0x55, 0xFF}
                    : (episode == 2 ? Color{0x8A, 0x67, 0x53, 0xFF}
                    : (episode == 3 ? Color{0x6E, 0x72, 0x94, 0xFF}
                                    : Color{0xE2, 0xC7, 0x85, 0xFF}));
    Color grassCol  = ega ? Color{0x00, 0xAA, 0x00, 0xFF}
                    : (episode == 2 ? Color{0x4A, 0x35, 0x32, 0xFF}
                    : (episode == 3 ? Color{0x24, 0x26, 0x45, 0xFF}
                                    : Color{0x2B, 0x6E, 0x4B, 0xFF}));
    Color grassHi   = ega ? Color{0x55, 0xFF, 0x55, 0xFF}
                    : (episode == 2 ? Color{0x6E, 0x45, 0x38, 0xFF}
                    : (episode == 3 ? Color{0x38, 0x3A, 0x66, 0xFF}
                                    : Color{0x3E, 0x8E, 0x5E, 0xFF}));
    Color rockCol   = ega ? Color{0x55, 0x55, 0x55, 0xFF} : Color{0x44, 0x4B, 0x5A, 0xFF};

    ClearBackground(oceanDeep);

    // Animated ocean wave chevrons
    for (int y = 26; y < VIRTUAL_H - 30; y += 18) {
        const int shift = static_cast<int>(simTime * 10.0 + (y % 36)) % 44;
        for (int x = -44 + shift; x < VIRTUAL_W + 44; x += 44) {
            DrawLine(x, y, x + 5, y - 2, oceanWave);
            DrawLine(x + 5, y - 2, x + 10, y, oceanWave);
        }
    }

    // 2. Layered pixel-styled island silhouette (sand -> jungle -> ridge)
    DrawEllipse(244, 136, 186, 86, sandCol);
    DrawEllipse(122, 168, 72, 48, sandCol);
    DrawEllipse(372, 108, 66, 52, sandCol);

    DrawEllipse(244, 134, 174, 76, grassCol);
    DrawEllipse(124, 166, 62, 40, grassCol);
    DrawEllipse(370, 106, 58, 44, grassCol);

    // Inner highland highlights
    DrawEllipse(212, 128, 108, 48, grassHi);
    DrawEllipse(318, 146, 58, 30, grassHi);

    // Rocky northeast fortress plateau
    DrawEllipse(386, 98, 42, 30, rockCol);
    DrawEllipse(394, 94, 28, 20, pal.wallDark);

    // Escape boat docked in the southern cove
    const int boatBob = static_cast<int>(std::round(std::sin(simTime * 3.0) * 1.0f));
    DrawRectangle(74, 212 + boatBob, 18, 6, pal.textPrimary);
    DrawRectangle(78, 208 + boatBob, 8, 4, pal.accentCrimson);
    DrawLine(72, 216 + boatBob, 94, 216 + boatBob, pal.accentCyan);

    // 3. Dashed trails connecting outposts
    for (const auto& edge : TRAIL_EDGES) {
        const auto& a = def.nodes[static_cast<size_t>(edge[0])];
        const auto& b = def.nodes[static_cast<size_t>(edge[1])];
        DrawDashedLine(a.mapX, a.mapY, b.mapX, b.mapY, ColorAlpha(sandCol, 0.72f));
    }

    // 4. Mission Nodes (1..15) + Fortress (16)
    const int clearedCount = slot.CountCleared(episode);
    for (int i = 0; i < 16; ++i) {
        const auto& n = def.nodes[static_cast<size_t>(i)];
        const auto& rec = slot.records[episode - 1][i];
        const bool isFortress = (i == 15);
        const bool playable = nodePlayable[static_cast<size_t>(i)];
        const bool hovered = (i == hoveredNode);
        const int nx = static_cast<int>(n.mapX);
        const int ny = static_cast<int>(n.mapY);

        if (isFortress) {
            const bool unlocked = (clearedCount >= 15) || devUnlockFortress;
            Color base = rec.cleared ? pal.radarGlow : (unlocked ? pal.accentCrimson : pal.wallBase);
            DrawRectangle(nx - 12, ny - 10, 24, 18, pal.bgDeep);
            DrawRectangle(nx - 11, ny - 9, 22, 16, base);
            // Battlements
            DrawRectangle(nx - 11, ny - 12, 5, 3, base);
            DrawRectangle(nx - 2, ny - 12, 5, 3, base);
            DrawRectangle(nx + 6, ny - 12, 5, 3, base);
            DrawRectangle(nx - 3, ny, 6, 7, pal.bgDeep); // Gate
            if (hovered) {
                DrawRectangleLines(nx - 14, ny - 14, 28, 24, pal.accentGold);
            }
            if (!unlocked) {
                DrawText("16", nx - 5, ny - 7, 10, pal.textMuted);
            } else {
                DrawText("16", nx - 5, ny - 7, 10, WHITE);
            }
            continue;
        }

        Color fill = rec.cleared ? pal.radarRing : (playable ? pal.panelBg : ColorAlpha(pal.wallDark, 0.7f));
        Color ring = rec.cleared ? pal.radarGlow : (playable ? pal.accentGold : pal.wallBase);

        if (hovered) {
            const float pulse = 1.5f * static_cast<float>(std::sin(simTime * 8.0));
            DrawCircleLines(nx, ny, 11.5f + pulse, WHITE);
        }
        DrawCircle(nx, ny, 8.5f, fill);
        DrawCircleLines(nx, ny, 8.5f, ring);

        char numBuf[8];
        std::snprintf(numBuf, sizeof(numBuf), "%d", n.number);
        const int tw = MeasureText(numBuf, 10);
        DrawText(numBuf, nx - tw / 2, ny - 4, 10, playable || rec.cleared ? WHITE : pal.textMuted);

        // Little victory flag & bonus dots above cleared outposts
        if (rec.cleared) {
            DrawLine(nx + 6, ny - 5, nx + 6, ny - 14, pal.textPrimary);
            DrawRectangle(nx + 7, ny - 14, 5, 4, pal.radarGlow);
            if (rec.sawBonus) DrawPixel(nx - 5, ny - 10, pal.accentGold);
            if (rec.allLoot) DrawPixel(nx - 2, ny - 10, pal.accentCyan);
        } else if (playable) {
            // Pulsing target dot on available unplayed radar
            if (static_cast<int>(simTime * 4.0) % 2 == 0) {
                DrawCircle(nx + 7, ny - 7, 2.0f, pal.accentCrimson);
            }
        }
    }

    // 5. Mini Agent Sunila sprite
    DrawMiniSunila(static_cast<int>(std::round(agentX)),
                   static_cast<int>(std::round(agentY)),
                   facing, walkAnim, pal);

    // 6. Top status bar
    DrawRectangle(0, 0, VIRTUAL_W, 20, pal.panelBg);
    DrawLine(0, 20, VIRTUAL_W, 20, pal.panelBorder);

    char topLeft[96];
    std::snprintf(topLeft, sizeof(topLeft), "EP%d: %s", episode, def.title);
    DrawText(topLeft, 6, 5, 10, pal.accentGold);

    char topRight[96];
    if (slot.classicLives) {
        std::snprintf(topRight, sizeof(topRight), "RAD:%d/15  LIVES:%d  %06d",
                      clearedCount, slot.lives, slot.totalScore);
    } else {
        std::snprintf(topRight, sizeof(topRight), "RAD:%d/15  AMMO:%02d  %06d",
                      clearedCount, slot.ammo, slot.totalScore);
    }
    DrawText(topRight, VIRTUAL_W - MeasureText(topRight, 10) - 6, 5, 10, pal.textPrimary);

    // 7. Bottom mission info bar
    DrawRectangle(0, VIRTUAL_H - 28, VIRTUAL_W, 28, pal.panelBg);
    DrawLine(0, VIRTUAL_H - 28, VIRTUAL_W, VIRTUAL_H - 28, pal.panelBorder);

    if (hoveredNode >= 0) {
        const auto& n = def.nodes[static_cast<size_t>(hoveredNode)];
        const auto& rec = slot.records[episode - 1][hoveredNode];
        const bool playable = nodePlayable[static_cast<size_t>(hoveredNode)];
        const bool isFortress = (hoveredNode == 15);
        const bool locked = isFortress && clearedCount < 15 && !devUnlockFortress;

        char info[128];
        if (locked) {
            std::snprintf(info, sizeof(info), "#%d %s  [LOCKED - %d/15 RADARS]", n.number, n.name, clearedCount);
            DrawText(info, 8, VIRTUAL_H - 19, 10, pal.accentCrimson);
        } else if (!playable) {
            std::snprintf(info, sizeof(info), "#%d %s  [COMING IN PHASE 6]", n.number, n.name);
            DrawText(info, 8, VIRTUAL_H - 19, 10, pal.textMuted);
        } else if (rec.cleared) {
            std::snprintf(info, sizeof(info), "#%d %s  BEST:%06d %s%s",
                          n.number, n.name, rec.bestScore,
                          rec.sawBonus ? "[SAW] " : "",
                          rec.allLoot ? "[ALL LOOT]" : "");
            DrawText(info, 8, VIRTUAL_H - 19, 10, pal.radarGlow);
        } else {
            std::snprintf(info, sizeof(info), "#%d %s  [ACTIVE TARGET]", n.number, n.name);
            DrawText(info, 8, VIRTUAL_H - 19, 10, pal.accentGold);
        }

        if (playable && !locked) {
            const char* go = "[ENTER] DEPLOY";
            DrawText(go, VIRTUAL_W - MeasureText(go, 10) - 8, VIRTUAL_H - 19, 10, pal.accentCyan);
        }
    } else {
        const char* hint = "Walk to a mission (Arrows/WASD)  [TAB] Jump to active  [ESC] Menu";
        DrawText(hint, VIRTUAL_W / 2 - MeasureText(hint, 10) / 2, VIRTUAL_H - 19, 10, pal.textMuted);
    }
}

} // namespace saw
