#pragma once

#include "raylib.h"
#include "engine/palette.hpp"
#include "world/tile.hpp"

#include <string>
#include <vector>

namespace saw {

struct SpawnMarker {
    char code = '\0';
    int tx = 0;
    int ty = 0;
};

struct Level {
    std::string name = "UNTITLED";
    int episode = 1;
    int number = 0;
    int parTimeSeconds = 120;

    int width = 0;  // in tiles
    int height = 0; // in tiles
    std::vector<TileType> tiles;
    std::vector<SpawnMarker> markers;

    Vector2 playerSpawn{32.0f, 32.0f};
    std::string sourcePath;

    bool IsInBounds(int tx, int ty) const {
        return tx >= 0 && tx < width && ty >= 0 && ty < height;
    }

    TileType GetTile(int tx, int ty) const {
        if (!IsInBounds(tx, ty)) {
            // Treat outside edges as solid so the player cannot leave the map
            return TileType::Solid;
        }
        return tiles[static_cast<size_t>(ty * width + tx)];
    }

    int PixelWidth() const;
    int PixelHeight() const;
};

// Loads a .lvl text file (inspired by Secret Agent's SAMx03.GFX with '*' overlay rows).
// Searches the given relative path under cwd, parent dir, and executable dir.
bool LoadLevel(const std::string& relativePath, Level& outLevel, std::string& outError);

// Renders all visible tiles using crisp procedural pixel-art shading.
void DrawLevel(const Level& level, const Palette& pal, float camX, float camY,
               Rectangle playerBox, double simTime, bool revealSecrets = false);

} // namespace saw
