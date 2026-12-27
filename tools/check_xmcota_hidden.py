#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy. Part of cps2recomp.
"""X-Men: Children of the Atom's Hidden characters, both ways. Beside the grid: the row of Juggernaut, Magneto and Akuma is
there in place of VS, is reached from the grid's bottom row (diagonals too), goes round, and is left upwards; each is
taken with one button by either player, or by the time running out, and Start held still works. Hold Start: no row, VS where the
board has it, and down from the bottom row goes nowhere. Off: the same, and Start held gives nobody."""
import argparse
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
START, LP, MP, HP, LK, RIGHT, LEFT, DOWN, UP = 0x400, 0x10, 0x20, 0x40, 0x100, 1, 2, 4, 8
WOLVERINE, PSYLOCKE, COLOSSUS = 0x00, 0x02, 0x04
JUGGERNAUT, MAGNETO, AKUMA = 0x14, 0x16, 0x18
CHARACTERS, STILL_CHOOSING = (0x4050, 0x4450), 0x4912  # in work RAM
ROW = 0xC398 - 0x40  # in the video memory: the first tile of the row (VS begins a tile further on)

# name, the feature's choice, player 1's presses, player 2's (every 20 frames from 2560; they start on Wolverine and on
# Psylocke, right under), frames, who each is then (None: still choosing, or not looked at)
CASES = [
    ('Magneto, and Juggernaut', 2, [DOWN, DOWN, LP], [DOWN, LEFT, LK], 2660, MAGNETO, JUGGERNAUT),
    ('Akuma for both', 2, [DOWN, DOWN, RIGHT, MP], [DOWN, RIGHT, HP], 2660, AKUMA, AKUMA),
    ('diagonals down', 2, [DOWN, DOWN | RIGHT, LP], [DOWN | LEFT, LP], 2660, AKUMA, JUGGERNAUT),
    ('round the row', 2, [DOWN, DOWN, LEFT, LEFT, LP], [DOWN, RIGHT, RIGHT, LP], 2680, AKUMA, JUGGERNAUT),
    ('up again', 2, [DOWN, DOWN, UP, UP, LP], [DOWN, UP | LEFT, LP], 2680, WOLVERINE, COLOSSUS),
    ('down in the row stays', 2, [DOWN, DOWN, DOWN, LP], [DOWN, DOWN | LEFT, LP], 2660, MAGNETO, MAGNETO),
    ('the grid as it was', 2, [LP], [LP], 2620, WOLVERINE, PSYLOCKE),
    ('time running out', 2, [DOWN, DOWN], [DOWN, RIGHT], 4600, MAGNETO, AKUMA),
    ('Beside the grid, Start held', 2, [START | HP], [START | MP], 2620, AKUMA, MAGNETO),
    ('Hold Start', 1, [START | LP], [START | HP], 2620, JUGGERNAUT, AKUMA),
    ('Hold Start: no row', 1, [DOWN, DOWN, LP], [DOWN, LP], 2660, PSYLOCKE, PSYLOCKE),
    ('Off', 0, [START | LP], [DOWN, LP], 2660, WOLVERINE, PSYLOCKE),
]


def movie(path, one, two):
    rows = {0: (0, 0), 2300: (START, 0), 2306: (0, 0), 2400: (0, START), 2406: (0, 0)}
    for n in range(max(len(one), len(two))):
        rows[2560 + n * 20] = (one[n] if n < len(one) else 0, two[n] if n < len(two) else 0)
        rows[2564 + n * 20] = (0, 0)
    path.write_text(''.join(f'{f} {a:04x} {b:04x}\n' for f, (a, b) in sorted(rows.items())))


def run(args, case):
    name, choice, one, two, frames, *wanted = case
    with tempfile.TemporaryDirectory(prefix='xmcota-hidden-') as tmp:
        work = Path(tmp)
        movie(work / 'input.txt', one, two)
        result = subprocess.run([args.program.resolve(), '--rom', args.rom.resolve(), '--headless', '--frames', str(frames + 1),
                                 '--movie', 'input.txt', '--features', f'free_play,hidden_characters={choice}', '--settings',
                                 'settings.ini', '--eeprom', 'eeprom', '--dump-ram', '2550:grid', '--dump-ram', f'{frames}:end'],
                                cwd=work, capture_output=True, text=True)
        if result.returncode:
            return name, [result.stderr or f'game exited {result.returncode}']
        ram, video = (work / 'end').read_bytes(), (work / 'grid.video').read_bytes()
    wrong = []
    got = [int.from_bytes(ram[at:at + 2], 'big') for at in CHARACTERS]
    for n in range(2):
        if got[n] != wanted[n]:
            wrong.append(f'player {n + 1} is {got[n]:02X}, expected {wanted[n]:02X}')
    if ram[STILL_CHOOSING] & 3:
        wrong.append(f'still choosing: {ram[STILL_CHOOSING]:02X}')
    tiles = [int.from_bytes(video[ROW + x * 0x40:ROW + x * 0x40 + 2], 'big') for x in range(6)]
    row = [0x67E8, 0x67E9, 0x67EA, 0x67EB, 0xFB68, 0xFB69] if choice == 2 else [0x6000, 0x618C, 0x618D, 0x618E, 0x618F, 0x6000]
    if tiles != row:
        wrong.append('the row is ' + ' '.join(f'{t:04X}' for t in tiles))
    return f'{name}  {got[0]:02X} {got[1]:02X}', wrong


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--program', type=Path, default=ROOT / 'build/xmcota/xmcota')
    parser.add_argument('--rom', type=Path, default=ROOT / 'rom/xmcota')
    args = parser.parse_args()
    failed = 0
    with ThreadPoolExecutor(4) as pool:
        for name, wrong in pool.map(lambda case: run(args, case), CASES):
            print(f'FAIL {name}: ' + '; '.join(wrong) if wrong else f'PASS {name}')
            failed += bool(wrong)
    raise SystemExit(1 if failed else 0)


if __name__ == '__main__':
    main()
