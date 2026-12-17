# SAW — Sunila Agent Woman! — Native Game Roadmap

> **Status:** **v1.0.0 SHIPPED ✅ (All Phases 0–8 Complete!)** — 48 levels, 3 episodes, standalone macOS `.app`/`.dmg`, Windows `.exe` CI workflow, and `HOW_TO_PLAY.txt` ready for Sunila!  
> **Workspace:** `game-sam`  
> **Title:** ***SAW — Sunila Agent Woman!*** (a loving tribute to *Secret Agent* / *SAM*, 1992)  
> **Target Platforms:** Native **macOS** (Apple Silicon `arm64`, for you) & **Windows PC** (`.exe` / `.zip`, for Sunila)  
> **Tech Stack:** **C++17 + raylib + CMake** (with automated GitHub Actions builds for macOS & Windows)

---

## 1. Vision & Executive Summary

We are building a **fast, crisp, native desktop remake/reimagining** of Apogee Software's classic 1992 MS-DOS espionage platformer, ***Secret Agent*** (fondly remembered as *Secret Agent Man* / `SAM`).

Our goal is to capture the exact charm, puzzle-platforming loop, and Saturday-morning spy-thriller vibe of the 1992 original—**non-linear island overworld maps, sabotaging radar dishes, hacking laser grids with floppy disks, blowing open steel exit doors with dynamite**—while making it genuinely awesome to play on a modern Mac (and optionally Windows) with sharp pixel art, tight controls, punchy audio, save slots, and rock-solid packaging you can hand straight to a friend.

### Why Native (Not a Browser)?
- Double-click launch, real app icon, fullscreen/windowed macOS feel, offline play forever.
- Zero browser input-lag quirks, clean gamepad support, reliable local save files.
- Easy to zip up or wrap in a `.dmg` (Mac) or `.exe` (Windows) and gift to someone.

---

## 2. Research Dossier: *Secret Agent* (1992)

### 2.1 History & Credits
- **Release Date:** February 1, 1992 (MS-DOS), published by **Apogee Software** (later 3D Realms).
- **Primary Programmer:** **Peder Jungck**, built on his proprietary **ProGraphx EGA/VGA Toolbox** (an assembly-accelerated graphics library).
- **Design & Art:** **George Broussard** (Apogee co-founder) contributed design and artwork.
- **Engine Lineage:** Shares its core engine with Apogee's ***Crystal Caves*** (1991). While released shortly after *Crystal Caves*, *Secret Agent* added an **overhead island overworld map** and spy-themed puzzle interactions.
- **Distribution Model:** Classic Apogee 3-episode shareware model (Episode 1 free; Episodes 2 & 3 registered).
- **Modern Context:** A 2021 remaster, ***Secret Agent HD***, bundled all three episodes, added difficulty tiers, minor gadget tweaks (e.g., jetpack in certain areas), and a brand-new 4th episode (*The Spy Who Dumped Me*).

### 2.2 Story & Episode Structure
You play as **Agent 006½** (of "the Bureau"). The evil **Diabolical Villain Society (D.V.S.)**, led by **Dr. No Body**, has stolen the blueprints for an orbital ruby-laser satellite weapon codenamed **"Red Rock Rover"** and split them across three heavily guarded island strongholds.

Each episode is an island containing **16 levels**: **15 standard radar levels** (playable in **any order** from the overworld map) plus **1 locked final fortress** that opens only once all 15 standard levels are cleared. That's **48 levels total** across the classic trilogy:

| Episode | Original Title | Levels | Setting & Escape Beat |
| :--- | :--- | :--- | :--- |
| **Episode 1** | *The Hunt for Red Rock Rover* | 15 + 1 Fortress | Parachutes onto the first D.V.S. island; escapes the fortress via a **hidden boat**. |
| **Episode 2** | *Kill Again Island* | 15 + 1 Fortress | Second island stronghold with updated layouts & palette flavor; escapes via **scuba gear**. |
| **Episode 3** | *Dr. No Body* | 15 + 1 Fortress | Final D.V.S. island stronghold; dismantles the operation and recovers the blueprints. |
| *(Optional)* | *Bonus Episode 4* | 15 + 1 Fortress | Post-v1.0 stretch goal, inspired by *Secret Agent HD*'s bonus episode. |

