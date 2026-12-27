# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy. Part of cps2recomp.
# samples.py GAME SET... OUT : a game's samples (games/GAME/game.cfg's `samples`) as the chip reads them, from the folders or
# zips the set is in: a CPS-2's words are low byte first, a CPS-1's bytes as they are
import os, re, sys, zipfile, zlib
cfg = open(f'games/{sys.argv[1]}/game.cfg').read()
def value(name):
    m = re.search(rf'^{name}\s*=\s*(.*)$', cfg, re.M)
    return m.group(1) if m else ''
files = {}
for place in sys.argv[2:-1]:
    if os.path.isdir(place):
        for name in os.listdir(place):
            if os.path.isfile(f'{place}/{name}'):
                data = open(f'{place}/{name}', 'rb').read()
                files[zlib.crc32(data)] = data
    else:
        with zipfile.ZipFile(place) as z:
            for e in z.infolist():
                files[e.CRC] = z.read(e)
with open(sys.argv[-1], 'wb') as out:
    for word in value('samples').split():
        data = bytearray(files[int(re.split('[:/]', word)[1], 16)])
        if not value('board').startswith('cps1'):
            data[::2], data[1::2] = data[1::2], data[::2]
        out.write(data)
