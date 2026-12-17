#pragma once

#include "raylib.h"
#include "engine/palette.hpp"
#include "game/episode_data.hpp"
#include "systems/save.hpp"

#include <array>

namespace saw {

struct OverworldResult {
    bool enterMission = false;
    int missionNumber = 0; // 1..16
    bool openPause = false;
    std::string toast;
};

class Overworld {
public:
    float agentX = 96.0f;
    float agentY = 204.0f;
    int facing = 1;
    float walkAnim = 0.0f;
    int hoveredNode = -1; // 0..15 or -1
    int episode = 1;
    bool devUnlockFortress = false;

    std::array<bool, 16> nodePlayable{};

    void Enter(int ep, int nearMissionNumber = 1);
    void RefreshAvailability();
    OverworldResult Update(const SaveSlot& slot, float dt);
    void Draw(const SaveSlot& slot, const Palette& pal, double simTime) const;
};

} // namespace saw
