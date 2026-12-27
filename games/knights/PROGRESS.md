# Knights of the Round: progress

## How it is made

- **The ROM set**: `knights` (World 911127, the parent set). No key file. Its program is two files of words; the second
  half (080000 on) is data alone. `knightsu` and `knightsj` have the same date and the same second half, but their
  words are of other lengths, so what comes after them sits elsewhere (some 210,000 words of the first half differ from
  the World set's): other programs to the translator, not an `other_set`.
- **The board**: classic CPS-1 (`cps1-classic`, a 10 MHz 68000, YM2151 + OKI MSM6295) with a CPS-B-21 (MAME's
  `CPS_B_21_BT4`; no ID to read), player 3 on the C-board (`in34=36,38`; the program reads 800177 for player 3 and
  never player 4), and the graphics PAL KR63B (`gfx_map`).
- **Timing**: the CPS-1's rules, as [docs/TIMING.md](../../docs/TIMING.md) has them.
- `video_writes`: the listing's moves to the video's registers; a census of 5,000 frames of play saw no other.

## What was checked

- `check.sh` over `movies/ladder.txt` (60,000 frames: the title, stages 1 and 2, stage 3 up to its boss) and the same
  comparison over `movies/ending.txt` (51,000 frames, `start_stage=6`: stage 7, its boss, the ending, the staff, the
  ranking and a new game): the translated code does what the interpreter does.
- `check-blocks` over 30,000 frames of the first and all of the second: 295 million blocks of the 68000's and 87
  million of the Z80's.
- `check-rollback` (6,000 frames: as set, with every feature, and not drawn); `check-online` with two machines
  (3,000 frames) and with three, one player at each (`PEOPLE=1,1,1 HOST_FEATURES=online_match_players=1`, 2,000
  frames): every machine and the replay the same.
- The native picture against the board's (`--video check`): no difference over 9,000 frames of the show and of three
  players' play.
- A state saved at frame 3000 and loaded in a program started afresh: the same 3,000 frames after it. The title skipped
  or not: the same.
- Every stage started from (Start at stage), and gone through from there by made-up play; the stage viewer over all
  nineteen parts, to their ends and back; attract mode with each of its choices; score attack's start; each choice of
  Players; the cheats.
- The model viewer: every action of the three knights on white, at level 16; the level changed while each is shown; moved
  and attacking with the stick; no knight dies in either viewer over 8,000 frames and more. The movies above play the same
  with it in the program, and `check-rollback` and `check-online` pass again.
- Exploring (`make explore`, then two dozen runs more from each stage, with one, two and three players): 2,594
  entries, the last million frames adding 11.
- The fourth player: with it off, both movies above in full (60,000 and 51,000 frames) as before it was made; with it on,
  made-up play of four through every stage from each start, stage 7 to its end and the ending; a game over with one who
  continues; both chutes' ways of paying; the four pairs of doubles. `check-rollback`'s comparisons with four (6,000 frames, as
  set and with the cheats and widescreen, drawn or not); `check-online` with four machines (`MACHINES=4
  HOST_FEATURES=board_player_mode=5,online_match_players=2`, 2,000 frames) and with two people at each of two (`FOUR=1`).
  No more frames late than with three.
- Two players per knight: every mix of knights, of three and of four, through the scene after Arlon and the ending's, there with
  each player first to the grail and with nobody; players dropping in at random (never three at a knight, never two in the
  same colours); the same comparisons, and online.
- **Not checked**: a play from start to end by hand; the sound by ear; the launcher's pages; macOS and Linux; the
  board's speed beside a real board's.

## What is known of the game (`src/knights.h`)

- `A5 = FF8000`. The program is a set of tasks, sixteen records of 10 bytes from `FF804C` (000D9E runs them; `trap #0`
  starts one, `trap #3` has it wait).
- **Mode** `FFA4AA`: 0 the show, 1 a game, 2 a credit in, 3 the knights chosen.
- **The game task** (010368): its step `FFA400` (the table at 0103AC: 2 the select, 4 the game set up, 6 the stage's map,
  8 the stage set up, C play, E a part over, 10 the stage over, 12 the ending). **Stage** `FFA4C4` (0-6), **part**
  `FFA4C5`; both cleared at 0063B0 as a game begins (hooked just after: "Start at stage"), the part moved on at
  010506, asked by the stage's own objects, and the stage at 00C7E4.
- **Players**: three `120`-byte records from `FFAB9C`: `+00` in play, `+06` full health (50), `+08` health, `+10`
  across, `+B0` the knight (0 Lancelot, 1 Arthur, 2 Perceval), `+B2` his level (00B3B6 gives one who joins the least
  the stage asks), `+DA` lives left (BCD), `+F0` score (BCD). Who is in: `FFA4A5`, a bit each.
- **A knight's level and looks** (0056FA): from his level (0-15), his armour `+B3` (0-4, the tables at 00575E, 0057CC and
  00583A by knight) and his weapon (`+B4`), and their palettes, `+2C` and `+B5`.
