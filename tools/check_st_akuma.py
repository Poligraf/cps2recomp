#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy. Part of cps2recomp.
"""Super Turbo's Hidden characters, both ways, in a match between two players. Beside the grid: Akuma's place is reached
from each side of it (right of M. Bison, left of Ken) and left again each way, chosen with one button, with two at once or by
the time running out, and by both players (the second in his other colours); and his face is there. Buttons: no face, and the
cursor goes from M. Bison to Ken as on the board, with the three punches still giving Akuma and two buttons an old version."""
import argparse
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
START, LP, MP, HP, LK, RIGHT, LEFT, DOWN, UP = 0x400, 0x10, 0x20, 0x40, 0x100, 1, 2, 4, 8
RYU, KEN, BISON, SAGAT = 0, 4, 8, 9
PLAYERS = (0x844E, 0x884E)  # in work RAM
CHARACTER, COLOURS, OLD, AKUMA = 0x391, 0x3B1, 0x3B6, 0x3BD
FACE = 0xB958, bytes((0x3F, 0xF4, 0x00, 0x18))  # in the video memory: the tile and its palette

# name, the feature's choice, player 1's presses, player 2's (a press every 20 frames from frame 1240; a player 2 starts on
# Ken), frames, and what each player is then: character, colours, old, Akuma
TO_AKUMA = [DOWN, LEFT]
CASES = [
    ('from Ken, one button', 2, TO_AKUMA + [LK], [LP], 1420, (RYU, 0x0A, 0, 1), (KEN, 0, 0, 0)),
    ('from M. Bison', 2, [LEFT, DOWN, RIGHT, LP], [LP], 1420, (RYU, 0x0A, 0, 1), (KEN, 0, 0, 0)),
    ('two buttons at once', 2, TO_AKUMA + [LP | MP], [LP], 1420, (RYU, 0x0A, 0, 1), (KEN, 0, 0, 0)),
    ('three punches there', 2, TO_AKUMA + [LP | MP | HP], [LP], 1420, (RYU, 0x0A, 0, 1), (KEN, 0, 0, 0)),
    ('both players', 2, TO_AKUMA + [LP], [0, 0, 0, LEFT, HP], 1450, (RYU, 0x0A, 0, 1), (RYU, 0x0B, 0, 1)),
    ('left again: right to Ken', 2, TO_AKUMA + [RIGHT, MP], [0, RIGHT, LP], 1420, (KEN, 1, 0, 0), None),
    ('left again: left to M. Bison', 2, TO_AKUMA + [LEFT, MP], [LP], 1420, (BISON, 1, 0, 0), None),
    ('left again: up', 2, TO_AKUMA + [UP, MP], [LP], 1420, (SAGAT, 1, 0, 0), None),
    ('time running out', 2, TO_AKUMA, [LP], 3200, (RYU, None, 0, 1), None),
    ('Buttons: past M. Bison to Ken', 1, [DOWN, LEFT, RIGHT, MP], [RIGHT, LP], 1420, (KEN, 1, 0, 0), None),
    ('Buttons: three punches', 1, [LP | MP | HP], [LP], 1420, (RYU, 0x0A, 0, 1), None),
    ('Beside the grid: Ryu still Ryu', 2, [MP], [LP], 1420, (RYU, 1, 0, 0), None),
    ('Beside the grid: an old version', 2, [DOWN, RIGHT, LP | MP], [LP], 1420, (5, 8, 1, 0), None),
]


def movie(path, one, two):
    rows = {0: (0, 0), 1000: (START, 0), 1006: (0, 0), 1100: (0, START), 1106: (0, 0)}
    for n in range(max(len(one), len(two))):
        rows[1240 + n * 20] = (one[n] if n < len(one) else 0, two[n] if n < len(two) else 0)
        rows[1244 + n * 20] = (0, 0)
    path.write_text(''.join(f'{f} {a:04x} {b:04x}\n' for f, (a, b) in sorted(rows.items())))


def run(args, case):
    name, choice, one, two, frames, *wanted = case
    with tempfile.TemporaryDirectory(prefix='st-akuma-') as tmp:
        work = Path(tmp)
        movie(work / 'input.txt', one, two)
        result = subprocess.run([args.program.resolve(), '--rom', args.rom.resolve(), '--headless', '--frames', str(frames + 1),
                                 '--movie', 'input.txt', '--features', f'free_play,hidden_characters={choice}', '--settings',
                                 'settings.ini', '--eeprom', 'eeprom', '--dump-ram', '1238:grid', '--dump-ram', f'{frames}:end'],
                                cwd=work, capture_output=True, text=True)
        if result.returncode:
            return name, [result.stderr or f'game exited {result.returncode}']
        ram, video = (work / 'end').read_bytes(), (work / 'grid.video').read_bytes()
    wrong = []
    got = [tuple(ram[at + k] for k in (CHARACTER, COLOURS, OLD, AKUMA)) for at in PLAYERS]
    for n in range(2):
        if wanted[n] and any(w is not None and w != g for w, g in zip(wanted[n], got[n])):
            wrong.append(f'player {n + 1} is {got[n]}, expected {wanted[n]}')
    if (video[FACE[0]:FACE[0] + 4] == FACE[1]) != (choice == 2):
        wrong.append('the face is ' + ('not there' if choice == 2 else 'there'))
    return name + f'  {got[0]} {got[1]}', wrong


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--program', type=Path, default=ROOT / 'build/ssf2t/ssf2t')
    parser.add_argument('--rom', type=Path, default=ROOT / 'rom/ssf2t')
    args = parser.parse_args()
    failed = 0
    with ThreadPoolExecutor(4) as pool:
        for name, wrong in pool.map(lambda case: run(args, case), CASES):
            print(f'FAIL {name}: ' + '; '.join(wrong) if wrong else f'PASS {name}')
            failed += bool(wrong)
    raise SystemExit(1 if failed else 0)


if __name__ == '__main__':
    main()
