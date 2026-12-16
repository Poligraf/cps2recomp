# Night Warriors (Japan): progress

*Vampire Hunter: Darkstalkers' Revenge* of 950316 (ROM set `vhuntj`), on the CPS-2 board. Added 2026-12-04, because strygo's English Restoration is made for it.

## What is this game's own

- **The program is the European one with its code moved**: `tools/portmap.py` places 99.7% of its instructions here, and no variable moved. `family.h` is Night Warriors' with a list of the 39 places the sources name that moved.
- **Its sources** are Night Warriors' (`sources = nwarr`).
- **Translated code**: the European entries moved by portmap, then made-up play: 5,761 entries.
- The PalMod colours are in `vphj.09b`.

## The English Restoration (`patched/`)

- `nwarrru`, rc2: text, pictures and a little code. No change is in a place or table the sources name.

## The checks (2026-12-04)

- The game's own set and the English Restoration: `--cpu native` and `--cpu blocks` the same over the ladder (30,000 frames, through
  an ending and the staff roll) and versus (12,000). Nothing of the game's own set is left to the interpreter.
- `--video check` over versus (12,000 frames): nothing drawn differently.
- Online's rollback gives the same game on both. `check_widescreen.sh`: every stage is painted to both ends, and with invisible walls
  the memory is the board's. (On the English Restoration the script ends in FAILED: it counts the instructions the interpreter runs, and
  there the changed ones are.)
- Training, survival and the endless battle start and play on the English Restoration in widescreen.

## Next

- Nobody has played it by hand yet.
- Its stages are not guests in the other games (they are the European set's).
