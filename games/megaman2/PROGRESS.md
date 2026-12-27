# Mega Man 2: The Power Fighters: progress

## How it is made

- **The ROM set**: `megaman2` (USA 960708). Every file's CRC32 is MAME's (`cps2.cpp`, `ROM_START( megaman2 )`), the key's
  too. One row of graphics, in the board's second row of sockets (four files of 2 MB from 800000), three buttons, Capcom's
  sound driver 1.15 (translated, not rewritten), a horizontal picture (`ROT0`).
- **Other sets**: the Asian and the Japanese ones of the same date are the same program: 5 and 6 words differ, deciphered and
  as on the chips (the region at `0000C0`, which 000FEC reads into A5+8C, and data at `0050A0` and `0076D8`), so they
  are `other_set`s and those words `online_words`. The Hispanic one (960712) differs in some 410,000 words, its code
  moved: not taken.

## What is known of the game (src/megaman2.h has the names)

`A5 = FF8000`. The game runs its parts as tasks (trap 0 at 00122C begins one, 1 ends it): the show 001888, the title with a
credit in 001E0A, a game 00213A, the players who join 006084, the fades 0052CA.

- **The show**: `FF8000` is its step (001918's table): 4 the first notice, 8 the advisory, C the logo, 10 and 20 the
  story with the title at its end, 14 and 24 a demonstration, 18 and 28 the high scores (scores, then times), 2C begins
  again. The steps with bit 1 set are the fades between, which clear the next one's own steps (001CC4). `FF8081` is 1
  from the show's start to a game's. The board's own start uses the same word for steps of its own, up to frame 491.
- **A game**: `FF8004` says where (0022D6's table): 0 the characters, 2 the story, 4 the rounds, 6 and 8 the continue
  and the game over, A the ending, E the high scores. In the rounds `FF8008` goes 0 begin, 2 the boss chosen, 4 the
  versus picture, 6 the round, 8 after it, and in the round `FF800C` 0 the entrance, 2 the fight, 4 its end, 6 the
  tally.
- **Credits**: the byte at `FF8068` (BCD). **Free play**: the coin mode's last value, 12 (hex); 00842E makes a flag of
  it (`FF809A`) and the chutes' coin words (`FF8064`, `FF806C`) once, as the board starts.
- **Settings**: the variables at `FF8090` to `FF8099`, which the test menu edits itself, copied by 00842E from the settings
  memory's record (its first byte the coin mode, +1 continue, +3 demo sound, +10 difficulty, +11 time), kept twice, 30
  bytes apart.
- **The story and the boss**: the words at `FF8100` (0, 2, 4) and `FF8102` (0 to A the six robots in the choice's order,
  C the seventh boss, E Wily Machine); the bosses beaten, a bit each, at `FF8125`, and how many at `FF8126`. The robots'
  order is the table at 01541C, the names at 014061. Robots of the three stories: Shadow, Plant, Gyro, Centaur, Bubble,
  Heat; Cut, Stone, Shade, Elec, Dive, Slash; Guts, Pharaoh, Air, Quick, Gemini, Napalm. The seventh: Mad Grinder,
  Yellow Devil, Mech Dragon.
- **Objects**: one shape for all: `+00` state (1 there, 2 and 3 being hit), `+03` character, `+04` step, `+0A` facing,
  `+10`/`+14` place (up is more), `+18` the next frame of its animation, `+20` to `+26` its boxes for things picked up,
  attack and body, and its strength, all offsets, the boxes' from the long at `+28`. The players are at `FF8300` and
  `FF8700` (`400` bytes): `+50` energy (32 at the most), `+80` in the game, `+90` the score (BCD), `+A8` in the fight,
  `+146` to `+15D` the special weapons.
- **The hit test** (01F5E2, in every frame of a fight): it goes through lists the objects put themselves in as they run
  (010080 to 0100BC), emptied before the frame is over, so the hit boxes are read as it begins. 01FE1C takes a hit from a
  player, 01FE8C from anything of the enemy's; a boss's strength is 64 to 128 by the difficulty and the round (03B206).
- **The camera**: `FF8210` across and `FF8214` up; no stage scrolls, it only shakes (0C24D2).
- **A player's animations**: two tables a character (020C96 the plain ones, 020CA6 with an arm that shoots) of frames of
  16 bytes, stepped at 020BBC and put in the record at 020C10.
- **The enemies**: 16 objects of `100` bytes from `FFCD00`, run at 03AFB6. The boss comes in from his stage's list
  (0C97AC, by story and boss; 0C9758 fills the object in from an entry), with a character of 0 to 15 (hex) in the order
  of the names, his colour sets from the table at `100000`, and his animations in one table (03C74C), of the same frames
  as the players'. The object at `FF8B00` is the helper robot some things picked up bring, not the boss.
- **Colours**: the players' objects have sets 0 to 3, the fires and blasts 6 to 9, the enemies 16 to 23, the stages' own
  (the city's towers, the fish, the windmills, the globe) 28 to 31.
- **High scores**: the times from `FFEFC0` and the scores from `FFF050`, six entries of 8 bytes for each story, copied
  at 01C91A.
- **Sound**: the song table is at `9006` of the sound program, `3BF` entries; music is asked for at 01D0D0.

## What the port adds

Free play, straight to the title (run unseen until the title at the story's end), start at a boss (the story's choice is
passed at 014EE8 and the boss's at 002362, by the game's own ends of them), the cheats, the Board page, the music's
names, the high scores kept, and the beat-'em-up modes of the toolkit's `beat/`, which fit this game as it is: score
attack, the stage and the model viewers, attract mode by its parts and the hit boxes. The toolkit is as it was.

The stage viewer shows the scroll screens 2 and 3 (the first is the panel) and the stages' own objects. The enemies run up to
the fight, which waits for the boss's entrance, and no more, and nothing is tested for hits. In the model viewer a boss comes
in by his own stage's entry, whatever the stage, with his own colours, and then only his animation is stepped.

## Checks

Made on Windows (2026-12-22), with the ladder movie's features `free_play,infinite_health,infinite_time,one_hit`:

- `check.sh` over `movies/ladder.txt` (67,500 frames: the three stories from the choice of character to the ending, the
  staff and a name entered, as Mega Man, Proto Man and Duo) and over `movies/versus.txt` (12,000 frames, two players and
  no cheats): the translated code does what the interpreter does, and two runs are alike.
- `check-blocks` over 45,000 frames of the ladder: 277 million of the 68000's blocks and 161 million of the Z80's.
- `check-release` over 45,000 frames of the ladder: all three of its comparisons pass.
- `check-rollback` (6,000 frames: as set, with every feature that changes play, and not drawn), `check-rewind` (6,000
  frames) and `check-online` (two machines, 3,000 frames, and the match replayed; and 2,000 with the joining side on the
  Japanese and on the Asian set): the same.
- Features off as a build with no sources: byte-identical hash logs over 8,000 frames of the two-player movie on the
  interpreter. Run-ahead 1 and 2 as off, a save state loaded in a program started afresh, and the title skipped or not: the
  same frames.
- No 68000 instruction left to the interpreter over both movies, made-up play, 14,000 frames of the show and the test menu.
- Every Board choice read back from its variable; the test menu shows the board's own with choices made; the menu's free play
  is written in the settings memory where the test menu's is.
- Looked at: the start at the first, seventh and last boss, the 24 stages in the viewer, the four characters
  and the 22 bosses in the model viewer, through their animations, each attract mode choice, the hit boxes in five
  fights, the weapon cheats, a score attack to its end, the last boss with each character in each story (the twelve
  endings), and the two other sets' show.
- The branch built from a clean export plays the same frames as the working tree's build.
- The credits a mode of the menu puts in: with the board set to "2 to start and 1 to go on", score attack and both
  viewers begin.
- The ranking: a score attack's score entered, kept (`scores.bin`) and back in the table at the next start.

## Not checked by a person

- A play from start to end by hand, the sound by ear, the launcher's pages.
- macOS and Linux.

## Next

- `megaman2h` (960712) as a port of its own.
