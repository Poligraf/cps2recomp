# Dynasty Wars: progress

## How it is made

- **The ROM set**: `dynwar` (CPS-1, USA, B-Board 89624B-?). Every file's CRC32 is MAME's (`cps1.cpp`, `ROM_START( dynwar )`), and so are
  the board's facts: its 68000 at 10 MHz, a CPS-B-02, the graphics PAL's ranges, the DIP switches. Capcom's sound driver is translated, not
  rewritten.
- **The other sets**: `dynwara` (the other USA board), `dynwarj` and `dynwarjr` (*Tenchi wo Kurau*, Japan). They are not taken.
- **In the toolkit**: a stage viewer that only goes on (`oneWay`, beat/beat.h), and how high the larger sizes centre a model (`largeLift`):
  the same lines as in the Mercs work.

## What is known of the game (src/dynwar.h has the names)

`A5 = FF8000`. Its tasks are 16 records of 16 bytes from FF8004, started by 0006C0 and stopped by 0006FA: 0084B4 the show, 000DCE who
starts, 0076AA a game, 041258 the two players' places in the panel, 044E9A the texts, 003340 the words said in the panel.

- **The show** (0084CC) calls its parts in turn: the ranking, the story, the title, the heroes, the title again, a demonstration. Attract
  mode passes the parts not wanted.
- **A game** goes by the step at `FF8132` and the one in it at `FF8134`: 0 one player or two, 4 the choice of a hero, 8 the map, C a stage,
  10 it is won, 14 the end. The stages are 0 to 7 at `FF81D7`.
- **The players** are at `FF8282` and `FF8322`: `+00` 1 there, 2 hurt or down, 3 to come, `+02` 2 when it can be moved, `+06` its men (BCD) and
  `+08` as they were last, `+0D` which hero (0, 2, 4, 6), `+10`/`+14` place in the picture (up is more), `+22` the frame shown, `+31` which half
  of the ground, `+4E` its horse, `+67` its arms, `+68` skill, `+6C` level. 0414D8 gives one who joins the level, the arms and the skill for
  how far the game is: the port gives the same to a game that starts at a later stage.
- **Men** go down with every hit (009F4E), with tactics (012628, by the ground they are used on), and by themselves when the stage has not
  gone on for 7,680 frames (006548). A credit adds 64 of them, or more by the level.
- **Who comes in** (009566): each stage has two lists, one by the camera's place and one by time. Eight lists of records hold everything: the
  players' strikes, the riders and soldiers, the generals, the horses, what the enemies throw, things on the ground.
- **The camera** (0064FC the ground, 006966 what is behind it) goes by a list of places for each stage (006E58): where it stops, what it waits
  for, which way it goes on. It only ever goes on. In the stage viewer it has its turn as often as it takes, and its waits are passed.
- **The hit tests** (009EA6): by where things are across (two words for each kind of thing: how far to the left, how wide) and by the half
  of the ground. There are no heights.
- **Animations** (004EAA): steps, each with how many tiles, how they are laid out (00B398's lists of places), a time and a look, then the
  tiles, and where to go next if the time has its top bit set. A strike's weapon is a thing of its own.
- **Colours**: each stage's 32 sets for the objects are where 0060FC's table says, from 080000; the first four are the players' own.
- **Sound**: requests go through 0010DA. The table is at 0E5B of the sound ROM; the music is the numbers below 20.
- The switches are read once, as the board starts (000BF2). The menu's free play is given to the game each frame.

## What the port adds

Straight to the title, start at a stage, the cheats, the Board page, the music's names, the ranking kept, and the toolkit's `beat/`: score
attack, attract mode, the stage viewer, the model viewer, the hit boxes.

The heroes' and the stages' names are spelled as the game spells them. The game says its generals' names, but not whose is whose: the
model viewer's names for them are descriptions.

## Checks

On Windows, with `movies/ladder.txt` (one player through all eight stages to the ending, and on into the next game: 186,000 frames, with the
cheats) and `movies/versus.txt` (two players without them, into the second stage: 40,000 frames):

- `make check` (its script) over the ladder and 12,000 frames of the other: the translated code does what the interpreter does, frame by
  frame, and two runs are alike.
- `make check-blocks` over 60,000 frames of the ladder: 198 million blocks of the 68000's code and 155 million of the Z80's, each beside the
  interpreter.
- `make check-release` over 50,000 frames of the ladder.
- `make check-rollback`, `check-rewind` and `check-run-ahead` over 6,000 frames, and `check-online` over 3,000 (two copies on one machine).
- `--video check` over 60,000 frames of the ladder and the whole of the other movie: every line of the native picture that is compared is
  the board's.
- With every feature off, the same as a build without these sources (9,000 frames of the show, and of the two players' movie).
- Straight to the title gives the same game as the whole start; a saved state goes on as it was.
- The ranking kept: a second session shows the first one's score.
- Every stage in the stage viewer and started at, and every model, looked at in pictures.

## Not checked by a person

- A play from start to end by hand, the sound by ear, the launcher's pages.
- macOS and Linux.
