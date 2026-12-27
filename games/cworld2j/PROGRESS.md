# Capcom World 2: progress

## How it is made

- **The ROM set**: `cworld2j` (CPS-1, Japan 920611). Every file's CRC32 is MAME's (`cps1.cpp`, `ROM_START( cworld2j )`), and so are the board's
  facts: its 68000 at 12 MHz, a CPS-B-21 with registers of its own (MAME's CPS_B_21_BT6), the graphics PAL's two banks (Q522B), the DIP switches.
  A horizontal picture, Capcom's sound driver (translated, not rewritten).
- **The other sets**, `cworld2ja` and `cworld2jb`, are the same game on other boards, in other files. They are not taken.
- **Not in the port**: the game's words are in Japanese, and are left so.

## What is known of the game (src/cworld2j.h has the names)

`A5` is `FF8000` everywhere. The program runs up to 16 tasks (records of 16 bytes at `FF0008`: what each does, where it goes on, its stack), and
a task gives way to the others with 0027EE.

- **Settings**: the DIP switches are read where they are needed (C's bit 2, free play, all the time).
- **What is on** (`FF2EC7`): 0 the board's start, 1 the show, 2 a game, 3 the show's heroes, 4 and 5 the ending. **The picture** (`FF0EF4`): a
  stage from 1 to 16, 14 the last battle, 13 the title.
- **The show** is one task, from part to part: the story (0087E6, F62 frames), the title (00884E, 1E0 frames), the heroes (008E8A), the ranking
  (008F6A). The title is drawn anew only after the story's beginning (00878C).
- **A game** (008DA8): the choice of a hero (00E2FA) and of a course (00E510), then a stage: the die (00E954), the walk (00BEE0), an opponent
  (00EB82) and the questions (00EC32). The beginner course is stages 1 and 2, the normal one 3 to 7, the expert one 8 to 16; `FF40C9` to `FF40CB`
  are the courses that are over. When all three are, the last battle comes.
- **The makers' test mode** (switch A8) begins at a chosen stage (00E646): the port's Start at stage does what that does.
- **The questions**: 7,275 of them in 63 categories (80004: how many, and where). A text is bytes, each a letter or a word of a list. The first
  answer is the right one, and an order drawn from a table (010390) puts them on the screen: the right one's line is the byte at `FFEA03`.
  The clock is `FFEFA2`, which goes up to 290.
- **How many right answers a fight takes** (`FF10D6`) can be made less by what happens before it, and the game does not look whether any are
  left: with fewer than it expects it draws marks for ever. So the cheat that ends a fight at one does not touch that number.
- **The players**: records of 2D0 bytes at `FF1198` and `FF1468`: `+0` what each is doing (E: plays), `+43` vitality.
- **The scores**: eight bytes, a digit each, at `FF0F10` and `FF0F18`. **The ranking**: five entries of 32 bytes from `FF0F68`.
- **A stage's camera** is `FF1050` and `FF1054`; a table (00D2A8) says how far it goes. The scenery is drawn as the camera comes to it (00BB32),
  one way only.
- **Sound**: requests go through 002984. The songs' table is at 1106 of the sound ROM; the music is 0 to 1B and 46 to 56.

## What the port adds

Straight to the title, start at a stage, the cheats, the Board page, the music's names, the ranking kept, side art, and the toolkit's `beat/`:
score attack, attract mode by its parts and the stage viewer. A viewer's game is begun unseen at the stage, where the die then turns for
good; the camera goes along the stage as the game's would, climbing where it climbs, and the game's own code draws what comes in.

There is no model viewer: the opponents are shown for a moment each, and the heroes are small figures on the map.

## Checks

Made on Windows, with `movies/ladder.txt` (one player through the sixteen stages, the last battle and the ending, with free play, infinite
vitality, one right answer to win and the die at 6: 123,000 frames) and `movies/versus.txt` (two players at random, no cheats: 20,000 frames):

- `check.sh` over the whole of both: the translated code does what the interpreter does, and two runs are alike.
- `check-blocks` over the whole ladder: 451 million of the 68000's blocks and 133 million of the Z80's.
- `check-release` over 50,000 frames.
- `check-rollback`, `check-rewind` and `check-run-ahead` (6,000 frames) and `check-online` (two copies on one machine, 3,000 frames, and the match
  replayed): the same.
- `--video check` over both movies and 20,000 frames of the show: every line of the native picture that is compared is the board's.
- Features off as a build with no sources (9,000 frames of the show and of the two-player movie, on the interpreter); a save state loaded in a
  program started afresh, and the title skipped or not: the same frames.
- The ranking of a session there in the next, three times over.
- Three more whole games by made-up play, each to the ending, the courses in other orders.
- Every question decoded as the game does it: none runs on without an end.
- Looked at: all sixteen stages in the viewer, every part of the show by itself, score attack's start, the right answer's frame against the
  game's own mark.

## Not checked by a person

- A play from start to end by hand, the sound by ear, the launcher's pages. What the songs are called comes from where the program asks for them.
- macOS and Linux.
