#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy. Part of cps2recomp.
"""Each game's catalog entry (games/<id>/game.toml) names the board its game.cfg runs it on."""
import pathlib
import re
import sys

NAMES = {"cps1-classic": "cps1", "cps1": "cps1.5", "cps2": "cps2"}  # (game.cfg's board: the catalog's)
wrong = games = 0
for toml in sorted(pathlib.Path(__file__).resolve().parent.parent.glob("games/*/game.toml")):
    cfg = re.search(r"^board\s*=\s*(\S+)", (toml.parent / "game.cfg").read_text(encoding="utf-8"), re.M)
    listed = re.search(r'^board\s*=\s*"([^"]*)"', toml.read_text(encoding="utf-8"), re.M)
    want, have = NAMES.get(cfg.group(1) if cfg else "cps2"), listed.group(1) if listed else None
    games += 1
    if want is None or have != want:
        wrong += 1
        print(f"{toml.parent.name}: game.toml says {have}, game.cfg's board is {want or cfg.group(1)}", file=sys.stderr)
if not wrong:
    print(f"boards: {games} catalog entries name their game.cfg's board")
sys.exit(1 if wrong else 0)
