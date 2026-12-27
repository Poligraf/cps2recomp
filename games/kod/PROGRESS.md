# The King of Dragons: progress

## How it is made

- **The ROM set**: `kod` (World 910805, the parent set). No key file. Its program is four pairs of byte-wide files, joined
  with `+`. `kodj` (Japan 910805, B-board 90629B-3) is an `other_set`: one word differs, the region at 001D72; its second
  half is one file of words.
- **The board**: classic CPS-1 (`cps1-classic`, a 10 MHz 68000, YM2151 + OKI MSM6295) with a CPS-B-21 (MAME's
  `CPS_B_21_BT2`) whose multiplier is at other registers than the chip's own (`mult=`), player 3 on the C-board
  (`in34=36,38`: the board has no player 4; the port's fourth is read at 800178, as Captain Commando's), and the graphics PAL KD29B
  (`gfx_map`).
- **Timing**: the CPS-1's rules, as [docs/TIMING.md](../../docs/TIMING.md) has them.

## What was checked

- All sixteen stages start (Start at stage), each with its own music; the stage viewer goes across each from its start to
  the end its camera routine allows.
- `kodj` boots with the Japanese warning.
- Score attack, and attract mode with each of its choices; each cheat alone.
- `make check` over the ladder movie (40,000 frames, one player with the cheats, stage 1 into stage 3); `check-blocks`
  over it (134 million blocks); `check-rollback` (6,000 frames, with every feature); `check-online` with two machines
  (3,000 frames) and with three, one player at each (`PEOPLE=1,1,1 HOST_FEATURES=online_match_players=1`, 2,000 frames):
  every machine and the replay the same.
- **Four players** (Board page: Players, "Four, a chute each"): `check.sh` over a movie of the fourth alone (9,000
  frames, its blows scoring); `check-rollback` (8,000 frames, `FEATURES=board_player_mode=5`); `check-online` with four
  machines, one player at each (`PEOPLE=1,1,1,1 HOST_FEATURES=board_player_mode=5,online_match_players=2`, 3,000
  frames): every machine and the replay the same; made-up play of four (`--auto 7:0:4`, 30,000 frames): all four in,
  scoring and levelling up, stages 1 to 3; six more of 30,000 frames from stages 1, 4, 7, 10, 13 and 15, each going on
  to the next stages. The title with a chute each and with one, coins in the fourth's chute; the floor in stage 2, a
  chest's drop and the ending (from stage 16) with four.
- Made-up play twice (`make explore`, the second with the cheats): 418 entries; the second found nothing more.
- The native renderer against the board's (`--video check`): no difference over 12,000 frames of the ladder movie.
- **Not checked**: a play from start to end, by hand or not; the ending; the sound by ear.

## What is known of the game (`src/kod.h`)

- `A5 = FF8000`. The program is a set of tasks, sixteen records of 10 bytes from FF0000.
- **The game task** (004340): its step at `FF0E3E` (0 a game begins, 4 a stage is set up, 8 its entrance, C play, 10 the
  stage cleared, 14 game over, 18 the ending), `FF0E46` 1 in a game. **Stage** `FF0E49` (0-15), cleared with the task's
  record at 004542; a game begins at 004376 (hooked: "Start at stage").
- **Players**: three `100`-byte records from `FF125A`: `+00` in play, `+03` lives left, `+08` across, `+36` character
  (low four bits: 0 Elf, 1 Wizard, 2 Fighter, 3 Cleric, 4 Dwarf), `+40` health, `+46` what it fills to, `+48` level from 0,
  `+68` experience points (BCD).
- **Coin slots**: three `10`-byte records from `FF1066` (0027A2): `+02` credits, `+08` free play (4). The lives a credit
  gives, less one, `FF9DE0`.
- **Clock**: the record at `FFE082` (009C88): seconds at `FFE084`, the frames of each at `FFE086` (150).
- **Camera** (scroll 2's record, `FF1136`): across `+08`, up `+0C`, its mode `+50` (2 follows the players, 1 held by a wave
  of enemies, which hold it again every frame it is where they are). It follows the players at 00E5FA and 00E67E, three
  pixels a frame at most; each stage's routine (the table at 00E38A) keeps it within the stage.
- **Attract show** (002954): its part `FF9E4D` (the table at 0029C8: the title, a demonstration on stage 5, 8 or 11, the
  story, the characters, the ranking, three times round; 14 the Japanese notice), the part's step `FF9E4E`.
- **Ranking**: seven entries of 8 bytes from `FF9D94` (the score in BCD, the initials, the face), five shown.
- **Sound**: the song table is at `1106` of the sound program, `7F` entries; music is the first `20`.

