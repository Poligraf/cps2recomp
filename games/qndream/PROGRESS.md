# Quiz Nanairo Dreams: progress

## How it is made

- **The ROM set**: `qndream` (CPS-2, Japan 960826), the only one there is. Every file's CRC32 is MAME's (`cps2.cpp`, `ROM_START( qndream )`).
  A horizontal picture, QSound driver 1.16b (translated, not rewritten).
- **In the toolkit**: a CPS-2 board with four answer buttons a player and no stick (`board = cps2 answer_buttons`): they are on the lines the
  stick has on the other boards.
- **Not in the port**: the game's words are in Japanese, and are left so.

## What is known of the game (src/qndream.h has the names)

`A5` is `FF8000` everywhere. The program runs up to 16 tasks (records of 20 bytes at `FF0000`): 00036C begins one, 0003F6 lets the others run
until so many frames are over, 0003CA ends one.

- **Settings**: a record kept twice in the settings memory (at 0 and 30). 02FCAC puts it in the game's variables as the board starts: the coin
  mode (12: free play), continue, the demo's sound, the difficulty and the mistakes a player may make.
- **The show** (000CE6 a frame of it): the part is the word at `FFC6CC`, its step `FFC6CE`: 0 the notices, 4 the story, 8 the title, C how to
  play, 10 the ranking.
- **A game** (`FF8280`; 0014DE): what it is doing is the word at `FF8284` (table at 001538): 4 its story, C the board, 14 a meeting, 1C a player's
  continue; `FF8286` and `FF8288` are the parts of that.
- **The year**: the day is the word at `FF8200` (month, day), from April 1 to September 30. Where that is on the board is `FF8360` and `FF8364`.
  The makers' tests could begin at one of fourteen days (00195A): the port's Start in uses the first of each month.
- **The board**: a month's map is 1024 by 512, eight pieces drawn by 00B5E6; it is seen from `FF8B72` and `FF8B76`. The roulette (012638) gives
  the number that takes the players on.
- **A meeting** (0045F0) and its questions (00481E), with a record at `FF8380`: `+17` is where the right answer is (by fours: 0 left, 4 under it, 8
  right, C under that), `+30` how many right answers are still wanted, `+1C` whose meeting it is (table at 0047D6). The clock is a bar of 54 pieces that
  012DF0 makes shorter.
- **The players**: records of 100 bytes at `FF8000` and `FF8100`: `+63` the mistakes left, `+AA` the score (long).
- **The girls**: records with what each player has done for them, `+7A` and `+7C`; 00C3D0 and 00C460 add to it.
- **The ranking**: ten entries of 22 bytes from `FF40B2`.
- **Sound**: music is asked for through 00E8D4. The songs' table is at 9006 of the sound ROM.

## What the port adds

Straight to the title, a start in any month, the cheats, the Board page, the ranking kept, the music's names, and the toolkit's `beat/`: score
attack, attract mode by its parts and the boards' viewer. A viewer's game is begun unseen and goes from its story straight to the month's
board, whose turn then never ends.

## Checks

Made on Windows, with `movies/ladder.txt` (one player through the whole year to an ending, with free play, one right answer enough, infinite
mistakes and the roulette at 6: 88,000 frames) and `movies/versus.txt` (two players at random, no cheats: 14,000 frames):

- `check.sh` over the whole of both: the translated code does what the interpreter does, and two runs are alike.
- `check-blocks` over the whole ladder: 516 million of the 68000's blocks and 310 million of the Z80's.
- `check-release` over 50,000 frames.
- `check-rollback`, `check-rewind` and `check-run-ahead` (6,000 frames) and `check-online` (two copies on one machine, 3,000 frames, and the match
  replayed): the same.
- `--video check` over both movies and 20,000 frames of the show: every line of the native picture that is compared is the board's.
- Features off as a build with no sources (9,000 frames of the show and of the two-player movie, on the interpreter); a save state loaded in a
  program started afresh, and the title skipped or not: the same frames.
- The ranking of a session there in the next; the Board choices read back from their variables.
- Two more whole years by made-up play, each to an ending.
- Looked at: a start in each month, the six boards in the viewer, every part of the show by itself, score attack's start, the right answer's
  frame against the game's own mark.

## Not checked by a person

- A play from start to end by hand, the sound by ear, the launcher's pages. What the songs are called comes from where the program asks for them.
- macOS and Linux.
