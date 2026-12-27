# Eco Fighters: progress

## How it is made

- **The ROM set**: `ecofghtru` (USA 940215), the last revision and the only set of its date. Every file's CRC32 is MAME's
  (`cps2.cpp`, `ROM_START( ecofghtru )`), the key's too. Two rows of graphics (four files of 2 MB, four of 1 MB), three
  buttons, Capcom's sound driver 1.04 (translated, not rewritten), a horizontal picture (`ROT0`).
- **Other sets**: the five of 931203 are an earlier revision, their code moved nearly all through (some 323,000 of the
  program's words differ from this set's, deciphered and as on the chips): none is an `other_set`. Among themselves the
  World, USA, Asian and Hispanic ones are nearly the same program (some 1,500 words, most of them in a block of data at
  0DFE70-0DFFFE), and Japan's (*Ultimate Ecology*) has its own words and text all through: one more port of `ecofghtr`
  would do for four of them.
- **The controls**: `804010` bit 4 tells the board's two cabinets apart (001B70, kept at A5-7C14): with two buttons that
  turn the arm, which the port has, or with a dial in their place, read through `804000` as `804040`'s high byte says (001116,
  001130, 00138E). A mode of the game's own for a dial is so there to be had: see Next.

## What is known of the game (src/ecofghtr.h has the names)

`A5 = FF8000`. The step (`FF0000`): 0 the board's start, 1 the show, 2 a credit in or a demonstration, 3 a game, 4 the
continue, 5 the game over, 6 the ending, 8 the title. The main loop is at 007212 and what it runs in a frame at 0073CE:
the ships (00C448), the player's shots (0196C0), the big enemies (01EECA), the small (04AAEA), the enemies' shots
(07779E), the effects (07DC82), the items (08F67C), the stage's scroll (00C9CA).

- **Credits**: the byte at `FF02EA`. **Free play**: the coin mode's last value, 9; 001828 makes a flag of it (`FF02EC`)
  in every frame, so a flag put in by hand does not last: the port's free play is the coin mode. The board takes no
  Start before its warnings and logos are over (some 1,300 frames in), with a credit or without.
- **Settings**: the variables at `FF02CC` to `FF02E0`, which the test menu edits itself, and the settings memory's record from
  its byte 10 (and again from 50). 0015AE, 001618 and 00180C work the coins, the difficulty's and extend's tables and the
  ships out of them once, from 000136.
- **Stage**: the word at `FF80A0`, 1 to 7 (8 the ending); in the show it is a scene's (9 the story, 0A the arms, 0B the
  title) or a demonstration's. The ladder movie: stage 2 at frame 7,400, 3 at 16,000, 4 at 26,700, 5 at 35,000, 6 at
  46,000, 7 at 58,000, the ending from 70,000.
- **Boss**: the byte at `FF38C6`, set by each boss as it asks for its music, cleared as it is beaten.
- **Players**: records of `5D0` bytes from `FF8702`: `+00` the player's step (0E in play), `+04` the ship's (2 flown, 4
  blown up), `+08` across, `+0C` down, `+12` to `+18` the box, `+5E` the arm's angle, `+6A` the arm's weapon (1 energy
  ball, 2 hammer, 3 laser sword, 4 wheel), `+78` frames out of harm, `+8A` charged, `+1E8` the score (BCD), `+250` the
  arm's level (1 to 5). Ships left are at `FFF5F2` and `FFF5F3`. POW, towards the arm's next level, is both players'
  own: `FF3954` of `FF3958`.
- **A ship hit**: its step goes to 4 whatever hit it (010992, 0109CE, 010F0A and others). At 0641E4 the makers left a switch
  (bit 2 of `8040B1`, which only their boards have) that puts it back to being flown: the port's invincibility goes there.
- **Objects**: every one has the same first words: `+00` in use (bit 7: it can be hit; 83: it can be hit and not hurt),
  `+01` drawn, `+02` kind, `+04` step, `+08`/`+0C` place, `+12`-`+18` box (left, top, width, height), `+24` strength,
  `+26` its frame, which may give it a second box (the tables `0E0018` and `0E001C` point at). The pools (numbers in
  hex): the players' shots 40 of `50` bytes at `FF92A2`, the small enemies 20 of `80` at `FFA6A2`, the enemies' shots 30
  of `60` at `FFB6A2`, the effects 30 of `70` at `FFC8A2`, the big enemies 20 of `80` at `FFDDA2`, the items 10 of `70`
  at `FFEDA2`.