- **Actions** (003904 begins one, 003918 steps it, 003924 puts a frame in the record): a table of five signed words, a frame
  for each armour. A frame: two longs of boxes, a byte, its count of tiles, its attributes, its time (bit 15: the last,
  with where to go on to), its tiles. The five armours' frames of an action are as many and of the same times
  (`src/model.cpp`).
- **Enemies**: sixteen `C0`-byte records from `FFB37C`, `+08` health.
- **Credits**: a byte a chute from `FFA450`. The DIP switches are read and worked out in every vertical blank (00104C),
  so a change counts at once, but for the chutes' (000FDC, at the board's start).
- **Clock**: `FFE7D8`: minutes, seconds (BCD) and frames of a second (`FFE7DB`), counted at 000BAE. Only a stage's first part sets it (007852): the
  viewers, which begin at any, give it six minutes, or it would be time over.
- **Camera** (scroll 2's record, `FFA75C`): across `+10`, up `+14`, the part's right end `+26` (the first word of its
  table at 078480). It follows the players at 01A99C and only ever goes on; 01A944 draws a column.
- **Show** (00F680): its part `FFA406` (the table at 00F6C0: 2 the sword, 4 the story, 6 the title, 8 a knight, A how to
  play, C a demonstration, E the ranking), the part's step `FFA408`, its round of three `FF8AAE` (the story comes in
  place of the sword in the second).
- **Ranking**: fifty entries of 12 bytes from `FFE53A`, copied from 00113A.
- **Sound**: the song table is at `1106` of the sound program, `75` entries; a stage's music is the table at 007812.

## The fourth player (`src/four*.cpp`)

- He is the third's understudy: all that is the third's by name, place or bit has a like of his in spare RAM (`FFF2DC` on),
  and where the program has the third's turn it is run again with the two exchanged, every pointer to one made to point to
  the other (`four.cpp`). Every hook is where a block of the program starts: in the middle of one it would add a place where
  interrupts are taken, and three players' game would differ by it.
- What looks at all the players by name has hooks of its own: the enemies' choice (`four_targets.cpp`), the camera, the tally
  (`four_tally.cpp`), the select and the panels (`four_screen.cpp`: the text map copied to `914000` and arranged for four, the
  panels drawn by the program in the map's unseen half).
- The doubles' palettes (`four_colours.cpp`): a pair of the objects' that a part's enemies leave alone, by stage and part. Every
  shadow is drawn in palette 1's first colour, so Arthur's pair can be lent to Perceval only.
  The pair changes with the stage before anything is written in it: a player down as a stage begins is not dressed anew by the
  game, and would write over an enemy's palette (stage 2's riders: 14). Who picked first at the select has the knight's own
  colours (`Choice` +3), whatever the players' order.
  The objects' palettes are loaded once for a stage (001524), not for its parts: as the pair changes from one part to the next,
  what it was is written back from that table. The ending's are loaded once for its scene and the credits' enemies. The map
  between stages has uses for them, and for the text's made palettes: nothing is written there. An enemy's name under a
  double's panel keeps its own colours (they are Arthur's and Perceval's words' too).
- The select's draw is the program's (009DD8 on: the message is its task, the pace 00A0D4, the chance 0032FE), held twice. That
  chance only goes on when it is asked: the same start gives the same draw, on the board too.
- Two players per knight (`g_two`, four always): the select's rules, the drop-in choice (00B09C), the colours, the cast and the
  ranking go by it; `g_four` is only what a fourth needs. A new pair for the doubles must be looked for in object lists of bosses
  fought at full strength: one hit hides what they draw later.
- The ending's scene (step 12): the fourth is in it if he plays, a double at the end of the line (`StandsInScene`), a second one
  where the absent knight would be. Whoever presses first goes to the grail, as the board has it, either Arthur too
  (`ArthurWaits`). The scene cannot end without an Arthur: where all are in and nobody is him, the last double is till it is over
  (`kStandsIn`); his name in the cast is his own knight's.
- While a player flashes as he goes up a level his record has no palettes (01D04E): whose colours he has is then what was last
  seen (`kBodySeen`).
- The ranking: a double's entry has bit 7 of its knight set (+7), taken off while the row is written; the fourth entry just
  made has a place of its own to flash from (`four_tally.cpp`).
- The three mace men in red who come to Scorn after a minute and a half are the board's: three players get them too.

## Known faults

- None known. "DIFFENCE" and "PARCEVAL" in the show are the board's own spellings.

## Next

- Widescreen.
- The USA and Japanese sets, as games of their own.
- The bonus part of stage 3 (`FFA4C5` = 4) in the stage viewer; names for four tunes not met in play; side art.
