# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy. Part of cps2recomp.
# compare.py DSP OURS NAME : how many samples differ, where first, by how much, at the best shift of a few samples
import sys
a, b = ([tuple(int(x) for x in l.split()) for l in open(f)] for f in sys.argv[1:3])
def look(s):
    d = [i for i in range(8, min(len(a), len(b)) - 8) if a[i + s] != b[i]]
    return len(d), s, d
n, s, d = min((look(s) for s in range(-6, 7)), key=lambda x: (x[0], abs(x[1])))
most = max((abs(a[i + s][c] - b[i][c]) for i in d for c in (0, 1)), default=0)
big = sum(1 for i in d if max(abs(a[i + s][c] - b[i][c]) for c in (0, 1)) > 1)
print(f"{sys.argv[3]}: {len(a)} samples ({sum(1 for x in a if x != (0, 0))} not silent, loudest {max(abs(c) for x in a for c in x)}), shift {s}: {n} differ" + (f", first {d[0]}, by at most {most}, {big} by more than 1" if d else ""))
