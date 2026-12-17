#include "world/level.hpp"
#include "engine/config.hpp"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <sstream>

namespace fs = std::filesystem;

namespace saw {

namespace {

std::string Trim(const std::string& s) {
    size_t start = 0;
    while (start < s.size() && (s[start] == ' ' || s[start] == '\t' || s[start] == '\r' || s[start] == '\n')) {
        ++start;
    }
    size_t end = s.size();
    while (end > start && (s[end - 1] == ' ' || s[end - 1] == '\t' || s[end - 1] == '\r' || s[end - 1] == '\n')) {
        --end;
    }
    return s.substr(start, end - start);
}

std::string StripCR(const std::string& s) {
    if (!s.empty() && s.back() == '\r') {
        return s.substr(0, s.size() - 1);
    }
    return s;
}

TileType CharToTile(char c) {
    switch (c) {
        case '#': return TileType::Solid;
        case '=': return TileType::Brick;
        case '-': return TileType::Platform;
        case '^': return TileType::Spike;
        case '~': return TileType::Acid;
        case 'H': return TileType::Ladder;
        case '%': return TileType::SecretWall;
        default:  return TileType::Empty;
    }
}

std::string ResolveAssetPath(const std::string& relativePath) {
    if (fs::exists(relativePath)) return relativePath;

    const std::string parentPath = (fs::path("..") / relativePath).string();
    if (fs::exists(parentPath)) return parentPath;

    if (const char* appDir = GetApplicationDirectory()) {
        const std::string exePath = (fs::path(appDir) / relativePath).string();
        if (fs::exists(exePath)) return exePath;

        // macOS .app bundle: Contents/MacOS/../Resources/
        const std::string resPath = (fs::path(appDir) / ".." / "Resources" / relativePath).string();
        if (fs::exists(resPath)) return resPath;

        const std::string exeParentPath = (fs::path(appDir) / ".." / relativePath).string();
        if (fs::exists(exeParentPath)) return exeParentPath;
    }
    return relativePath;
}

} // namespace

int Level::PixelWidth() const { return width * TILE_SIZE; }
int Level::PixelHeight() const { return height * TILE_SIZE; }

bool LoadLevel(const std::string& relativePath, Level& outLevel, std::string& outError) {
    const std::string fullPath = ResolveAssetPath(relativePath);
    std::ifstream file(fullPath);
    if (!file.is_open()) {
        outError = "Could not open level file: " + fullPath;
        return false;
    }

    Level lvl;
    lvl.sourcePath = fullPath;

    std::vector<std::string> baseRows;
    bool inGrid = false;
    bool hasSpawn = false;

    std::string rawLine;
    while (std::getline(file, rawLine)) {
        std::string line = StripCR(rawLine);

        if (!inGrid) {
            std::string trimmed = Trim(line);
            if (trimmed.empty() || trimmed[0] == ';') continue;
            if (trimmed == "---") {
                inGrid = true;
                continue;
            }
            const size_t colon = trimmed.find(':');
            if (colon != std::string::npos) {
                std::string key = Trim(trimmed.substr(0, colon));
                std::string val = Trim(trimmed.substr(colon + 1));
                if (key == "NAME") lvl.name = val;
                else if (key == "EPISODE") lvl.episode = std::stoi(val);
                else if (key == "NUMBER") lvl.number = std::stoi(val);
                else if (key == "PAR_TIME") lvl.parTimeSeconds = std::stoi(val);
            }
        } else {
            if (line.empty()) continue;
            // ';' comments allowed in grid section
            if (line[0] == ';') continue;

            // '*' prefix denotes an overlay row for the previous base row (SAMx03.GFX heritage!)
            if (line[0] == '*') {
                if (!baseRows.empty()) {
                    const int rowY = static_cast<int>(baseRows.size()) - 1;
                    // Characters starting at index 1 align with column 0, 1, 2...
                    for (size_t i = 1; i < line.size(); ++i) {
                        const char c = line[i];
                        if (c == ' ' || c == '.') continue;
                        const int colX = static_cast<int>(i - 1);
                        if (c == '@') {
                            lvl.playerSpawn = Vector2{
                                static_cast<float>(colX * TILE_SIZE + 3),
                                static_cast<float>(rowY * TILE_SIZE + 2)
                            };
                            hasSpawn = true;
                        } else {
                            lvl.markers.push_back(SpawnMarker{c, colX, rowY});
                        }
                    }
                }
                continue;
            }

            baseRows.push_back(line);
        }
    }

    if (baseRows.empty()) {
        outError = "Level file has no tile rows: " + fullPath;
        return false;
    }

    lvl.height = static_cast<int>(baseRows.size());
    lvl.width = 0;
    for (const auto& r : baseRows) {
        lvl.width = std::max(lvl.width, static_cast<int>(r.size()));
    }

    lvl.tiles.assign(static_cast<size_t>(lvl.width * lvl.height), TileType::Empty);
    for (int y = 0; y < lvl.height; ++y) {
        const std::string& row = baseRows[static_cast<size_t>(y)];
        for (int x = 0; x < static_cast<int>(row.size()); ++x) {
            const char c = row[static_cast<size_t>(x)];
            // Also allow '@' and entity markers directly in the base grid for convenience
            if (c == '@') {
                lvl.playerSpawn = Vector2{
                    static_cast<float>(x * TILE_SIZE + 3),
                    static_cast<float>(y * TILE_SIZE + 2)
                };
                hasSpawn = true;
                lvl.tiles[static_cast<size_t>(y * lvl.width + x)] = TileType::Empty;
            } else {
                const TileType tt = CharToTile(c);
                lvl.tiles[static_cast<size_t>(y * lvl.width + x)] = tt;
                if (tt == TileType::Empty && c != '.' && c != ' ') {
                    lvl.markers.push_back(SpawnMarker{c, x, y});
                }
            }
        }
    }

    if (!hasSpawn) {
        lvl.playerSpawn = Vector2{static_cast<float>(TILE_SIZE * 2), static_cast<float>(TILE_SIZE * 2)};
    }

    outLevel = std::move(lvl);
    return true;
}

void DrawLevel(const Level& level, const Palette& pal, float camX, float camY,
               Rectangle playerBox, double simTime, bool revealSecrets) {
    const int startX = std::max(0, static_cast<int>(std::floor(camX / TILE_SIZE)) - 1);
    const int endX = std::min(level.width - 1, static_cast<int>(std::floor((camX + VIRTUAL_W) / TILE_SIZE)) + 1);
    const int startY = std::max(0, static_cast<int>(std::floor(camY / TILE_SIZE)) - 1);
    const int endY = std::min(level.height - 1, static_cast<int>(std::floor((camY + VIRTUAL_H) / TILE_SIZE)) + 1);

    const int ox = static_cast<int>(std::round(camX));
    const int oy = static_cast<int>(std::round(camY));

    for (int ty = startY; ty <= endY; ++ty) {
        for (int tx = startX; tx <= endX; ++tx) {
            const TileType t = level.GetTile(tx, ty);
            if (t == TileType::Empty) continue;

            const int x = tx * TILE_SIZE - ox;
            const int y = ty * TILE_SIZE - oy;

            switch (t) {
                case TileType::Solid: {
                    DrawRectangle(x, y, TILE_SIZE, TILE_SIZE, pal.wallBase);
                    // Beveled top/left edges when exposed
                    if (!IsTileSolid(level.GetTile(tx, ty - 1))) {
                        DrawRectangle(x, y, TILE_SIZE, 2, pal.wallLight);
                    }
                    if (!IsTileSolid(level.GetTile(tx - 1, ty))) {
                        DrawRectangle(x, y, 1, TILE_SIZE, pal.wallLight);
                    }
                    if (!IsTileSolid(level.GetTile(tx, ty + 1))) {
                        DrawRectangle(x, y + TILE_SIZE - 2, TILE_SIZE, 2, pal.wallDark);
                    }
                    if (!IsTileSolid(level.GetTile(tx + 1, ty))) {
                        DrawRectangle(x + TILE_SIZE - 1, y, 1, TILE_SIZE, pal.wallDark);
                    }
                    // Subtle panel rivets
                    DrawPixel(x + 3, y + 3, pal.wallDark);
                    DrawPixel(x + TILE_SIZE - 4, y + 3, pal.wallDark);
                    DrawPixel(x + 3, y + TILE_SIZE - 4, pal.wallDark);
                    DrawPixel(x + TILE_SIZE - 4, y + TILE_SIZE - 4, pal.wallDark);
                    break;
                }
                case TileType::Brick: {
                    DrawRectangle(x, y, TILE_SIZE, TILE_SIZE, pal.brickMortar);
                    // Staggered 2-row bricks
                    DrawRectangle(x, y + 1, 7, 6, pal.brickBase);
                    DrawRectangle(x + 8, y + 1, 7, 6, pal.brickBase);
                    DrawRectangle(x, y + 1, 7, 1, pal.brickLight);
                    DrawRectangle(x + 8, y + 1, 7, 1, pal.brickLight);

                    DrawRectangle(x + 4, y + 9, 7, 6, pal.brickBase);
                    DrawRectangle(x, y + 9, 3, 6, pal.brickBase);
                    DrawRectangle(x + 12, y + 9, 4, 6, pal.brickBase);
                    DrawRectangle(x + 4, y + 9, 7, 1, pal.brickLight);
                    break;
                }
                case TileType::Platform: {
                    // Crisp catwalk with top highlight & tiny support truss
                    DrawRectangle(x, y, TILE_SIZE, 2, pal.platformTop);
                    DrawRectangle(x, y + 2, TILE_SIZE, 3, pal.platformBase);
                    DrawLine(x + 2, y + 2, x + 5, y + 4, pal.bgDeep);
                    DrawLine(x + 8, y + 2, x + 11, y + 4, pal.bgDeep);
                    DrawLine(x + 14, y + 2, x + 15, y + 3, pal.bgDeep);
                    break;
                }
                case TileType::Ladder: {
                    DrawRectangle(x + 3, y, 2, TILE_SIZE, pal.ladderWood);
                    DrawRectangle(x + TILE_SIZE - 5, y, 2, TILE_SIZE, pal.ladderWood);
                    for (int ry = 2; ry < TILE_SIZE; ry += 4) {
                        DrawRectangle(x + 5, y + ry, TILE_SIZE - 10, 2, pal.ladderRung);
                    }
                    break;
                }
                case TileType::Spike: {
                    // 4 sharp metallic floor spikes
                    for (int i = 0; i < 4; ++i) {
                        const int sx = x + i * 4;
                        DrawRectangle(sx, y + 14, 4, 2, pal.wallDark);
                        DrawTriangle(
                            Vector2{static_cast<float>(sx + 2), static_cast<float>(y + 6)},
                            Vector2{static_cast<float>(sx), static_cast<float>(y + 14)},
                            Vector2{static_cast<float>(sx + 4), static_cast<float>(y + 14)},
                            pal.spikeMetal
                        );
                        DrawPixel(sx + 2, y + 6, pal.spikeTip);
                        DrawPixel(sx + 2, y + 7, pal.spikeTip);
                    }
                    break;
                }
                case TileType::Acid: {
                    const bool hasAcidAbove = (level.GetTile(tx, ty - 1) == TileType::Acid);
                    DrawRectangle(x, y, TILE_SIZE, TILE_SIZE, pal.acidDeep);
                    if (!hasAcidAbove) {
                        const int wave = static_cast<int>(std::sin(simTime * 4.5 + tx * 0.9) * 1.5);
                        DrawRectangle(x, y + 2, TILE_SIZE, 3, pal.acidTop);
                        DrawRectangle(x + ((tx * 7 + static_cast<int>(simTime * 8)) % 12),
                                      y + 2 + wave, 3, 2, ColorAlpha(WHITE, 0.55f));
                        DrawRectangle(x, y, TILE_SIZE, 2, pal.bgDeep);
                    }
                    break;
                }
                case TileType::SecretWall: {
                    // Looks like a solid wall, fades when Sunila touches it (plus tiny subtle seam)
                    const Rectangle tileRect{
                        static_cast<float>(tx * TILE_SIZE - 4),
                        static_cast<float>(ty * TILE_SIZE - 4),
                        static_cast<float>(TILE_SIZE + 8),
                        static_cast<float>(TILE_SIZE + 8)
                    };
                    const float alpha = CheckCollisionRecs(playerBox, tileRect) ? 0.35f : 1.0f;
                    DrawRectangle(x, y, TILE_SIZE, TILE_SIZE, ColorAlpha(pal.wallBase, alpha));
                    DrawRectangle(x, y, TILE_SIZE, 1, ColorAlpha(pal.wallLight, alpha * 0.8f));
                    DrawRectangleLines(x, y, TILE_SIZE, TILE_SIZE, ColorAlpha(pal.wallDark, alpha * 0.5f));
                    // Spy Glasses strongly reveal secret walls; otherwise only a tiny glint
                    if (revealSecrets) {
                        const float pulse = 0.45f + 0.35f * static_cast<float>(std::sin(simTime * 5.0 + tx));
                        DrawRectangle(x, y, TILE_SIZE, TILE_SIZE, ColorAlpha(pal.accentCyan, 0.14f));
                        DrawRectangleLines(x, y, TILE_SIZE, TILE_SIZE, ColorAlpha(pal.accentCyan, pulse));
                        DrawPixel(x + 4, y + 4, pal.accentCyan);
                        DrawPixel(x + 11, y + 11, pal.accentCyan);
                    } else if (alpha > 0.9f && ((tx + ty) % 3 == 0)) {
                        DrawPixel(x + 8, y + 8, ColorAlpha(pal.accentCyan, 0.25f));
                    }
                    break;
                }
                case TileType::Empty:
                    break;
            }
        }
    }
}

} // namespace saw