- **The hit tests** (01079E on): each object tests itself against the players' shots, their arms and then the ships (010954,
  010B8A, 010D5E, 010E88, by its kind of test). Half of them are tested in a frame and the other half in the next.
- **The sweep**: while `FF2212` is 1 every object tested loses strength: the game's own way to clear the picture as a
  ship comes in.
- **Ranking**: ten entries of 16 bytes from `FF033A`, copied from 00064C at the board's start (00015A).
- **Sound**: the song table is at `9006` of the sound program, `151` entries; music is asked for at 005A90.

## What the port adds

Free play, straight to the title (run unseen until the title or a game), start at stage (0071E4), the cheats (the arm's level
written with its cells of the panel; one-hit enemies by taking an object's strength away just before a weapon's is taken
from it), the Board page, the music's names, and the shoot-'em-up modes of the toolkit's `shmup/`: training mode (with the
arm's level and weapon, and a readout), score attack, caravan, boss rush, the stage viewer (scroll screens 2 and 3: the
first is the panel and the words) and attract mode by its parts. The toolkit is as it was.

With nobody playing (the way to a boss run unseen, the stage viewer) nothing shoots the big enemies the scroll waits for:
the game's own sweep is put on for six frames of every sixty and spares none of them, and what falls to it gives no
points. It waits while stage 6's machine of scrap comes together, which counts its pieces in and would wait for ever for
one destroyed on its way.

## Checks

Made on Windows (2026-12-22), with the ladder movie's features `free_play,invincible,infinite_ships,full_arm,one_hit`:

- `check.sh` over `movies/ladder.txt` (40,000 frames, stages 1 to 5) and over `movies/versus.txt` (12,000 frames, two
  players and no cheats): the translated code does what the interpreter does, and two runs are alike.
- The ladder played on to its end (86,000 frames): all seven stages, the last boss's forms, the ending, the staff, a name
  entered at the top of the high scores, and the show again.
- `check-blocks` over 40,000 frames of the ladder: 245 million of the 68000's blocks and 115 million of the Z80's.
- `check-release` over 40,000 frames of the ladder: all three of its comparisons pass.
- `check-rollback` (6,000 frames: as set, with every feature that changes play, and not drawn), `check-rewind` (6,000
  frames) and `check-online` (two machines, 3,000 frames, and the match replayed): the same.
- Features off as a build with no sources: byte-identical hash logs over 8,000 frames of the two-player movie on the
  interpreter. Run-ahead 1 and 2 as off, and a save state loaded in a program started afresh: the same frames. The title
  skipped or not: the same.
- No 68000 instruction left to the interpreter over the two-player movie and made-up play at stage 6; four in the test menu.
- Every Board choice read back from its variable; the test menu shows and saves the board's own with choices made; free play
  chosen in the test menu is where `board_free_play` says.
- Training mode at the start of stages 2 to 5 with each arm and level, and straight at each of the seven bosses; the caravan
  to its end; the stage viewer at stages 1 and 4; attract mode with each of its choices; the boss rush through three bosses by
  made-up play, and its end past the last boss with the enemies weakened by `--poke`.
- The credits a mode of the menu puts in: with the board set to "2 to start and 1 to go on", score attack, training mode and the
  stage viewer begin.
- The ranking: a score entered, kept (`scores.bin`) and back in the table, and in the panel's high score, at the next start.
- The branch built from a clean export plays the same frames as the working tree's build.

`--present-every` (a test's pictures through the graphics card) ended the program twice, in some dozens of runs, inside
NVIDIA's driver. The same runs with no pictures are the same each time, and so was one with them; nothing of it was seen in
a run without that option.

## Not checked by a person

Nobody has played it by hand: not the controls' feel, not the modes in a window (headless runs only), not the sound (never
listened to), not online play between two machines (`check-online` plays two copies on one).

## Next

- The **dial**: the game reads one where the cabinet has it. A mouse, a spinner or a stick could turn the arm so; the port's
  controls and its online play carry buttons only so far.
- `video_writes` ([docs/NATIVE_VIDEO.md](../../docs/NATIVE_VIDEO.md)): the 50-odd `move`s to the video's registers are
  all plain ones, and with them listed `--video check` finds all of play the same as the board's, but 21 frames of the
  show's 6,000 are not: as a scene changes, 00C32A puts end marks in both object lists, the one the board shows too,
  which the game's side does not see. The list is left out until the toolkit can.
- `ecofghtr` (World 931203), with the USA, Asian and Hispanic sets of its date, and Japan's *Ultimate Ecology*, as games
  of their own.
