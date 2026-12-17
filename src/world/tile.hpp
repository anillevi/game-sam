#pragma once

#include <cstdint>

namespace saw {

enum class TileType : uint8_t {
    Empty = 0,
    Solid,      // '#' Steel/rock bunker wall
    Brick,      // '=' Textured bunker brick
    Platform,   // '-' One-way jump-through catwalk
    Spike,      // '^' Floor spikes (hazard)
    Acid,       // '~' Bubbling acid pool (hazard)
    Ladder,     // 'H' Climbable ladder
    SecretWall, // '%' Looks solid, pass-through secret wall
};

inline bool IsTileSolid(TileType t) {
    return t == TileType::Solid || t == TileType::Brick;
}

inline bool IsTileOneWay(TileType t) {
    return t == TileType::Platform;
}

inline bool IsTileHazard(TileType t) {
    return t == TileType::Spike || t == TileType::Acid;
}

inline bool IsTileClimbable(TileType t) {
    return t == TileType::Ladder;
}

} // namespace saw
