#!/usr/bin/env python3
"""Generates all 32 handcrafted levels for Episode 2 (Kill Again Island) & Episode 3 (Dr. No Body)."""

import os
from build_ep1_levels import Canvas, build_layered


def make_decks(ep, num, name, par, w, enemies, has_boots=False, has_glasses=False,
               lava_count=3, use_green_key=False, cams=()):
    """Escalated 4-deck industrial/citadel installation with ladders, doors, laser & secret wall."""
    h = 22
    floors = [
        (1, w - 2, 16, "="), (1, w - 2, 11, "="), (1, w - 2, 6, "="),
    ]
    ladders = [
        (5, 6, 19), (w // 4 + 2, 11, 19), (w // 2, 6, 15),
        ((3 * w) // 4 - 2, 11, 19), (w - 6, 6, 19),
    ]
    wx1 = w // 3
    wx2 = (2 * w) // 3
    walls = [
        (wx1, 17, 19, "#"), (wx2, 17, 19, "#"),
        (wx1 + 2, 12, 15, "#"), (wx2 - 2, 1, 5, "#"),
    ]
    hazards = []
    step = (w - 16) // max(1, lava_count)
    for i in range(lava_count):
        lx = 10 + i * step
        hazards.append((lx, min(lx + 2, w - 8), 20, "~"))
    hazards.append((wx1 - 5, wx1 - 4, 15, "^"))

    e0, e1, e2, e3, e4, e5 = (enemies * 2)[:6]
    items = [
        (3, 19, "@"), (7, 19, "a"), (9, 19, "S"),
        (13, 19, e0), (wx1 - 2, 19, "b"),
        (wx1, 18, "2"), (wx1, 19, "2"),
        (wx1 + 3, 19, e1), (wx1 + 5, 19, "O"), (wx2 - 3, 19, "r"),
        (wx2, 18, "1"), (wx2, 19, "1"),
        (wx2 + 4, 19, "D"), (w - 4, 19, "E"),
        # Deck 2
        (9, 15, "m"), (wx1 - 7, 15, e2), (wx1, 15, "f"),
        (wx1 + 2, 14, "4" if use_green_key else "3"),
        (wx1 + 2, 15, "4" if use_green_key else "3"),
        (wx1 + 6, 15, e3), (wx1 + 8, 15, "O"), (w // 2 + 4, 15, "a"), (w - 9, 15, "+"),
        # Deck 3
        (9, 10, "w"), (w // 4, 10, e4), (w // 2 - 4, 10, "A"),
        (w // 2 + 4, 10, "g" if use_green_key else "y"),
        ((3 * w) // 4, 10, "T"), (w - 9, 10, "a"),
        # Deck 4 (Radar)
        (10, 5, "$"), (w // 3, 5, e5), (w // 3 + 2, 5, "O"), (w // 2 + 3, 5, "m"),
        (wx2 - 2, 4, "|"), (wx2 - 2, 5, "|"),
        (wx2 + 4, 5, e0), (w - 9, 5, "R"), (w - 4, 5, "a"),
        # Secret wall holding W & $
        (wx2 - 2, 2, "%"), (wx2 - 2, 3, "%"), (wx2, 3, "W"), (wx2 + 2, 3, "$"),
    ]
    if has_boots:
        items.append((11, 15, "u"))
    if has_glasses:
        items.append((11, 10, "i"))
    for cx in cams:
        items.append((cx, 1, "Y"))

    c = build_layered(w, h, floors, ladders, walls, items, hazards)
    c.write(f"data/episodes/ep{ep}/level_{num:02d}.lvl", name, ep, num, par)


def make_canyon(ep, num, name, par, enemies, cams=()):
    """Crumbling & invisible bridge gauntlet over wide molten lava/plasma pools."""
    w, h = 60, 22
    floors = [
        (1, 14, 15, "="), (22, 36, 15, "="), (44, 58, 15, "="),
        (15, 21, 15, "v"), (37, 43, 15, "v"),
        (1, 18, 10, "="), (26, 38, 10, "="), (46, 58, 10, "="),
        (19, 25, 10, "?"), (39, 45, 10, "?"),
        (8, 52, 5, "-"),
    ]
    ladders = [(4, 5, 19), (29, 5, 19), (55, 5, 19)]
    walls = [(16, 16, 19, "#"), (42, 16, 19, "#"), (48, 6, 9, "#")]
    hazards = [(10, 14, 20, "~"), (20, 26, 20, "~"), (33, 39, 20, "~"), (46, 51, 20, "~")]
    e0, e1, e2, e3 = (enemies * 2)[:4]
    items = [
        (3, 14, "@"), (6, 14, "a"), (8, 14, "i"), (11, 14, "S"),
        (25, 14, e0), (27, 14, "O"), (33, 14, "b"), (35, 14, "m"),
        (47, 14, e1), (50, 14, "f"), (52, 14, "a"),
        (8, 9, "w"), (13, 9, e2), (16, 9, "+"),
        (28, 9, "A"), (33, 9, "T"), (36, 9, "a"),
        (48, 8, "|"), (48, 9, "|"), (51, 9, "R"), (53, 9, "$"),
        (14, 4, "$"), (24, 4, "u"), (36, 4, "m"), (46, 4, "a"),
        (7, 19, "O"), (8, 19, e3),
        (16, 18, "%"), (16, 19, "%"), (18, 19, "W"), (19, 19, "$"),
        (40, 19, "D"), (42, 18, "2"), (42, 19, "2"), (53, 19, "E"),
    ]
    for cx in cams:
        items.append((cx, 1, "Y"))
    c = build_layered(w, h, floors, ladders, walls, items, hazards)
    c.write(f"data/episodes/ep{ep}/level_{num:02d}.lvl", name, ep, num, par)


def make_tower(ep, num, name, par, enemies, cams=()):
    """Tall 46x28 vertical climb with Speed Boots, lasers, and zigzag shafts."""
    w, h = 46, 28
    floors = [(1, 44, y, "=") for y in (22, 18, 14, 10, 6)]
    ladders = [
        (6, 22, 25), (38, 18, 21), (8, 14, 17), (36, 10, 13), (10, 6, 9), (22, 6, 25),
    ]
    walls = [
        (16, 23, 25, "#"), (30, 19, 21, "#"), (18, 15, 17, "#"),
        (30, 11, 13, "#"), (28, 1, 5, "#"),
    ]
    hazards = [(12, 13, 25, "^"), (33, 34, 21, "^"), (14, 15, 13, "^"), (18, 20, 26, "~")]
    e0, e1, e2, e3 = (enemies * 2)[:4]
    items = [
        (3, 25, "@"), (8, 25, "a"), (10, 25, "u"), (14, 25, "S"),
        (16, 24, "%"), (16, 25, "%"), (18, 25, "W"), (20, 25, "$"),
        (29, 25, e0), (31, 25, "O"), (35, 25, "b"), (40, 25, "m"),
        (12, 21, e1), (26, 21, "w"), (30, 20, "2"), (30, 21, "2"), (34, 21, "a"),
        (18, 16, "1"), (18, 17, "1"), (12, 17, "D"), (14, 17, "+"),
        (26, 17, e2), (34, 17, "f"), (36, 17, "a"),
        (16, 13, "r"), (26, 13, e3), (30, 12, "|"), (30, 13, "|"), (34, 13, "$"),
        (15, 9, "A"), (26, 9, "T"), (32, 9, e1), (38, 9, "+"),
        (14, 5, "w"), (28, 4, "|"), (28, 5, "|"), (34, 5, "R"), (40, 5, "E"),
    ]
    for cx in cams:
        items.append((cx, 1, "Y"))
    c = build_layered(w, h, floors, ladders, walls, items, hazards)
    c.write(f"data/episodes/ep{ep}/level_{num:02d}.lvl", name, ep, num, par)


def make_telehub(ep, num, name, par, h, enemies, cams=()):
    """3-wing teleporter-linked spire (P and Q pairs)."""
    w = 50
    floors = [(1, w - 2, y, "=") for y in range(h - 7, 4, -5)]
    ladders = [(6, 5, h - 3), (24, 5, h - 3), (43, 5, h - 3)]
    walls = [(16, 1, h - 3, "#"), (33, 1, h - 3, "#")]
    hazards = [(10, 11, h - 3, "^"), (38, 39, h - 3, "^")]
    e0, e1, e2, e3 = (enemies * 2)[:4]
    y0 = h - 3
    items = [
        # Left wing
        (3, y0, "@"), (8, y0, "a"), (12, y0, "S"), (14, y0, "P"),
        (10, y0 - 5, e0), (13, y0 - 5, "b"),
        (10, 4, "T"), (13, 4, "m"),
        # Center wing
        (18, y0, "P"), (21, y0, e1), (27, y0, "f"), (31, y0, "Q"),
        (20, y0 - 5, e2), (22, y0 - 5, "O"), (28, y0 - 5, "a"),
        (20, 4, "A"), (28, 4, "r"), (30, 4, "+"),
        # Right wing
        (35, y0, "Q"), (37, y0, "a"), (41, y0, "D"), (46, y0, "E"),
        (36, y0 - 5, e3), (40, y0 - 5, "w"),
        (33, 3, "|"), (33, 4, "|"), (39, 4, "R"), (45, 4, "$"),
        # Doors & secret
        (16, y0 - 6, "2"), (16, y0 - 5, "2"),
        (33, y0 - 6, "1"), (33, y0 - 5, "1"),
        (16, y0 - 11, "%"), (16, y0 - 10, "%"), (14, y0 - 10, "W"), (12, y0 - 10, "$"),
    ]
    if h >= 24:
        items.extend([(10, y0 - 10, "+"), (28, y0 - 10, "a"), (39, y0 - 10, e1)])
    for cx in cams:
        items.append((cx, 1, "Y"))
    c = build_layered(w, h, floors, ladders, walls, items, hazards)
    c.write(f"data/episodes/ep{ep}/level_{num:02d}.lvl", name, ep, num, par)


def make_vault_maze(ep, num, name, par, enemies, has_glasses=False, has_boots=False):
    """4-chamber secret-wall & 3/4-keycard bunker gauntlet."""
    w, h = 58, 20
    floors = [(1, 56, 14, "="), (1, 56, 9, "="), (6, 52, 5, "-")]
    ladders = [(4, 5, 17), (18, 9, 17), (29, 5, 13), (40, 9, 17), (54, 5, 17)]
    walls = [
        (14, 10, 17, "#"), (24, 10, 17, "#"), (36, 10, 17, "#"), (48, 10, 17, "#"),
        (38, 1, 8, "#"),
    ]
    hazards = [(9, 10, 17, "^"), (31, 32, 18, "~")]
    e0, e1, e2, e3 = (enemies * 2)[:4]
    items = [
        (3, 17, "@"), (6, 17, "a"), (12, 17, "S"),
        (14, 16, "2"), (14, 17, "2"), (16, 17, e0), (20, 17, "O"), (22, 17, "y"),
        (24, 16, "3"), (24, 17, "3"), (27, 17, e1), (34, 17, "g"),
        (36, 16, "4"), (36, 17, "4"), (39, 17, "D"), (44, 17, "a"), (46, 17, "O"),
        (48, 16, "1"), (48, 17, "1"), (52, 17, "E"),
        (8, 13, e2), (12, 13, "b"),
        (14, 12, "%"), (14, 13, "%"), (20, 13, "f"), (22, 13, "m"),
        (24, 12, "%"), (24, 13, "%"), (27, 13, e3), (33, 13, "r"),
        (36, 12, "%"), (36, 13, "%"), (42, 13, "+"), (46, 13, "$"),
        (48, 12, "|"), (48, 13, "|"), (52, 13, "a"),
        (10, 8, "w"), (20, 8, e1), (26, 8, "A"), (32, 8, "T"), (36, 8, "+"),
        (38, 7, "|"), (38, 8, "|"), (44, 8, e0), (46, 8, "O"), (50, 8, "R"),
        (38, 3, "%"), (38, 4, "%"), (41, 4, "W"), (44, 4, "$"),
    ]
    if has_glasses:
        items.append((7, 13, "i"))
    if has_boots:
        items.append((10, 13, "u"))
    c = build_layered(w, h, floors, ladders, walls, items, hazards)
    c.write(f"data/episodes/ep{ep}/level_{num:02d}.lvl", name, ep, num, par)


def make_fortress(ep, name, par):
    """Grand Fortress 16 with multi-wing breach, Boss Core Arena, and self-destruct escape!"""
    w = 66 if ep == 3 else 64
    h = 22
    c = Canvas(w, h)
    c.hline(1, w - 2, 20, "=")
    # Left wing
    c.hline(1, 30, 15, "=")
    c.hline(1, 30, 10, "=")
    c.hline(1, 30, 5, "=")
    c.ladder(5, 5, 19)
    c.ladder(17, 10, 19)
    c.ladder(27, 5, 14)
    c.vline(13, 16, 19, "#")
    c.door(13, 19, "2", 2)
    c.vline(22, 11, 14, "#")
    c.door(22, 14, "3", 2)
    c.vline(13, 6, 9, "#")
    c.door(13, 9, "1", 2)
    # Bulkhead
    c.vline(31, 1, 19, "#")
    c.put(31, 18, "|")
    c.put(31, 19, "|")
    c.put(31, 8, "%")
    c.put(31, 9, "%")

    # Boss Arena
    c.hline(34, 41, 16, "-")
    c.hline(w - 17, w - 10, 16, "-")
    c.hline(39, w - 15, 12, "-")
    c.hline(34, 40, 8, "-")
    c.hline(w - 16, w - 10, 8, "-")
    c.ladder(34, 16, 19)
    c.ladder(w - 10, 16, 19)

    # Extraction bay
    c.vline(w - 8, 1, 16, "#")
    c.hline(w - 8, w - 2, 16, "#")

    # Hazards
    c.hline(19, 20, 19, "^")
    c.hline(42, w - 18, 20, "~")

    for x, y, ch in [
        (3, 19, "@"), (7, 19, "a"), (9, 19, "S"), (11, 19, "u"),
        (8, 14, "i" if ep == 3 else "m"), (10, 14, "O"), (11, 14, "B"), (14, 14, "b"),
        (16, 19, "a"), (23, 19, "N"), (26, 19, "y"), (28, 19, "+"),
        (24, 14, "K"), (25, 14, "O"), (29, 14, "r"),
        (8, 9, "f"), (10, 9, "a"), (15, 9, "B"), (20, 9, "A"), (24, 9, "T"), (29, 9, "+"),
        (10, 4, "w"), (16, 4, "$"), (22, 4, "a"), (14, 1, "Y"), (24, 1, "Y"),
        (33, 9, "W"), (33, 7, "$"),
        # Generous arena ammo & medkits for the big 16/20 HP boss battle!
        (36, 15, "a"), (38, 15, "a"), (w - 12, 15, "a"), (w - 14, 15, "a"),
        ((39 + w - 15) // 2, 11, "+"),
        (36, 7, "+"), (w - 12, 7, "+"), (40, 7, "a"),
        ((34 + w - 10) // 2, 9, "X"),
        (w - 6, 19, "D"), (w - 3, 19, "E"),
    ]:
        c.put(x, y, ch)
    c.write(f"data/episodes/ep{ep}/level_16_fortress.lvl", name, ep, 16, par)


def main():
    # --- EPISODE 2: KILL AGAIN ISLAND ---
    make_decks(2, 1, "ASH LANDING", 130, 56, ["G", "K", "C", "G", "B", "K"], lava_count=2, cams=(22,))
    make_decks(2, 2, "SLAG PIT", 135, 58, ["K", "B", "G", "C", "K", "N"], has_boots=True, lava_count=3)
    make_canyon(2, 3, "CINDER RIDGE", 140, ["K", "N", "G", "B"], cams=(18, 42))
    make_decks(2, 4, "SMELTER BAY", 140, 56, ["C", "B", "K", "N", "G", "B"], lava_count=3, use_green_key=True)
    make_decks(2, 5, "FORGE CORE", 145, 58, ["K", "K", "B", "N", "B", "K"], has_glasses=True, cams=(12, 30, 48))
    make_tower(2, 6, "CALDERA SPIRE", 150, ["N", "K", "B", "C"], cams=(20,))
    make_vault_maze(2, 7, "EMBER DEPOT", 145, ["B", "K", "G", "N"], has_boots=True)
    make_canyon(2, 8, "MAGMA BRIDGE", 150, ["N", "B", "C", "K"], cams=(14, 30, 46))
    make_telehub(2, 9, "THERMAL HUB", 150, 22, ["K", "B", "N", "C"], cams=(24,))
    make_canyon(2, 10, "LAVA WORKS", 155, ["B", "B", "K", "N"], cams=(16, 44))
    make_decks(2, 11, "FLAME CORRIDOR", 155, 60, ["K", "B", "K", "N", "B", "C"], has_glasses=True, cams=(14, 28, 42))
    make_vault_maze(2, 12, "OBSIDIAN DOJO", 155, ["N", "C", "N", "B"], has_boots=True)
    make_vault_maze(2, 13, "IRON FOUNDRY", 160, ["B", "B", "K", "N"], has_glasses=True)
    make_telehub(2, 14, "VENT SHAFT", 160, 26, ["B", "N", "K", "B"], cams=(12, 24))
    make_decks(2, 15, "CRATER GATE", 170, 60, ["B", "N", "K", "B", "N", "K"], has_boots=True, has_glasses=True, lava_count=4, use_green_key=True, cams=(14, 30, 46))
    make_fortress(2, "MAGMA CITADEL", 230)

    # --- EPISODE 3: DR. NO BODY ---
    make_decks(3, 1, "MIDNIGHT PIER", 140, 58, ["K", "N", "C", "B", "K", "N"], has_boots=True, lava_count=3, cams=(20,))
    make_vault_maze(3, 2, "NEON CHECKPOINT", 145, ["K", "B", "N", "C"], has_glasses=True)
    make_canyon(3, 3, "PLASMA RIDGE", 150, ["N", "K", "B", "N"], cams=(14, 30, 46))
    make_decks(3, 4, "VAULT SECTOR", 150, 58, ["B", "K", "N", "B", "C", "K"], use_green_key=True, cams=(16, 40))
    make_decks(3, 5, "CYBER LAB", 155, 60, ["K", "B", "K", "N", "B", "N"], has_glasses=True, cams=(12, 26, 40, 50))
    make_tower(3, 6, "ECLIPSE TOWER", 160, ["N", "B", "K", "N"], cams=(16, 32))
    make_vault_maze(3, 7, "WARHEAD BAY", 155, ["B", "B", "N", "K"], has_boots=True)
    make_canyon(3, 8, "PHANTOM WALK", 160, ["N", "B", "N", "K"], cams=(12, 28, 44))
    make_telehub(3, 9, "WARP NEXUS", 160, 22, ["B", "N", "K", "B"], cams=(12, 24))
    make_canyon(3, 10, "REACTOR RING", 165, ["B", "N", "B", "K"], cams=(16, 32, 48))
    make_decks(3, 11, "OPTIC GAUNTLET", 165, 60, ["K", "K", "B", "N", "K", "B"], has_glasses=True, cams=(10, 22, 34, 46))
    make_vault_maze(3, 12, "SPECTER SANCTUM", 165, ["N", "N", "C", "B"], has_boots=True, has_glasses=True)
    make_vault_maze(3, 13, "MECH HANGAR", 170, ["B", "B", "B", "K"], has_boots=True)
    make_telehub(3, 14, "VOID ELEVATOR", 170, 26, ["N", "B", "K", "N"], cams=(12, 24, 38))
    make_decks(3, 15, "INNER SANCTUM", 180, 62, ["B", "N", "K", "B", "N", "B"], has_boots=True, has_glasses=True, lava_count=4, use_green_key=True, cams=(12, 24, 36, 48))
    make_fortress(3, "OMEGA CITADEL", 250)

    print("Generated all 32 levels for Episodes 2 and 3 successfully.")


if __name__ == "__main__":
    main()
