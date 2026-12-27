# X-Men: Children of the Atom (Japan): progress

The last Japanese release, of 1995-01-05 (ROM set `xmcotaj`), on the CPS-2 board. Added 2026-12-22, because strygo's restorations
are made for it: the [European port](../xmcota/PROGRESS.md)'s sources (`sources = xmcota`) with a `family.h` of its own, as
[X-Men vs. Street Fighter's](../xmvsfj/PROGRESS.md) is.

## What is this game's own

- **The set**: every file's CRC32 is MAME's (`cps2.cpp`, `ROM_START( xmcotaj )`). The program files, the key and a few of the graphics
  and sample files are not the European 950331's.
- **The program is the European one, a little rearranged**: `tools/portmap.py` places 99.6% of its instructions here (given every
  instruction of the European listing, not only its entries: with those alone it lost its way), nearly all at the same
  address; the data after the code is 0x36 lower. The work RAM is the same. `family.h` lists the places the sources name; only the two in
  that data moved.
- **The other sets of that date** (USA, Asia, Europe, Hispanic) differ from Japan's in three words of the program as the game reads
  it: the region (000D26) and the sum that goes with it (000D36, 000D38). They are `other_set`s here, and `online_words` has the
  host send its own, so two players with different sets can play each other.
- **Translated code**: the European entries moved by portmap, then `make explore`: 1,165 entries, 109,471 instructions.
- **The computer's player in the fighting modes**: the fault this set brought to light, in every version's modes, is in the
  European port's [PROGRESS.md](../xmcota/PROGRESS.md) (`ComputerStep`).

## The restorations (`patched/`)

- `xmcotare` (USA, in English) and `xmcotarej` (Japan), rc1: text and pictures, the code that lays the text out, and the
  character screen's part that let a defeated Akuma player back in without Magneto. 19 and 7 of the translated instructions are
  changed and run by the interpreter; none is at a place a feature hooks. The characters and colours are the game's own.
- Their pictures leave the hidden characters' tiles alone.

## The checks (2026-12-22)

- This set and both restorations: `--cpu native` and `--cpu blocks` the same over the ladder (40,000 frames, its ending too), versus
  (12,000), made-up play (20,000), the attract show (12,000) and the modes (6,000 each: survival, endless, ring out, versus the
  computer, training); `--video check` over the ladder and versus; online's rollback. This set leaves nothing to the interpreter.
- The USA, Asia, European and Hispanic sets over versus (6,000).
- Online over a poor connection: this set with itself, with the USA set joining, and the English restoration.
- Every stage painted to both ends in widescreen; the hidden characters (`tools/check_xmcota_hidden.py`); the test menu.
- The European game plays as it did before its sources were shared: the same hash logs as main's over the ladder and versus.

## Next

- Nobody has played it by hand yet.
- Its stages are not guests in the other games (they are the European set's).
- The European set has no `online_words`: it and its Hispanic and Brazilian sets have not been tried against each other online.
