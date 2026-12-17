#!/usr/bin/env python3
"""Automated level validator for SAW - Sunila Agent Woman!"""

import glob
import os
import sys
from collections import deque

KEY_TO_DOOR = {"r": "1", "b": "2", "y": "3", "g": "4"}
SOLIDS = set("#=")


def count_components(rows, target):
    h, w = len(rows), len(rows[0])
    seen = set()
    comps = 0
    for y in range(h):
        for x in range(w):
            if rows[y][x] == target and (x, y) not in seen:
                comps += 1
                q = deque([(x, y)])
                seen.add((x, y))
                while q:
                    cx, cy = q.popleft()
                    for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                        nx, ny = cx + dx, cy + dy
                        if 0 <= nx < w and 0 <= ny < h and (nx, ny) not in seen and rows[ny][nx] == target:
                            seen.add((nx, ny))
                            q.append((nx, ny))
    return comps


def validate_file(path):
    errors = []
    warnings = []
    meta = {}
    rows = []
    in_grid = False

    with open(path, "r", encoding="utf-8") as f:
        for raw in f:
            line = raw.rstrip("\r\n")
            if not in_grid:
                s = line.strip()
                if not s or s.startswith(";"):
                    continue
                if s == "---":
                    in_grid = True
                    continue
                if ":" in s:
                    k, v = s.split(":", 1)
                    meta[k.strip()] = v.strip()
            else:
                if not line or line.startswith(";") or line.startswith("*"):
                    continue
                rows.append(line)

    for req in ("NAME", "EPISODE", "NUMBER", "PAR_TIME"):
        if req not in meta:
            errors.append(f"Missing header field: {req}")

    if not rows:
        errors.append("No tile rows found")
        return errors, warnings

    widths = {len(r) for r in rows}
    if len(widths) != 1:
        errors.append(f"Non-uniform row widths: {sorted(widths)}")
        return errors, warnings

    w, h = len(rows[0]), len(rows)
    if set(rows[0]) != {"#"} or set(rows[-1]) != {"#"}:
        errors.append("Top or bottom border is not solid '#'")
    for y, r in enumerate(rows):
        if r[0] != "#" or r[-1] != "#":
            errors.append(f"Row {y} left/right border is not '#'")
            break

    flat = "".join(rows)
    if flat.count("@") != 1:
        errors.append(f"Expected exactly 1 spawn '@', found {flat.count('@')}")

    is_training = os.path.basename(path) == "level_00_test.lvl"
    if not is_training:
        if flat.count("R") < 1 and flat.count("X") < 1:
            errors.append("Missing radar 'R' or boss core 'X'")
        if flat.count("E") < 1:
            errors.append("Missing exit door 'E'")
        if flat.count("D") < 1:
            errors.append("Missing dynamite 'D'")

        for k, d in KEY_TO_DOOR.items():
            dc = count_components(rows, d)
            kc = flat.count(k)
            if kc < dc:
                errors.append(f"Door '{d}' has {dc} locked groups, but only {kc} key '{k}'")

        if "|" in flat:
            if flat.count("T") < 1:
                errors.append("Laser '|' present without terminal 'T'")
            if flat.count("f") < 1:
                errors.append("Laser '|' present without floppy disk 'f'")

        for tp in ("P", "Q"):
            if flat.count(tp) % 2 != 0:
                errors.append(f"Odd number of teleporter '{tp}' pads ({flat.count(tp)})")

        for ch in ("S", "A", "W"):
            if flat.count(ch) != 1:
                warnings.append(f"Expected 1 bonus letter '{ch}', found {flat.count(ch)}")

        # Conservative walk/jump/ladder/teleporter connectivity check (treating doors/lasers/% as passable once keys exist)
        sx, sy = next((x, y) for y in range(h) for x in range(w) if rows[y][x] == "@")
        tps = {"P": [], "Q": []}
        for y in range(h):
            for x in range(w):
                if rows[y][x] in tps:
                    tps[rows[y][x]].append((x, y))

        def open_cell(x, y):
            return 0 <= x < w and 0 <= y < h and rows[y][x] not in SOLIDS

        seen = {(sx, sy)}
        q = deque([(sx, sy)])
        while q:
            cx, cy = q.popleft()
            for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                nx, ny = cx + dx, cy + dy
                if open_cell(nx, ny) and (nx, ny) not in seen:
                    seen.add((nx, ny))
                    q.append((nx, ny))
            # Teleporter jump
            ch = rows[cy][cx]
            if ch in tps:
                for tx, ty in tps[ch]:
                    if (tx, ty) not in seen:
                        seen.add((tx, ty))
                        q.append((tx, ty))

        for y in range(h):
            for x in range(w):
                ch = rows[y][x]
                if ch in "RXEDfTrbygSAW" and (x, y) not in seen:
                    errors.append(f"Unreachable objective '{ch}' at ({x}, {y})")

    return errors, warnings


def main():
    paths = sorted(glob.glob("data/episodes/ep*/*.lvl"))
    if not paths:
        print("No level files found.")
        return 1

    total_err = 0
    for p in paths:
        errs, warns = validate_file(p)
        status = "OK" if not errs else "FAIL"
        print(f"[{status}] {p}")
        for w in warns:
            print(f"  WARN: {w}")
        for e in errs:
            print(f"  ERR:  {e}")
            total_err += 1

    print(f"\nValidated {len(paths)} levels — {total_err} error(s).")
    return 0 if total_err == 0 else 1


if __name__ == "__main__":
    sys.exit(main())