> **Notable 1992 Quirk:** Mechanically, Episodes 1–3 in the original used nearly identical enemy pools and mechanics, differing mostly in level layouts and subtle tile/palette tweaks. Also, despite Episode 3 being named after *Dr. No Body*, **the original game had no actual boss fights**—beating Level 16 simply triggered the ending screen. *(Great opportunity for us to either stay 100% faithful or add memorable, punchy retro fortress finales!)*

### 2.3 Core Gameplay Loop
1. **Overworld Island Map:** Walk around a top-down island view and enter any of the **15 open levels** in whatever order you like.
2. **Inside Each Standard Level:**
   - **Destroy the Radar Dish:** Locate the security radar and shoot it **3 times** to disable island comms.
   - **Collect Keys / Keycards:** Unlock color-coded security doors.
   - **Hack Terminals:** Grab **floppy disks** and insert them into computer mainframes to shut down **laser barriers**.
   - **Find Dynamite (TNT):** Pick up the dynamite stick.
   - **Blast the Exit Door:** Approach the reinforced steel exit door with the radar destroyed and dynamite in hand—006½ plants the charge, lights the fuse, and you **step back** before it detonates, then exit!
3. **Unlock the Fortress (Level 16):** After clearing all 15 radar levels, the main fortress opens for a larger, higher-stakes infiltration stage.

### 2.4 Mechanics, Entities, Items & Controls

- **Health & Difficulty:**
  - Classic DOS default is **3 hit points (HP)** (with *Secret Agent HD* expanding to **Easy: 4 HP**, **Normal: 3 HP**, **Hard: 2 HP**).
  - Hazards like certain lasers/mines can be heavily punishing or instant-kill depending on placement.
  - Limited **pistol ammo** that **carries over between levels**, rewarding smart jumping and dodging over spraying bullets.
  - Health pickups/food restore HP; ammo pickups refill shots.
- **Enemies & Hazards:**
  - Human operatives: patrolling thugs/guards, sentries, sharpshooters, knife-throwers, ninjas.
  - Animals & machines: watchdogs, patrolling security robots.
  - Static/environmental hazards: security cameras/sensors ("red/blue eyes"), laser grids, spikes, pools of acid, explosive barrels.
- **Level Mechanics & Gadgets:**
  - Teleporters, hidden/secret walls, crumbling/invisible platforms.
  - Spy gadgets (expandable across episodes): **glasses** (reveal invisible platforms/secrets), **speed/jump boots**, **scuba gear** (for water segments/transitions).
- **Collectibles & Secrets:**
  - Score items: magnifying glasses, spy watches, briefcases, walkie-talkies, toothbrushes, computer chips, money bags (often behind secret walls).
  - **`S-P-Y` Bonus:** Collecting the letters **S**, **P**, and **Y** **in that exact order** awards a **10,000-point bonus**.
