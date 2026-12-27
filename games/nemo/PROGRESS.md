# Nemo: progress

## How it is made

- **The ROM set**: `nemo` (CPS-1, World 901130). Every file's CRC32 is MAME's (`cps1.cpp`, `ROM_START( nemo )`), and so are the board's facts:
  its 68000 at 10 MHz, a CPS-B-15, the graphics PAL's ranges, the DIP switches. Capcom's sound driver is translated, not rewritten.
- **The other sets**: `nemor1` (World 901109), `nemoj` and `nemoja` (Japan) are other programs. They are not taken.
- **In the toolkit**: nothing was changed for it.

## What is known of the game (src/nemo.h has the names)

`A5 = FF8000`. Its tasks are 16 records of 32 bytes from `FF0052`: 0085E6 the show, 0095A8 who starts, 009826 who joins and continues,
00A240 a game, 001570 runs small ones for the others.

- **The show** (008644) is a list of parts: the ranking, the game's name, a demonstration, the title, the story, more demonstrations, with
  fades between them. Attract mode passes the parts not wanted.
- **A game** goes by the words at `FF8000`, `8004` and `8008` (00A33C and the tables after it): a stage is announced, played, won. The
  stage's place in the game's list is at `FF8514`, and which it is at `FF8500` (003068).
- **Two stages are never played**: the list goes from place 0 to 2, 4, 5, 6, 7, 8 (00A542). Place 1 is a castle's stairs by night, where the game stops
  after a while, with the interpreter too; place 3 is a ride through the mountains on a shaft drawn by goats. The port offers neither.
- **The players** are at `FF8300` and `FF8400`: `+02`/`+03` what they are doing, `+06`/`+0A` place (up is more), `+14` the frame shown, `+2A` a
  blow's strength, `+48` in the air, `+86` which, `+8C`/`+8D` the super attacks, `+8E` vitality, `+98` lives, `+A8` score (BCD), `+B0` how far
  the sceptre reaches.
- **Everything else** is in ten lists of records of `40` and `80` bytes, one for each kind; `+20`/`+21` say what a thing is. 0520F6 brings in
  whoever a stage has at each place.
- **The camera** (03BAAA) has a routine for each stage, which waits, climbs and goes on by itself; 03CC62 draws what comes into the picture.
  In the viewers only the last is run, with the camera where the viewer has it. The stage viewer's ways through the stages are where the
  camera went in the ladder movie, without what goes round and round (the end of the train's hall, the clouds of stage 5's sea).
- **What is seen is listed in everybody's turn** and the lists are emptied by the drawing (056C30): the model viewer lets the game draw, and
  then begins the board's list again.
- **The hit tests** (03E484): two boxes, each a reach and a size, by a number in the frame shown: 03B3B2 the players', 03B5CA where an enemy
  can be hit, 03B7F2 what harms, 03B4DA the shots'. A blow's is worked out at 041280.
- **Animations** (001FC4): steps one after another: how many tiles, the look, the layout (057182), two box numbers, the time, the tiles.
  A time of FFFF is a pose.
- **Colours**: the objects' first 16 sets are always 070306's; the other 16 are each stage's, from 070506.
- **Sound**: requests go through 00703E into a ring at `FF817A`. The table is at 1106 of the sound ROM, and the songs' data tells music from
  effects; the ending's music is number 5D.

## What the port adds

Straight to the title, start at a stage, the cheats, the Board page, the music's names, the ranking kept, and the toolkit's `beat/`: score
attack, attract mode, the stage viewer, the model viewer, the hit boxes.

The game names none of those the players meet: the model viewer's names are descriptions.

## Checks

On Windows, with `movies/ladder.txt` (one player through all seven stages to the ending, and on into the next game: 93,000 frames, with the
cheats) and `movies/versus.txt` (two players without them, into the second stage: 40,000 frames):

- `make check` (its script) over the ladder and 12,000 frames of the other: the translated code does what the interpreter does, frame by
  frame, and two runs are alike.
- `make check-blocks` over 60,000 frames of the ladder: 210 million blocks of the 68000's code and 64 million of the Z80's, each beside the
  interpreter.
- `make check-release` over 50,000 frames of the ladder.
- `make check-rollback`, `check-rewind` and `check-run-ahead` over 6,000 frames, and `check-online` over 3,000 (two copies on one machine).
- `--video check` over the whole of both movies: every line of the native picture that is compared is the board's.
- With every feature off, the same as a build without these sources (9,000 frames of the show, and of the two players' movie).
- Straight to the title gives the same game as the whole start; a saved state goes on as it was.
- The ranking kept: a second session shows the first one's score, in its place.
- Every stage in the stage viewer and started at, every part of the show by itself, and every model looked at in pictures.

## Not checked by a person

- A play from start to end by hand, the sound by ear, the launcher's pages.
- macOS and Linux.
