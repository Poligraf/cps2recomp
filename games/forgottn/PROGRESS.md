# Forgotten Worlds: progress

## How it is made

- **The ROM set**: `forgottn` (CPS-1, World, the newer set). Every file's CRC32 is MAME's (`cps1.cpp`, `ROM_START( forgottn )`), and
  so are the board's facts: the first CPS-1, its 68000 at 10 MHz, a CPS-B-01, the graphics PAL's ranges (LW621), the DIP switches,
  the counters of the two sticks on the B-board, and where the stars are in the graphics. A horizontal picture (`ROT0`),
  Capcom's sound driver (translated, not rewritten).
- **Other sets**: `forgottna` differs in one byte (00CDA9, a tile in one of the title's pictures) and `forgottnuaa` in that one and
  another (00116D, which warning the board starts with, a number in an instruction: `src/game.cpp`, `TextAsked`), so both are
  `other_set`s and those two words the `online_words`. Their graphics are the same in larger chips: this set's are read. The later
  USA sets (`forgottnu`, `-ue`, `-uc`, `-ua`), the prototype (`forgottnj`) and *Lost Worlds* (`lostwrld`, `lostwrldo`) are other
  revisions, their code moved: not taken.

## What the board needed of the toolkit

The first game on the board to have them, so they are the toolkit's now ([docs/TOOLKIT.md](../../docs/TOOLKIT.md)):

- **The stars** (`stars=` on the board's line): two fields behind every layer, each a list of columns with a star or none, scrolled by
  the CPS-A's registers 18 to 1E, drawn where nothing else is, and twinkling by going round their colours every 16 frames.
- **The sticks' counters** (`dial`): each player's a count of 12 bits at 800052 and 80005A, set to 0 by the game after every read;
  the port turns it with two buttons (`Machine::dialStep`), and a game's sources may too (`Machine::dialTurn`).
- **Graphics files two bytes wide in a row of byte-wide ones** (`/w`).

## What is known of the game (src/forgottn.h has the names)

`A5 = FF8000`. The game runs its parts as tasks (16 records of `10` bytes at A5; trap 0 begins one, 1 ends it, 2 ends another, 3 waits):
the show 00215E, the title with a credit in 001E78, a game 0034B0, who joins it 01351A, its end 0138FC.

- **The show**: `FFB20A` is 0 as it starts and 2 as it goes round, `FFB20E` its part (0 the title, 2 and 4 the demonstrations).
- **Credits**: the word at `FFB262`, 9 at the most. The switches are read in every blank (0011E8), so the Board page's count at once.
- **A game**: `FFB28C` is set as a credit brings the title up, and the title's task ends as the opening scene is over; `FFB289` has
  who plays, a bit each. `FFB200` is its step (0034E8's table): 0 and 2 it is set up, 4 a stage is played, 6 between two, 8 to C
  the shop. `FFB2B2` is the stage, 0 to 8.
- **The bosses**, as the shops and the story call them: Paramecium, the Dust Dragon, the God of War, God Rah, Centipede,
  Tutankhamen, Iceman, Laidin and Whodin (the gods of thunder and wind), and Bios.
- **Objects**: one shape for all, `50` bytes: `+00` state, `+06`/`+0A` place (up is more), `+0E` the frame shown, `+12`/`+16` the
  next one and when, `+1F` kind (a player's number), `+3A` an enemy's strength. The players are at `FFB342` and `FFB392`, their
  satellites at `FFCEE2` and `FFCF32`, the enemies 66 from `FFBA42`, their shots 32 from `FFCF82`.
- **A player's aim** is the word at `+28`: a turn is `800`, 0 to the right, clockwise. In every frame what his stick's counter read is
  added to it (008B28), and he is drawn and fires in 32 steps of it. In the demonstrations, which are played from a record of
  someone's hands, the stick is turned by 5 to 8 counts a frame, 40 at the most: the turn buttons' 32 is a quick hand.
- **Vitality**: the byte at `FF9035` (`+20` for player 2), eight a bar, with the number of bars before it; a hit takes `10`. The zenny
  are BCD longs at `FFE192`, the scores at `FFB2B6`, the ranking ten entries of 8 bytes from `FFE142`.
- **The hit tests**: a player is a point, tested against an object's box by its kind (00672C, the table at 00677A); an enemy the same
  against the players' shots, points too (006CBA, 006D00). The large bosses have tests of their own. Bios's strength is a
  word of his own (`+4A`): he comes off his throne once the guns on the walls are gone.
- **Drawing**: everything is drawn from its frame alone (004800): how many tiles, how they are laid out (by the offsets at 004BC4),
  the colours, the tiles. The objects' colours are `400` bytes a stage from 054C00.
- **Sound**: two tables of songs, in the two banks (0DD0 and 8000). The music is the numbers below `20`, with a routine each from
  000D34; the stages' are the table at 00354C.

## What the port adds

Free play (the board has none: a credit is put in as Start is pressed), straight to the title, start at a stage (put in where a
game sets its first, 00352A), the right stick, the turning speed, the cheats, the Board page, the music's names, the ranking
kept, and the shooters' modes of the toolkit's `shmup/`: training mode, score attack, caravan, boss rush, the stage viewer,
attract mode by its parts, the hit boxes. The model viewer is new for shooters (`shmup/model.cpp`): any game of theirs can have it.

**The right stick** goes in six bits of a player's controls that the board has no button for, so movies, rewind and online play
carry it. The port turns the player's counter toward where the stick points, 128 counts a frame at the most.

In the **model viewer** everything is shown in player 1's object, which the game goes on drawing: an enemy's frames are put there,
with its own stage's colours over the ones behind. The stage is drawn once and stands still, and nothing comes. The bosses
made of several objects are shown by their parts.

## Checks

Made on Windows (2026-12-23), with the ladder movie's features `free_play,infinite_vitality,full_purse,one_hit,stick_aim`:

- `check.sh` over `movies/ladder.txt` (98,900 frames: the nine stages on one credit, the ending, the staff and the ranking, aimed by
  the right stick's bits) and over `movies/versus.txt` (12,000 frames, two players, the turn buttons, no cheats): the translated
  code does what the interpreter does, and two runs are alike.
- `check-blocks` over 50,000 frames of the ladder: 168 million of the 68000's blocks and 136 million of the Z80's.
- `check-release` over 50,000 frames of the ladder: all three of its comparisons pass.
- `check-rollback` (6,000 frames: as set, with every feature that changes play, and not drawn), `check-rewind` and
  `check-run-ahead` (6,000 frames), and `check-online` (two machines, 3,000 frames, and the match replayed; and 2,000 with the
  joining side on the USA set): the same.
- `--video check` over 40,000 frames of the ladder and 8,000 of the show: every line of the native picture, stars and all, is
  the board's.
- Features off as a build with no sources: byte-identical hash logs over 8,000 frames of the two-player movie and 9,000 of the
  show, on the interpreter. A save state loaded in a program started afresh, and the title skipped or not: the same frames.
- No 68000 instruction left to the interpreter over both movies and 15,000 frames of two players at random from each stage.
- Every Board choice read back from its variable.
- The toolkit's changes: Final Fight's and Captain Commando's ladders (20,000 frames each) as before them.
- Looked at: the start at each stage, each stage in the viewer, training mode at each boss, every model in the viewer, attract mode,
  a score attack's and a boss rush's start, eight ways of the right stick, and the two other sets' start.

## Not checked by a person

- A play from start to end by hand, a real pad's right stick, the sound by ear, the launcher's pages.
- macOS and Linux.

## Next

- The later USA sets and *Lost Worlds*, as ports of their own.
- Hit boxes for the large bosses' own tests.