- **Classic DOS Controls** *(we'll modernize defaults & make everything rebindable)*:
  - `Arrow Keys`: Move left/right (and 4-way movement on the island map).
  - `Ctrl`: Jump *(modern default: `Space` / `Z` / `Up` / `Ctrl`)*.
  - `Alt`: Shoot / interact *(modern default: `X` / `Shift` / `Alt`)*.
  - `Esc`: Pause / save / abort level / quit.
- **Classic Cheat Codes** *(fun Easter egg to include!)*:
  - `PJX` — Toggle God Mode (invincibility).
  - `BOND` — Warp / level skip.
  - `ZGI` — Grant floppy disk + dynamite.
  - `UVK` — Grant +25 ammo.

### 2.5 How the Original Was Built (Technical Architecture)
Understanding the 1992 engine is huge—it explains *why* the game felt the way it did and inspires a super clean modern architecture:

- **Language & Compiler:** High-level game logic written in **C** (compiled with **Borland Turbo C**, ~v2.0), paired with **x86 assembly** routines from Peder Jungck's **ProGraphx Toolbox** for fast scrolling, tile blitting, and sprite rendering.
- **Graphics (EGA):**
  - Resolution: **320×200 pixels**, **16 simultaneous colors** from a 64-color EGA palette.
  - **Tile-based rendering:** `16×16` pixel world/sprite tiles (`sam?01.gfx`) and `8×8` pixel font/HUD tiles (`sam?02.gfx`).
  - **Full-screen art:** Title, credits, Apogee logo, and ending screens (`*.apo`, `*.ttl`, `*.crd`, `*.end`) stored as 320×200, 16-color **PCX** images.
- **Audio (`*.snd`):**
  - Modified *Crystal Caves* inverse-frequency sound format played through the **internal PC Speaker** (classic square-wave bleeps & bloops—no Sound Blaster/AdLib music).
- **Level Format (`SAMx03.GFX`):**
  - All levels for an episode lived in one file, stacked consecutively as **fixed 2,016-byte blocks** (**48 rows × 42 bytes**, with MS-DOS `CRLF` line endings—effectively a 40-column text grid!).
  - **Row 1:** Default background tile index (decimal text, padded).
  - **Row 2:** Control/metadata bytes (e.g., default composite background overlay).
  - **Rows 3–48:** Playable 8-bit character grid.
  - **Clever Overlay Trick:** Any row beginning with `*` (`0x2A`) wasn't a new vertical row—it was drawn **on top of the previous row**, letting designers place collectibles, switches, and enemies cleanly in front of furniture or walls!
  - **Obfuscation:** Data files used a lightweight repeating-key XOR + bit-reversal scheme (key reset every 42 bytes).

---

## 3. Making It Awesome: Classic Soul + Modern Feel

Instead of a stiff DOS-Box clone, we can build a game that feels like **how you *remember* Secret Agent playing**—keeping the authentic retro soul while adding toggleable modern polish:

| Area | Classic 1992 | Our Game (Awesome Edition) |
| :--- | :--- | :--- |
| **Visuals** | 320×200, 16-color EGA | Crisp pixel art rendered to a virtual low-res framebuffer (**integer-scaled** cleanly to Retina/1080p/4K—never blurry!). **Toggleable palette:** *Classic 16-Color EGA* vs. *Rich Modern Retro* (with distinct visual identity per island). Optional subtle **CRT scanlines**. |
| **Aspect Ratio** | 4:3 (`320×200`) | Native **16:9 widescreen** (`426×240` or `480×270` virtual canvas) so you see more of the level—plus optional classic `4:3` pillarbox mode. |
| **Audio** | PC Speaker SFX only, no music | **Dual Audio Mode:** *Classic PC-Speaker* (synthesized square-wave nostalgia!) vs. *Modern Retro Chiptune* (punchy SFX + spy-themed synth background music per island). |
| **Game Feel** | Fixed, slightly stiff DOS physics | Responsive 60 Hz physics with subtle **coyote time**, **jump buffering**, variable jump height, brief **hitstop** on hits, **screen shake** on dynamite blasts, and crisp particle effects (sparks, dust puffs, muzzle flashes). |
| **Controls** | `Ctrl` / `Alt` / Arrows | Modern defaults + full **key rebinding** + **USB/Bluetooth gamepad** support (Xbox, PlayStation, Switch Pro, 8BitDo). |
| **Lives & Saves** | Limited lives, map-only save | **Multiple save slots**, auto-save on return to island map, quick-restart (`R`), difficulty presets (Easy 4 HP / Normal 3 HP / Hard 2 HP), and a toggle for **Modern (Unlimited Retries)** vs. **Classic (Limited Lives)**. |
| **Replayability** | High score + `S-P-Y` | Per-level **completion badges** on the overworld map (Cleared, All Collectibles, `S-P-Y` Bonus, Par Time / No-Damage). |
| **Fortress Finales** | No boss fights | Optional **climactic fortress encounters** (e.g., an automated laser turret / Dr. No Body's mech-console or timed escape) at the end of Level 16, toggleable or built right in! |

---

## 4. Platform, Tech Stack & Cross-Platform Options

### 4.1 Your Current Mac Toolchain
Checked during planning:
- **OS / CPU:** macOS on **Apple Silicon (`arm64`)**
- **Already Installed:** `swift` (6.4.2 CLI), `clang` / `gcc`, `python3`, `node`, `lua`, `git`, `gh`, and **Homebrew** (`/opt/homebrew/bin`).
- **Not Installed Yet:** Full `Xcode.app`, `godot`, `rustc`/`cargo`, `cmake`, `sdl2`, `raylib` *(all easy 1-command installs via Homebrew or direct download).*

### 4.2 Native Desktop Options Compared (macOS + Windows)

You asked about a **native Swift app** and whether it could **compile and run on Windows** later. Here is the honest breakdown:

| Option | Native Mac App? | Native Windows `.exe`? | Binary Size | 2D Pixel-Art & Level Workflow | Setup Effort | Verdict |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| **1. Godot 4** *(GDScript)* | Yes (`.app` / `.dmg`, Universal) | Yes (`.exe` / `.zip`, 1-click export) | ~40–60 MB | **Best** — built-in visual TileMap editor, animations, audio, controller support; text-based `.tscn`/`.gd` files | Medium (`brew install --cask godot`) | **Best if you want a visual editor** for crafting 48 levels & easy 1-click Windows/Mac exports |
| **2. Rust + `macroquad`** *(or SDL2)* | Yes (`.app` / `.dmg`) | Yes (`.exe` / `.zip`) | **~3–6 MB** | Great — pure code + custom text/JSON level files (just like `SAMx03.GFX`!) | Medium (`brew install rustup`) | **Best pure-code single-binary option** — super clean, memory-safe, zero runtime deps |
| **3. C / C++ + `raylib`** *(or SDL2)* | Yes (`.app` / `.dmg`) | Yes (`.exe` / `.zip`) | **~1–4 MB** | Great — pure code + custom text/JSON level files; `clang` is already installed! | **Lowest** (`brew install raylib cmake`) | **Closest in spirit to 1992 Turbo C + ProGraphx** — tiny, fast, dead-simple API |
| **4. Swift + SpriteKit** | **Yes** (`.app` / `.dmg`) | **No** *(requires full rewrite of rendering/UI/audio)* | ~5–15 MB | Good for macOS, Apple-native; lacks built-in full IDE here without `Xcode.app` | Low (Swift 6.4 CLI installed) | **Only choose if Mac-only forever.** |
| **5. LÖVE (Love2D / Lua)** | Yes (`.app` wrapper) | Yes (`.exe` fused) | ~15–20 MB | Very fast for 2D retro games; `lua` already installed | Low (`brew install --cask love`) | Great lightweight scripting alternative |

#### Why Swift + SpriteKit Isn't Windows-Portable
While the **Swift compiler itself** can run on Windows, **SpriteKit, AppKit, and AVFoundation are Apple-only frameworks**. To ship a SpriteKit game on Windows, you'd have to rewrite the entire graphics, windowing, input, and audio layer—at which point using a cross-platform library from Day 1 saves months of rework.

#### Recommendation
Because you explicitly want to **keep the door open for Windows**, I recommend choosing one of:
- **Pick A — `C++ (or C) + raylib`** *(my top pick for fast start & retro craft)*: Tiny native binary, zero external runtime dependencies, `raylib` is famous for clean 2D pixel-art games, compiles natively on Mac and Windows, and mirrors how *Secret Agent* was actually built.
- **Pick B — `Godot 4 (GDScript)`** *(my top pick if you want to visually paint/tweak levels yourself)*: Gives you a real GUI TileMap editor to inspect and edit all 48 levels, plus built-in export templates for both macOS and Windows.
- **Pick C — `Rust + macroquad`**: Similar pure-code cleanliness and tiny binary size to C++ + raylib, with Rust's modern tooling (`cargo`) and safety guarantees.

### 4.3 Packaging & Giving It to a Friend (Both Platforms)
- **macOS (`.app` + `.dmg`):**
  - We bundle the compiled binary + assets + custom `.icns` icon into `SecretAgent.app`, packaged inside a clean drag-to-Applications `.dmg` (or `.zip`).
  - **Apple Silicon vs. Intel:** We can compile a **Universal binary** (`arm64` + `x86_64`) or target Apple Silicon directly.
  - **Gatekeeper Note:** Without a paid Apple Developer ID (\$99/yr) for notarization, macOS shows an "unidentified developer" warning on first launch. Your friend simply opens **System Settings → Privacy & Security → Open Anyway** (or right-click → Open) once. We'll include a friendly 3-line instruction card!
- **Windows (`.exe` + `.zip`):**
  - We can add a free **GitHub Actions** workflow (since this is already a Git repo) that automatically compiles and zips both the **macOS `.dmg`** and **Windows `.exe`** whenever you tag a release—no Windows PC required!
  - **SmartScreen Note:** Unsigned `.exe` files show a Windows Defender SmartScreen prompt once ("More info → Run anyway").

---

## 5. Architecture & Data Design (Stack-Agnostic Blueprint)

Regardless of whether we choose `raylib`, `Rust`, or `Godot`, we will keep a strict boundary between **game simulation** and **platform shell**:

```text
game-sam/
├── roadmap.md              # This plan
├── docs/                   # Design notes, level lists, tile legend, manual
├── assets/
│   ├── sprites/            # 16x16 player, enemies, items, animations (PNG)
│   ├── tiles/              # 16x16 island tilesets (Ep 1, Ep 2, Ep 3, Overworld)
│   ├── ui/                 # 8x8 pixel font, HUD icons, title/ending art
│   └── audio/              # Chiptune/synth music + SFX (or procedural patches)
├── data/
│   ├── episodes/
│   │   ├── ep1/            # overworld.lvl + level_01.lvl ... level_16.lvl
│   │   ├── ep2/            # 16 levels + overworld
│   │   └── ep3/            # 16 levels + overworld
│   └── palettes/           # classic_ega.json, modern_ep1.json, ep2, ep3
├── src/
│   ├── engine/             # Fixed-timestep loop, virtual framebuffer, input, audio, RNG
│   ├── game/               # Game states (Title, Overworld, Playing, Pause, Ending)
│   ├── world/              # Tilemap loader, AABB collision, camera, lighting/CRT
│   ├── entities/           # Player, enemies, projectiles, radar, dynamite, doors, lasers
│   └── systems/            # Save/load, inventory, score, S-P-Y tracker, cheats, badges
├── tools/                  # Level validator (checks radar/dynamite/exit/reachability), packer
└── packaging/              # macOS Info.plist, icon, .dmg script, Windows .rc, GH Actions
```

### Modernized Level Format (Inspired by `SAMx03.GFX`)
Just like Peder Jungck's 40×46 ASCII grid with `*` overlay rows, we'll store levels as **clean, human-readable text/JSON files** (e.g., `.lvl` or `.json`):
- **Header metadata:** Level name, episode, palette/theme, default background tile, par time, starting ammo hint, music track.
- **Base tile grid:** Walls, floors, one-way platforms, spikes, acid, secret walls, laser emitters, doors.
- **Overlay / entity layer:** Player spawn, radar dish, dynamite, exit door, colored keys, floppy disks, terminals, enemies (with patrol/type flags), `S`/`P`/`Y` letters, collectibles, teleporter links.
- **Automated Level Validator:** A small script in `tools/` runs on every build to guarantee every level has a valid spawn, radar dish, dynamite, exit door, matching keys for locked doors, matching disks for terminals, and no broken links.

---

## 6. Phased Development Roadmap

Each phase ends with a **playable milestone** and a brief check-in with you so you can playtest, give feedback, and steer the direction.

### Phase 0 — Lock Decisions & Bootstrap
- Review this `roadmap.md` and confirm stack, creative direction, and scope.
- Install chosen toolchain (e.g., `raylib` + `cmake`, or `Godot 4`, or `Rust`).
- Initialize project skeleton, build command, and `.gitignore`.
- **Milestone:** A native window opens on your Mac displaying a crisp, integer-scaled title placeholder at 60 FPS, with clean fullscreen toggle (`Cmd+F` / `F11`) and quit (`Cmd+Q`).

### Phase 1 — Core Engine & Platforming Feel (*"The Graybox Slice"*)
- Fixed 60 Hz simulation loop + virtual low-res framebuffer with crisp integer scaling.
- Level loader (base grid + overlay layer) and camera with smooth look-ahead & room bounds.
- Tight AABB tilemap collision (solid, one-way jump-through platforms, ladders/hazards).
- Player movement: run, jump, variable jump height, gravity, coyote time, jump buffering.
- Placeholder colored-block graphics so we can nail the **feel** before drawing art.
- **Milestone:** Running and jumping around a test room feels snappy, responsive, and fun.

### Phase 2 — Core Secret Agent Loop (*"One Complete Mission"*)
- Player combat & states: idle, run, jump, fall, shoot, hurt (invincibility frames), death, victory.
- Pistol with limited ammo (carries over), muzzle flash, bullet collision.
- **Full objective loop:**
  - Radar dish (3 hits to destroy, explosion effect, status update).
  - Colored keys & locked doors.
  - Floppy disks, computer terminals & deactivating laser barriers.
  - Dynamite pickup → auto-plant at reinforced exit door → lit fuse countdown → blast (hurts you if you stand too close!) → exit unlocked.
- HUD bar: HP pips, ammo count, keys/disk/dynamite/radar status icons, score, level indicator.
- `S-P-Y` sequential letter bonus (+10,000 pts) & classic cheat codes (`PJX`, `BOND`, `ZGI`, `UVK`).
- **Milestone:** One complete, end-to-end playable *Secret Agent* mission with win/loss states and HUD.

### Phase 3 — Enemies, Hazards & Spy Gadgets
- Enemy AI suite:
  - Patrolling Guard / Thug
  - Sharpshooter (fires telegraphed projectiles)
  - Ninja (fast/agile, jumping/knife-thrower)
  - Security Robot (tougher HP, patrol)
  - Watchdog (fast ground chaser)
  - Security Camera / "Eye" turret (sweeping sensor/laser)
- Hazards & interactive tiles: spikes, acid pools, explosive barrels, teleporter pairs, crumbling floors, secret pass-through walls, invisible platforms.
- Gadgets & pickups: health kits, ammo packs, score treasures (briefcase, watch, magnifying glass, money bag, etc.), spy glasses (reveals invisible blocks/secrets), speed/jump boots, scuba gear.
- **Milestone:** A full "gadget & enemy showcase" sandbox level verifying every entity and interaction.

### Phase 4 — Overworld Map, Menus & Progression
- Top-down **Island Overworld Map** with 4-way walking, 15 numbered/icon level nodes, completion flags/badges, and the **locked Fortress 16** gate (unlocks with fanfare at 15/15).
- Full game flow: Title Screen → Episode Select → Difficulty Select → Briefing/Intro → Overworld → Level → Level Summary (score, badges) → Fortress → Ending Cutscene.
- Pause menu (Resume, Restart Level, Return to Map, Settings, Save & Quit).
- Save/Load system (3 save slots, auto-save on map, high-score table) stored in standard OS app-support paths (`~/Library/Application Support/...` on Mac, `%APPDATA%/...` on Windows).
- Settings menu: rebindable controls, gamepad toggle, audio volumes, Classic vs. Modern palette/audio, CRT toggle, fullscreen/windowed, Classic Lives vs. Unlimited Retries.
- **Milestone:** Complete game shell linking a mini-island of test levels from boot to credits, with persistent saves.

### Phase 5 — Art Direction & Audio
- Handcrafted crisp pixel art (`16×16` tiles & sprites, `8×8` font & HUD icons):
  - Expressive Agent 006½ animations (with iconic trench coat/suit/red hair or fresh original spy look!).
  - Distinct visual identity for each island (e.g., **Ep 1:** Jungle & Concrete Outpost, **Ep 2:** Volcanic/Industrial Facility, **Ep 3:** High-Tech Midnight Stronghold).
  - Full-screen retro intro, briefing, island-escape, and ending illustrations.
- **Dual Audio Engine:**
  - *Classic PC-Speaker Mode:* Synthesized square-wave bleeps & bloops.
  - *Modern Retro Mode:* Punchy chiptune/synth SFX + original spy-themed background music tracks (Title, Overworld, Action 1/2/3, Fortress, Victory).
- Visual juice: dynamite explosion particles, sparks, dust puffs, screen shake, subtle CRT filter shader.
- **Milestone:** The game looks and sounds like a genuinely awesome indie retro release.

### Phase 6 — Content: Building All 3 Episodes (48 Levels)
Built and validated in three waves, using our automated level validator to prevent soft-locks:
- **Wave 6A — Episode 1 (*15 Levels + Fortress 16*):** Smooth difficulty curve introducing every mechanic naturally (1–2 new ideas every couple levels), culminating in Fortress 16 + boat escape. ***(Major Playable Alpha!)***
- **Wave 6B — Episode 2 (*15 Levels + Fortress 16*):** Tighter platforming, cleverer key/laser/teleporter puzzles, distinct island theme, scuba escape.
- **Wave 6C — Episode 3 (*15 Levels + Fortress 16 + Finale*):** Master-class levels combining all mechanics, plus a memorable Fortress 16 climax (and optional boss encounter against the D.V.S. mastermind/reactor).
- **Milestone:** Complete 48-level trilogy, all validator-verified and playable start to finish.

### Phase 7 — Polish, Accessibility & Balancing
- Full end-to-end playtesting & difficulty tuning (ammo economy, enemy placement, par times, `S-P-Y` reachability).
- Gamepad polish (menu navigation, deadzones, optional button prompt icons).
- Edge-case bug bash (window resizing, Retina DPI scaling, Alt-Tab pause, audio device switching, corrupted save handling).
- Accessibility touches (colorblind-friendly shapes on colored keys/doors, screen-shake toggle, generous jump buffering option).
- **Milestone:** Release Candidate (`v1.0-rc1`) ready for outside eyes.

### Phase 8 — Packaging, Cross-Platform Builds & Distribution
- **macOS:** Custom app icon (`.icns`), `Info.plist`, signed/ad-hoc `SecretAgent.app` inside a clean `SecretAgent-macOS.dmg` (Universal `arm64` + `x86_64` or `arm64`).
- **Windows:** `SecretAgent.exe` with embedded icon + `SecretAgent-Windows.zip` (built via GitHub Actions Windows runner so we don't even need a PC locally).
- **Friend-Ready Handoff:** Short, friendly `HOW_TO_PLAY.txt` / quick-start card (controls, Mac Gatekeeper / Windows SmartScreen one-time click note, secret cheat codes if desired!).
- **Milestone:** **`v1.0` shipped**—tested on your Mac and ready to send to a friend!

### Bonus / Post-v1.0 Ideas (Optional)
- In-game **Level Editor** so you and your friend can build and swap custom levels.
- **Episode 4** bonus island.
- **Speedrun timer** & ghost/replay support.
- Optional **clean-room loader** for players who own the original 1992 DOS data files (never bundled).

---

## 7. IP & Clean-Room Note

The original *Secret Agent* (1992) trademarks, sprites, sounds, and map files belong to Apogee Entertainment / 3D Realms (and *Secret Agent HD* is still commercially sold). To keep this project **100% clean, original, and safe to share with friends**, we will write all code, draw all pixel art, compose/synthesize all audio, and design all 48 levels from scratch as a loving tribute—without copying any copyrighted DOS assets. *(We can also pick a fun original title/codename below, e.g., `Secret Agent: Operation Red Rock` or `Agent 006½: Island Protocol`.)*

---

## 8. Locked-In Decisions ✅

All decisions confirmed before Phase 0 coding:

1. **Tech Stack:** **Option A — `C++17 + raylib + CMake`** (tiny native binaries, zero runtime deps, `find_package` locally + `FetchContent` fallback for automatic Windows builds via GitHub Actions).
2. **Visual & Audio Style:** **Enhanced Retro** (richer palette, `480×270` 16:9 widescreen integer-scaled pixel canvas, spy music + SFX, **plus** toggles for Classic 16-color EGA palette, `4:3` framing, CRT scanlines, and PC-Speaker audio).
3. **Fortress Boss Fights:** **Yes** — add fun, memorable retro boss/escape finales at the end of every episode’s Fortress 16!
4. **Lives System:** **Modern** (unlimited retries from level start, keep your progress) with a **Classic Lives** toggle in settings.
5. **Rollout Pace:** Build the full engine + **Episode 1 (16 levels)** first for a complete, polished playable game ASAP, then expand with **Episodes 2 & 3 (32 more levels)**.
6. **Title & Platforms:**
   - **Title:** ***SAW — Sunila Agent Woman!*** (starring **Sunila**, with a charming **`S-A-W`** 10,000-pt secret letter bonus!).
   - **Targets:** **macOS** (`arm64` `.app`/`.dmg` for you) & **Windows PC** (`x64` `.exe`/`.zip` for Sunila).
