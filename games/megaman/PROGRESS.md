# Mega Man: The Power Battle: progress

## How it is made

- **The ROM set**: `megaman` (CPS-1, USA 951006). Every file's CRC32 is MAME's (`cps1.cpp`, `ROM_START( megaman )`), and so are
  the board's facts: the classic CPS-1 with its 68000 at 12 MHz, the CPS-B-21 as it comes, the graphics PAL's four banks in
  order, the DIP switches. A horizontal picture (`ROT0`), three buttons, Capcom's sound driver 5.02 (translated, not
  rewritten).
- **Other sets**: the Asian one of the same date is the same program but for the word at `0000C0` (the region, which the board's
  start reads into A5+8C), so it is an `other_set` and that word the `online_words`. Its sound ROM is the same program with as
  much again of nothing after it: the USA set's is read. The Japanese one (`rockmanj`, 950922) differs in some 480,000 words,
  its code moved: not taken. The CPS-2 version (`mmancp2u`) is `games/mmancp2u`, which builds these
  sources: they name their places in the ROM as `At(0x...)`, and its `family.h` says where those are in it.

## What is known of the game (src/megaman.h has the names)

`A5 = FF8000`. *Mega Man 2: The Power Fighters* was made from this program: most of what follows was placed from what is known of
that one (`tools/portmap.py`: 269 anchors), then looked at here. The game runs its parts as tasks (trap 0 begins one, 1 ends
it): the show 001808, the title with a credit in 001DD2, a game 00217C, the test menu 002DBA.