## The fourth player (`src/four*.cpp`)

The board's program has three players, each by name all over: records, coin chutes, tasks, panels, the enemies' choice
of a player, the count of players, the blows. The fourth (`four.h`) has a record at `FF155A` (after the third's, where
the three's attack objects were: those moved to spare RAM at `FFF000`, which the code never names), a chute record, a
panel task, ten blow objects and their list of its own in spare RAM, and is run by hooks after the third at each place
the code goes through the three by name:

- `four.cpp`: its controls (800179), coins (002764 counted, 0025BE made credits), Start at the title and when joining, the select, its state cleared
  for the stage's entrance (004940), its panel task and its slab's scripts, its record made, the draw list, the camera's
  bounds, the ranking's name entry.
- `four_counts.cpp`: the count of players in play (33 places that add the three's `+00`), kept to three at most.
- `four_targets.cpp`: the enemies' choice of a player (00C648, 00C700, 00C782) and their blows on it (006DF6).
- `four_blows.cpp`: its blows (arrows, spells, swings): ten objects handed out and given back by tables of three
  (eight places, five), run after the thirty (00D5F6) and looked at by the enemies (006990).
- `four_panels.cpp`: its experience and level, and the screen: at each frame the text screen copied to video memory the
  game never uses, with the panels made four of 12 columns (the equipment's boxes closed on the left with an edge of
  the port's, the portrait dropped). The title with credits drawn four's in the game's own map from its routines
  (0024BA, 0024AA, 002176), so that no frame shows its three. A slab not in play (its words a
  picture 14 columns wide) is shown as tiles the port makes: the bare slab's stone, its words carved in it from the
  game's own letters.
- `four_stages.cpp`: the stages' own scenes: the floor that gives way in stage 2 (the fall, the wait for all, the move
  to the floor below, 026306 on and 053010), the power-ups a chest drops (064C82), a Cleric's spare healing (0645E4), the
  ending (06A01E, 069A40, 069C6E), and enemies', traps' and floors' looks at the players (a moving floor, the
  earthquake, and a dozen routines asked of each player).
- `four_rest.cpp`: the rest of the game's places by name or by place, found by a sweep of every reference to the third's
  record, controls, chute and tables of three by place: the title on the fourth's credits, a stage cleared and healed
  at its end, the panel task's hurry, the ranking's name, the game over when all are out, the camera, a player held by
  an enemy, a boss's next target, buttons read by place, a player's walk to its spot, each player's place at a
  stage's start (010FB6: the fourth's had been the next stage's first, off the floor in stage 3 and past the table in 16;
  in depth between the second and the third, the line's next being past the floor's edge in some stages).
- Notes from play: +36's top four bits are "chosen" (0048E2), kept through play, and a player without them gets a select
  at the next stage's break (a continue in a stage); the panel task runs only in play (step 2), so the fourth's part is
  not run at the select while it is out (it would draw at the first's panel, +40, whose cells are the sword's there) and
  its level up only in play; the top row is the points' only in play (at the select, the sword's top). The ranking's
  name on a slab: ENTER and YOUR NAME carved in the 12 (sets 14, 15), its letters put over between the sides.
- `four_token.cpp`: its "4P" at the select, the third's token with a "4" drawn in its hand, in colours 0's unused pens
  made purple while it is shown. The made tiles are in a third graphics bank of the port's own (game.cfg's `gfx_map`:
  objects 9000-90FF, text tiles F400-F7FF, which the game never shows).

## Known faults

- With four, a panel in play drops its portrait (its name closed up from the life bar, in tiles of the port's); the
  ranking's ENTER and YOUR NAME are carved again in its 12 columns, and a finished name's letters closed up.
- Places that still go through the three, on purpose: the board's coin counters and lockouts (no fourth
  chute on the board), the attract show's demonstrations (002D1E-002F5A, three players of the game's own), the game's
  debug display (01EF98 on: VITALITY, ATTACK, HIT_MODE) and button test (0657EC), its recorder of the three's controls
  for its demonstrations (00AA4E), and its count of plays for the operator (07A38C).
- Stage 6's viewer stops at the end of its first floor (3A0): the stage goes on below, from 600, which the players reach
  by its stairs.

## Next

- Widescreen, as Captain Commando and Warriors of Fate have it.
- A model viewer, as Cadillacs and Dinosaurs, The Punisher and Alien vs. Predator have.
- Names for the tunes not met in play yet (`theme_05` and the like), and side art.
- The USA set (910910), the earlier World ones (910711, 910731) and Japan's older B-board (`kodja`): other programs.
