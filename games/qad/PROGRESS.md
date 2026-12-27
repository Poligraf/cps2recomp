# Quiz & Dragons: progress

## How it is made

- **The ROM set**: `qad` (CPS-1, USA 920701). Every file's CRC32 is MAME's (`cps1.cpp`, `ROM_START( qad )`), and so are the board's facts: its
  68000 at 12 MHz, a CPS-B-21 with registers of its own (MAME's CPS_B_21_BT7), the graphics PAL's ranges, the DIP switches. A horizontal
  picture, Capcom's sound driver (translated, not rewritten).
- **The other set**, `qadjr` (Japan, 1994), is another program with other questions. It is not taken.
- **In the toolkit**: a classic CPS-1 board with four buttons a player (`four_buttons`, which only CPS-2 games had: the fourth is on the
  inputs' top line), and how far above its feet the model viewer centres a small character (`beat/`, as Mercs has it).

## What is known of the game (src/qad.h has the names)

The program was written in C: its routines are given what they need on the stack. All of its code is in the first 22800 bytes, found from
its start alone; its texts and questions are after.

- **Settings**: worked out from the switches once, as the board starts (011638): bytes and words from `FFE958` on. The port puts one that is
  changed later in as the game would have it, where that can be done.
- **The show** (00312A) calls its parts in turn: the story, the title, how to move, the ranking, the heroes, the title again, how to answer, the
  ranking.
- **A game** (`FFE01B`; 0094C2): the choice of hero (00BF78), then the way to an opponent (00C7A8, with the die 0027BA and the walk 00CE74)
  and the questions (0117A0), over and over. The board is the byte at `FFE024` (0 to 8), the last one finished `FFE025`, the place on it `FFE026`.
  After stages 1 and 4 the player chooses which of two boards the next is.
- **The boards' places** (0228F4): eight bytes each: who is there, how strong (how many right answers he takes, by 02507E's table, the board's
  Wisdom and the opponents beaten), where, the camera's place, and the next one or two.
- **A question** (000596): its category and number come from a list of all 5,729, shuffled as the board starts (00613C, `FF00E8`). A question's
  text (0256EE) is bytes, each a letter or a word of a list; its first answer is the right one, and 005AFE puts them on the screen
  turned by a number drawn: the right one's line is the byte at `FFE004`.
- **The clock**: 15 lights (`FFE00A`), each some frames by the Difficulty switch and by how many opponents are beaten (02516E).
- **The players**, words, player 1's then player 2's: `FFE22C` what each is doing (3: plays, 5: may go on, 6: his name), `FFE230` opponents beaten,
  `FFE234` the hero, `FFE244`/`FFE248` right answers and questions, `FFE466` score (longs), `FFE476` vitality.
- **The ranking**: five of twelve bytes from `FFE96E`.
- **Pictures** (004598): lists for each scroll screen, of blocks of tiles; the opponents are the second screen's 10 to 59. **What moves**
  (00AC9A, 00AECA): records of `40` bytes from `FFE4CC`, each with a script and frames of objects (023298); the heroes are 5 to 8.
- **The program checks itself**: sums of parts of its own code, here and there, and a wrong one spoils the game later. The translated code is not
  what is summed, so the port's changes do not upset them.
- **Sound**: requests go through 007592. The table is at 1106 of the sound ROM; the music is 20 to 4B.

## What the port adds

Straight to the story, start at a stage, questions about one category, the cheats, the Board page, the music's names, the ranking kept, and the
toolkit's `beat/`: score attack, attract mode by its parts, the boards' viewer, the model viewer.

A viewer gets into a game as a player does, with its board put in where the way would be chosen (00C820), and the game then waits at the
first place for good. The model viewer draws the heroes' objects itself, from their frames, and the opponents' pictures as objects.

## Checks

On Windows, with `movies/ladder.txt` (two players who know the answers, through all the boards to the ending twice: 142,000 frames, with one
right answer to win) and `movies/versus.txt` (two players who know two in three, no cheats: 60,000 frames):

- `make check` (its script) over the ladder and 12,000 frames of the other: the translated code does what the interpreter does, frame by
  frame, and two runs are alike.
- `make check-blocks` over 60,000 frames of the ladder: 269 million blocks of the 68000's code and 65 million of the Z80's, each beside the
  interpreter.
- `make check-release` over 50,000 frames of the ladder.
- `make check-rollback`, `check-rewind` and `check-run-ahead` over 6,000 frames, and `check-online` over 3,000 (two copies on one machine).
- `--video check` over 80,000 and 60,000 frames of the two movies: every line of the native picture that is compared is the board's.
- With every feature off, the same as a build without these sources (9,000 frames of the show, and of the two players' movie).
- Straight to the story gives the same game as the whole start; a saved state goes on as it was.
- The ranking kept: a second session shows the first one's scores.
- One player with no cheats, answering right with all four buttons, as far as the last board (170,000 frames).
- Every board in the stage viewer, every part of the show by itself and a sample of the model viewer looked at in pictures.

## Not checked by a person

- A play from start to end by hand, the sound by ear, the launcher's pages.
- macOS and Linux.
