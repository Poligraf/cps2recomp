# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Tommy McLeroy. Part of cps2recomp.
# cut.py LOG SAMPLES OUT : a log from the start of a game without its silences: until the first voice is given a volume, no
# more than 40 samples between two writes; then SAMPLES as they were
import sys
lines = open(sys.argv[1]).read().split('\n')[:-1]
loud = next((i for i, l in enumerate(lines) if l[0] != '.' and int(l[:2], 16) < 0x80 and int(l[:2], 16) & 7 == 6 and l[3:] != '0000'), 0)
out, run, n = [], 0, 0
for i, l in enumerate(lines):
    run = run + 1 if l == '.' else 0
    if i >= loud:
        n += l == '.'
        if n > int(sys.argv[2]): break
    elif run > 40: continue
    out.append(l)
open(sys.argv[3], 'w').write('\n'.join(out) + '\n')
