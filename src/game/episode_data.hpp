#pragma once

#include "raylib.h"

#include <array>
#include <filesystem>
#include <string>

namespace saw {

struct MissionNodeDef {
    int number = 1; // 1..16 (16 = Fortress)
    const char* name = "UNTITLED";
    const char* filePath = "";
    float mapX = 240.0f;
    float mapY = 135.0f;
};

struct EpisodeDef {
    int number = 1;
    const char* title = "";
    const char* subtitle = "";
    const char* briefingLine1 = "";
    const char* briefingLine2 = "";
    const char* briefingLine3 = "";
    bool available = false;
    std::array<MissionNodeDef, 16> nodes;
};

inline bool DoesDataFileExist(const char* relativePath) {
    if (!relativePath || relativePath[0] == '\0') return false;
    namespace fs = std::filesystem;
    if (fs::exists(relativePath)) return true;
    if (fs::exists(fs::path("..") / relativePath)) return true;
    if (const char* appDir = GetApplicationDirectory()) {
        if (fs::exists(fs::path(appDir) / relativePath)) return true;
        if (fs::exists(fs::path(appDir) / ".." / "Resources" / relativePath)) return true;
        if (fs::exists(fs::path(appDir) / ".." / relativePath)) return true;
    }
    return false;
}

inline const EpisodeDef& GetEpisodeDef(int episode) {
    static const EpisodeDef ep1{
        1,
        "THE HUNT FOR RED ROCK ROVER",
        "ISLAND 1 - CORAL OUTPOST",
        "D.V.S. stole the Red Rock Rover orbital laser blueprints!",
        "Destroy all 15 island radar dishes in any order to unlock",
        "the Main Fortress, recover the intel, and escape by boat.",
        true,
        {{
            { 1, "OUTPOST ALPHA",    "data/episodes/ep1/level_01_outpost.lvl",  96.0f, 186.0f},
            { 2, "ARSENAL LAB",      "data/episodes/ep1/level_02_showcase.lvl", 136.0f, 146.0f},
            { 3, "RADAR RIDGE",      "data/episodes/ep1/level_03.lvl",          104.0f, 102.0f},
            { 4, "COASTAL BUNKER",   "data/episodes/ep1/level_04.lvl",          168.0f, 194.0f},
            { 5, "LASER VAULT",      "data/episodes/ep1/level_05.lvl",          196.0f, 150.0f},
            { 6, "SIGNAL TOWER",     "data/episodes/ep1/level_06.lvl",          162.0f,  86.0f},
            { 7, "SUPPLY DEPOT",     "data/episodes/ep1/level_07.lvl",          238.0f, 190.0f},
            { 8, "JUNGLE RELAY",     "data/episodes/ep1/level_08.lvl",          250.0f, 134.0f},
            { 9, "COMMS SPIRE",      "data/episodes/ep1/level_09.lvl",          222.0f,  78.0f},
            {10, "ACID WORKS",       "data/episodes/ep1/level_10.lvl",          298.0f, 184.0f},
            {11, "TURRET PASS",      "data/episodes/ep1/level_11.lvl",          304.0f, 138.0f},
            {12, "SHADOW DOJO",      "data/episodes/ep1/level_12.lvl",          282.0f,  88.0f},
            {13, "DROID FOUNDRY",    "data/episodes/ep1/level_13.lvl",          352.0f, 168.0f},
            {14, "CRYO SILO",        "data/episodes/ep1/level_14.lvl",          342.0f, 118.0f},
            {15, "NORTH WATCH",      "data/episodes/ep1/level_15.lvl",          336.0f,  72.0f},
            {16, "D.V.S. FORTRESS",  "data/episodes/ep1/level_16_fortress.lvl", 396.0f,  96.0f},
        }}
    };

    static const EpisodeDef ep2{
        2,
        "KILL AGAIN ISLAND",
        "ISLAND 2 - VOLCANIC FOUNDRY",
        "The second blueprint fragment is hidden deep inside",
        "D.V.S.'s volcanic industrial fortress. Infiltrate all 15",
        "installations and escape through the underwater cove.",
        true,
        {{
            { 1, "ASH LANDING",      "data/episodes/ep2/level_01.lvl",          88.0f, 178.0f},
            { 2, "SLAG PIT",         "data/episodes/ep2/level_02.lvl",         128.0f, 134.0f},
            { 3, "CINDER RIDGE",     "data/episodes/ep2/level_03.lvl",         112.0f,  90.0f},
            { 4, "SMELTER BAY",      "data/episodes/ep2/level_04.lvl",         164.0f, 188.0f},
            { 5, "FORGE CORE",       "data/episodes/ep2/level_05.lvl",         188.0f, 144.0f},
            { 6, "CALDERA SPIRE",    "data/episodes/ep2/level_06.lvl",         170.0f,  84.0f},
            { 7, "EMBER DEPOT",      "data/episodes/ep2/level_07.lvl",         232.0f, 186.0f},
            { 8, "MAGMA BRIDGE",     "data/episodes/ep2/level_08.lvl",         244.0f, 132.0f},
            { 9, "THERMAL HUB",      "data/episodes/ep2/level_09.lvl",         228.0f,  76.0f},
            {10, "LAVA WORKS",       "data/episodes/ep2/level_10.lvl",         292.0f, 182.0f},
            {11, "FLAME CORRIDOR",   "data/episodes/ep2/level_11.lvl",         302.0f, 136.0f},
            {12, "OBSIDIAN DOJO",    "data/episodes/ep2/level_12.lvl",         284.0f,  86.0f},
            {13, "IRON FOUNDRY",     "data/episodes/ep2/level_13.lvl",         348.0f, 166.0f},
            {14, "VENT SHAFT",       "data/episodes/ep2/level_14.lvl",         338.0f, 114.0f},
            {15, "CRATER GATE",      "data/episodes/ep2/level_15.lvl",         334.0f,  72.0f},
            {16, "MAGMA CITADEL",    "data/episodes/ep2/level_16_fortress.lvl",396.0f,  96.0f},
        }}
    };

    static const EpisodeDef ep3{
        3,
        "DR. NO BODY",
        "ISLAND 3 - MIDNIGHT CITADEL",
        "The final D.V.S. stronghold! Shut down the island's",
        "defenses, breach Dr. No Body's citadel, and put an end",
        "to the Red Rock Rover threat once and for all.",
        true,
        {{
            { 1, "MIDNIGHT PIER",    "data/episodes/ep3/level_01.lvl",          94.0f, 184.0f},
            { 2, "NEON CHECKPOINT",  "data/episodes/ep3/level_02.lvl",         134.0f, 140.0f},
            { 3, "PLASMA RIDGE",     "data/episodes/ep3/level_03.lvl",         108.0f,  96.0f},
            { 4, "VAULT SECTOR",     "data/episodes/ep3/level_04.lvl",         168.0f, 192.0f},
            { 5, "CYBER LAB",        "data/episodes/ep3/level_05.lvl",         194.0f, 148.0f},
            { 6, "ECLIPSE TOWER",    "data/episodes/ep3/level_06.lvl",         166.0f,  84.0f},
            { 7, "WARHEAD BAY",      "data/episodes/ep3/level_07.lvl",         238.0f, 188.0f},
            { 8, "PHANTOM WALK",     "data/episodes/ep3/level_08.lvl",         248.0f, 134.0f},
            { 9, "WARP NEXUS",       "data/episodes/ep3/level_09.lvl",         224.0f,  78.0f},
            {10, "REACTOR RING",     "data/episodes/ep3/level_10.lvl",         296.0f, 184.0f},
            {11, "OPTIC GAUNTLET",   "data/episodes/ep3/level_11.lvl",         306.0f, 136.0f},
            {12, "SPECTER SANCTUM",  "data/episodes/ep3/level_12.lvl",         282.0f,  86.0f},
            {13, "MECH HANGAR",      "data/episodes/ep3/level_13.lvl",         352.0f, 168.0f},
            {14, "VOID ELEVATOR",    "data/episodes/ep3/level_14.lvl",         342.0f, 116.0f},
            {15, "INNER SANCTUM",    "data/episodes/ep3/level_15.lvl",         336.0f,  72.0f},
            {16, "OMEGA CITADEL",    "data/episodes/ep3/level_16_fortress.lvl",396.0f,  96.0f},
        }}
    };

    if (episode == 2) return ep2;
    if (episode == 3) return ep3;
    return ep1;
}

} // namespace saw
