# Mega Man: The Power Battle (CPS-2): progress

## How it is made

- **The ROM set**: `mmancp2u` (CPS-2, USA 951006; a "sample version" by MAME's name for it). Every file's CRC32 is MAME's (`cps2.cpp`,
  `ROM_START( mmancp2u )`). A horizontal picture, three buttons, the graphics in the board's second row of sockets, Capcom's
  sound driver 1.05A (translated, not rewritten).
- **The CPS-1 game's program, moved**: `tools/portmap.py` from `work/megaman` places 26,909 of its 28,076 instructions here (95.8%).
  So the port builds the CPS-1 game's sources (`sources = megaman`), which name their places in the ROM as `At(0x...)`;
  `family.h` has where the 24 of them are here, written by `tools/places.py`, and three facts more: when the board's start is
  over, and where the table of songs is. The work RAM is the same, variable for variable. [The CPS-1 game's
  notes](../megaman/PROGRESS.md) have what is known of the game.
- **Enciphered**: the program's first megabyte reads one way as code and another as data. The tables beside the code (the coin modes,
  the characters' animations, the enemies' routines, the pages of colours, the fights' songs) are read as code (`ProgramOpcodes`), the
  others (the stages, the lists of enemies, the frames, the boxes) as data.
- **Other sets**: `mmancp2ur1` (950926), `mmancp2ur2` (950925) and `rmancp2j` (950922) are other revisions: not taken.

## What differs from the CPS-1 game

- **The settings** are in the settings memory, a record of 48 bytes kept twice (at 00 and 30): 00612C reads it into `FF0E6E`, and
  00617A from there to the variables, by 0010D6. The coin mode, continue and the demo's sound go where the CPS-1's switches put them (`FF8090`
  to `FF8092`), the difficulty to `FF809C` and the time to `FF809D` (`src/board.cpp`). The code that reads three banks of switches is
  still there (00158E), and nothing calls it.
- **The clock** begins at 99, 89, 69 or 59 (0105A4); a new board's is 89.
- **The show** has QSound's notice first (its steps are the CPS-1's, 001B00), and begins at frame 488.
- **Sound**: QSound. The songs have the CPS-1's numbers (01F1CE is given them; the fights' table is at 020A2C); their table is at 9006 of the
  sound program, 1,024 entries.

## What the port adds

What the CPS-1 game's has: free play, straight to the title, start at a boss, the cheats, the music's names, the high scores
kept, score attack, the stage and the model viewers, attract mode by its parts and the hit boxes. The Board page is the test
menu's Configuration, each setting as the board has it unless chosen; the test menu itself shows the board's own.

## Checks

Made on Windows, with the ladder movie's features `free_play,infinite_health,infinite_time,one_hit`:

- `check.sh` over `movies/ladder.txt` (40,000 frames: Bass through the third course, Proto Man through the first and Mega Man
  through the second, each to his ending) and over `movies/versus.txt` (12,000 frames, two players and no cheats): the
  translated code does what the interpreter does, and two runs are alike.
- `check-blocks` over the whole ladder: 252 million of the 68000's blocks and 182 million of the Z80's.
- `check-release` over 50,000 frames.
- `check-rollback`, `check-rewind` and `check-run-ahead` (6,000 frames) and `check-online` (two machines, 3,000 frames, and the
  match replayed): the same.
- `--video check` over both movies and 20,000 frames of the show: every line of the native picture that is compared is the board's.
- `tools/check_model_viewer.sh` with `LEAST=1` (Dr. Wily's machine has one animation): the 24 of 24.
- Features off as a build with no sources (9,000 frames of the show and of the two-player movie, on the interpreter); a save state
  loaded in a program started afresh, and the title skipped or not: the same frames.
- Two players at random in each of the 24 fights, twice, with no 68000 code found that the ladder's entries lack.
- Every Board choice read back from its variable, and the test menu still showing the board's own; the high scores of a session there in
  the next.
- **The CPS-1 game**, whose sources are shared now, against its build before that: byte-identical hash logs over its ladder (50,000 frames),
  its two-player movie, the show, a boss in the model viewer and a start at a boss with the hit boxes.
- Looked at: starts at a boss, stages in the viewer, characters and bosses in the model viewer, a score attack's start, the hit boxes.

## Not checked by a person

- A play from start to end by hand, the sound by ear, the launcher's pages.
- macOS and Linux.
