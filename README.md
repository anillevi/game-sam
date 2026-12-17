# SAW — Sunila Agent Woman!

A native, cross-platform (`macOS` & `Windows`) C++17 + raylib retro espionage platformer inspired by Apogee Software's ***Secret Agent*** (1992).

- **48 missions across 3 full episodes** (*The Hunt for Red Rock Rover*, *Kill Again Island*, *Dr. No Body*), each with 15 non-linear radar levels + a locked Fortress 16 boss & self-destruct escape finale.
- **Enhanced Retro + Classic 1992 modes:** Toggle live between per-episode Enhanced palettes and authentic 16-color IBM EGA, optional CRT scanlines, and **Modern Retro chiptune + spy music** vs. **Classic PC-Speaker** SFX (100% procedurally synthesized — zero external audio files).
- **3 save slots**, auto-save, high scores, difficulty presets (Easy 4 HP / Normal 3 HP / Hard 2 HP), Modern unlimited retries or Classic 3-lives mode, keyboard + gamepad support, and human-readable `.lvl` maps with `F5` hot-reload.

See [HOW_TO_PLAY.txt](HOW_TO_PLAY.txt) for controls, tips, and cheat codes, and [roadmap.md](roadmap.md) for the full design and development history.

## Build on macOS
```bash
brew install cmake raylib
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
./build/SAW
```

### Package Standalone `SAW.app` + `.dmg` (macOS)
```bash
bash packaging/package_macos.sh
# Outputs dist/SAW.app and dist/SAW-1.0.0-macOS-arm64.dmg
```

## Build for Windows (No Windows PC Required!)
Push to GitHub (or tag `v1.0.0`) — [`.github/workflows/build.yml`](.github/workflows/build.yml) automatically validates all 49 levels, compiles a standalone `SAW.exe` (with embedded icon and static raylib, no console window), and uploads **`SAW-1.0.0-Windows-x64.zip`** ready to unzip and play!

To build locally on Windows (MSVC + CMake):
```powershell
cmake -B build -DCMAKE_BUILD_TYPE=Release -DSAW_USE_FETCHCONTENT_RAYLIB=ON
cmake --build build --config Release -j
```

## Validate Levels
```bash
python3 tools/validate_levels.py
```
