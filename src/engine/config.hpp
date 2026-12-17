#pragma once

namespace saw {

// 480x270 is a crisp 16:9 virtual pixel-art canvas:
//   - Exact 2x at 960x540 (default window)
//   - Exact 4x at 1920x1080 (Full HD)
//   - Exact 8x at 3840x2160 (4K)
//   - Fits 30 x 16 tiles of 16x16 + 14px HUD/margin
constexpr int VIRTUAL_W = 480;
constexpr int VIRTUAL_H = 270;
constexpr int TILE_SIZE = 16;

constexpr int DEFAULT_WINDOW_SCALE = 2;
constexpr int DEFAULT_WINDOW_W = VIRTUAL_W * DEFAULT_WINDOW_SCALE;
constexpr int DEFAULT_WINDOW_H = VIRTUAL_H * DEFAULT_WINDOW_SCALE;

constexpr double FIXED_DT = 1.0 / 60.0;
constexpr double MAX_FRAME_DT = 0.1;

constexpr const char* GAME_TITLE = "SAW - Sunila Agent Woman!";
constexpr const char* GAME_VERSION = "1.0.0";

} // namespace saw