- **The show**: `FF8000` is its step (00189E's table): 0 and 18 a start, 4 the first notice, 8 the maker's name, C and 20 the
  story with the title at its end, 10 and 24 a demonstration, 14 the high scores, 1C another notice, 28 the best times, 2C
  begins again. The steps with bit 1 set are the fades between, which clear the next one's own steps (001C54). `FF8081` is 1
  from the show's start to a game's. The board's own start uses the same word for steps of its own, up to frame 474.
- **A game**: `FF8004` says where (0022E2's table): 0 it begins, 2 the characters and the course, 4 the rounds, 6 and 8 the
  continue and the game over, A the ending, E the high scores. In the rounds `FF8008` goes 0 begin, 2 the boss chosen, 4 the
  versus picture, 6 the round, 8 after it, and in the round `FF800C` 0 the entrance, 2 the fight, 4 its end, 6 the tally.
- **Credits**: the byte at `FF8068` (BCD), the second chute's at `FF8070` when they are apart.
- **Settings**: 001344 reads the three banks of switches (`FF805C` to `FF805E`, inverted) into the variables at `FF8090` to
  `FF809D` once, as the board starts (by frame 72): the coin mode (12 free play, with a flag at `FF8098`), continue, demo sound,
  difficulty, time. The Board page's difficulty and time are the switches', so they count from the next reset; continue, demo
  sound and free play are put in the variables too (`src/board.cpp`), and count at once.
- **The course and the boss**: the words at `FF8100` (0, 2, 4: chosen on the characters' screen, 0112FA) and `FF8102` (0 to A
  the six robots, C the seventh boss, E Dr. Wily); the bosses beaten, a bit each, at `FF8125`, how many at `FF8126`, and
  `FF811F` set when the six are, which turns the choice of a boss (011434) to the castle. Guts, Wood, Heat, Cut, Ice and
  Crash Man; Napalm, Plant, Gyro, Magnet, Gemini and Dust Man; Turbo, Slash, Cloud, Shade, Freeze and Junk Man. The seventh is
  the Yellow Devil in the first two courses and VAN Pookin in the third.
- **The stages**: one for each number of boss, in three versions. The table at 011A62 (by course and boss) says which the course
  has, and it goes into `FF8104`, by which the stage's colours (004EB8) and its list of enemies (0F9290) are taken.
- **Objects**: one shape for all: `+00` state (1 there, 2 and 3 being hit), `+03` character or kind, `+04` step, `+0A` facing,
  `+10`/`+14` place (up is more), `+18` the next frame of its animation, `+22` and `+24` its boxes for attack and body, offsets
  from the long at `+28`. The players are at `FF8300` and `FF8700` (`400` bytes): `+50` energy (16 at the most), `+80` in the
  game, `+90` the score (BCD), `+146` to `+15D` the special weapons.
- **The hit test** (01D608, in every frame of a fight): it goes through lists the objects put themselves in as they run (00D7AA to
  00D80A), emptied before the frame is over, so the hit boxes are read as it begins. 01DB10 takes a hit from a player, 01DB60
  from anything of the enemy's.
- **The camera**: `FF8210` across and `FF8214` up; no stage scrolls, it only shakes.
- **A player's animations**: two tables a character (01E830 the plain ones, 01E83C with an arm that shoots) of frames of 16 bytes,
  stepped at 01E75E and put in the record at 01E7A6.
- **The enemies**: 16 objects of `100` bytes from `FFCB00`, run at 03449A by kind (the table at 0344F4). Crash Man (kind 1D) is
  brought in by his rail (08). A boss's animations are in no table: his code gives their addresses to 00D824.
- **Colours**: a fight's objects have a page of 32 sets: 0, 2 and 4 the characters', 16 to 23 the boss's, 28 to 31 the stage's
  own things (the city's cars among them).
- **High scores**: the times from `FFEED0` and the scores from `FFEF10`, five entries of 8 bytes each.
- **Sound**: the song table is at `1C84` of the sound program (its header, at `1C80`, is where the word at `0FFE` says), `75`
  entries. The fights' songs are the table at 01D446, by course and boss; the others have a routine each, 01D476 to 01D518. VAN
  Pookin has another song one time in sixteen (002804).

## What the port adds

Free play, straight to the title (run unseen until the title at the story's end), start at a boss (the course is set as the rounds
are to begin, 0023C2, and the choice of the boss passed by the game's own end of it, 011596), the cheats, the Board page, the
music's names, the high scores kept, and the beat-'em-up modes of the toolkit's `beat/`: score attack, the stage and the model
viewers, attract mode by its parts and the hit boxes. The toolkit is as it was.

The stage viewer shows the scroll screens 2 and 3 (the first is the panel) and the stages' own objects. The enemies run up to
the fight, which waits for the boss's entrance, and no more, and nothing is tested for hits. In the model viewer a boss comes
in by his own stage's list, whatever the stage, with his own colours, and then only his animation is stepped. Dr. Wily's
machine has one animation: its hands and weapons are objects of their own, and are not shown.

## Checks

Made on Windows (2026-12-22), with the ladder movie's features `free_play,infinite_health,infinite_time,one_hit`:

- `check.sh` over `movies/ladder.txt` (50,000 frames: the three courses from the choice of character to the ending and a name
  entered, as Mega Man, Bass and Proto Man) and over `movies/versus.txt` (12,000 frames, two players and no cheats): the
  translated code does what the interpreter does, and two runs are alike.
- `check-blocks` over 50,000 frames of the ladder: 229 million of the 68000's blocks and 78 million of the Z80's.
- `check-release` over 50,000 frames of the ladder: all three of its comparisons pass.
- `check-rollback` (6,000 frames: as set, with every feature that changes play, and not drawn), `check-rewind` and
  `check-run-ahead` (6,000 frames), and `check-online` (two machines, 3,000 frames, and the match replayed; and 2,000 with the
  joining side on the Asian set): the same.
- Features off as a build with no sources: byte-identical hash logs over 8,000 frames of the two-player movie and 9,000 of the
  show, on the interpreter. A save state loaded in a program started afresh, and the title skipped or not: the same frames.
- No 68000 instruction left to the interpreter over both movies and 9,000 frames of two players at random in each of the 24
  fights.
- Every Board choice read back from its variable.
- Looked at: the start at each of the 24 fights, the 24 stages in the viewer, the three characters and the 21 bosses in the
  model viewer, six of them through their animations, each attract mode choice, a score attack's start, an ending to its staff,
  and the Asian set's show.

## Not checked by a person

- A play from start to end by hand, the sound by ear, the launcher's pages.
- macOS and Linux.

## Next

- `rockmanj` (950922) as a port of its own.
