# Adding a game

How to add a CPS-2 (or CPS-1.5) game to the collection as `games/<id>/`. Written to be followed step by step, by a
person or an agent. The best examples are the games already here: `games/pocket_fighter` (the plainest fighting
game), `games/sfa` and `games/sfa2` (Street Fighter Alpha), `games/vampire_savior`, `games/cybots`, and
`games/batcir` (a beat-'em-up). `git log --stat -- games/<id>` shows a game's commits in order: read the first
ones of the game nearest yours before you start.

Read [CONTRIBUTING.md](../CONTRIBUTING.md) first. Its rules hold here without exception: nothing from a game goes
into the repository (no ROM data, keys, dumps, generated code or recordings), no emulator code beyond what
`THIRD_PARTY_NOTICES.md` lists, and no game's addresses in the toolkit (everything outside `games/`). Never point
to where ROM sets or keys can be found.

## What a finished game has

A port is not done at "the game as the board plays it". It is done when it has the features the other games of its
kind have, each one checked.

- Every game: the board's own settings on a Board page, free play, straight to the title, cheats, a custom
  soundtrack, and online play (rollback). The toolkit gives every game the menu, save states, speed and frame
  advance, rapid fire, run-ahead, the arcade timing and the display options.
- Every fighting game: training mode with all its aids, the Alternative modes (attract mode, stage viewer, model
  viewer and colour editor, survival, endless battle, ring out), widescreen and invisible walls, custom colours,
  hidden characters at a switch, the music's names, the camera's zoom, and its stages as a guest in the other
  fighting games (and theirs in it). Where the game has no tag team of its own it also gets tag team battle.
  [FIGHT.md](FIGHT.md) describes the shared modules.
- Beat-'em-ups and other genres: copy the nearest game of the genre (`games/batcir` and `games/armwar` for a
  beat-'em-up, which use `beat/`; `games/1941` and `games/progear` for a shoot-'em-up, which use `shmup/`). A game of
  a genre with none here sets that genre's pattern first.

Do the base port (steps 1 to 6) first, then the features, then the checks, the pages and the pull request. If
something truly cannot be done, say why in the pull request.

## Two rules to keep in mind from the start

- **Accuracy first, on by default.** A game runs with its board's timing (Slowdown: Arcade perfect,
  [TIMING.md](TIMING.md)). Anything faster is opt-in. A new kind of board (another CPS-1 variant, a sound chip with
  waits of its own) gets its timing modelled and compared with the reference before the game is called done
  ([ACCURACY.md](ACCURACY.md), [ARCADE_ACCURACY.md](ARCADE_ACCURACY.md)).
- **Reuse code between games.** Before writing anything in `games/<id>/src`, look for the same thing in the games of
  the same engine (Marvel Super Heroes, X-Men vs. Street Fighter, Marvel Super Heroes vs. Street Fighter and Marvel
  vs. Capcom are one family; the Alpha games another; Darkstalkers another). What two games would write alike goes in
  the toolkit (`fight/`, `runtime/`, a shared header), with each game giving only its facts. When copying is the only
  way, copy from the closest game and keep its shape, so a fix in one carries to the other. Say in the pull request
  what moved into the toolkit.

## 1. Where to work

- Make your own worktree or branch off `main`. `rom/` is ignored by git; sets stay out of the repository.
- The ROM set is your own. Put it in `rom/<id>/` (a folder of its files, or a link to one), or point `ROM=` at it.
  Where `<id>` is the game's folder name in `games/`.

## 2. Choose the ROM set

- Take the definitive competitive version if there is one, else the USA set. Regions with the same date are the
  same revision; the parent set is often the USA one.
- Check every file's CRC32 against the set's listing in MAME's `src/mame/capcom/cps2.cpp` (`ROM_START( <set> )`),
  the key file included.
- Note from the listing: the graphics rows (a first row, and sometimes a second row of smaller files after it), the
  number of buttons (`cps2_2p3b` is 3, `2p6b` is 6), and the Z80 sound driver version
  (`strings -n 6 <x>.01 | head -3`). Version 2.01b is rewritten as ordinary code in `sound/driver.cpp`; 1.05 and
  1.30 run as translated code.
- Other regions of the same release run on the same translation when the program differs only in the header
  (0xC2 to 0xD4), in data, or in one `move.w #region,d16(a5)`. They go in `game.cfg` as `other_set` lines: see
  "Other regions' sets of a game" in [TOOLKIT.md](TOOLKIT.md). Check each one: it boots with its region's warning
  screen, the version's own set's `--hash-log` is unchanged, and the README names it. Other dates are other
  revisions and are not taken.

## 3. `game.cfg` and the first build

Copy `games/sfa/game.cfg` (or `games/avsp/game.cfg` for `players` and `buttons`) and fill in the keys. Each key has
a comment in the files that use it. The ones every game has:

- `name`, `title`, `id`, `app_id`, `genre`, `disclaimer`, `cover`
- `rom_set`, `rom_parent` (empty for a parent set), `rom_name`
- `program`, `graphics`, `sound_program`, `samples`, `key`: each file with its CRC32 (`file:crc`), in the order the
  files sit on the board. `graphics` is the first row's four files then the second row's.
- `buttons` (`A | B | C` for a three-button game), `code_end` (where the program's code ends, in hex)
- `explore_features` and `explore_ladder_features`: the features that let made-up play get far
- `series`: the launcher's group, written as the other games of the series have it (`Street Fighter II`,
  `Darkstalkers`, `Marvel`, `Slam Masters`). `series =` with nothing is a game of none. `tools/gamecfg.py
  --collection` refuses a missing line.
- Every source file starts with the license lines the other files have; `make audit` fails on one without.

Then the game's **catalog entry**, `games/<id>/game.toml`. `make check-catalog` fails without it, and CI runs it.
The format and the checker are in [`recomp-common/launcher/catalog/README.md`](../recomp-common/launcher/catalog/README.md).
Copy the nearest game's (`games/pocket_fighter/game.toml`) and set:

- `schema = 1`, `id` (the folder's name), `title` (the same as `game.cfg`'s `name`)
- `series` (it must contain `game.cfg`'s), `released` (`game.cfg`'s, else the year MAME gives; leave it out if
  unknown), `developer` and `publisher` (a "Capcom license" game is developed by the maker and published by Capcom)
- `board`, `genre`, `subgenre`, `players`, `orientation`, `controls`, `status`: each a word from
  `recomp-common/launcher/catalog/vocab.toml`
- `version_of` or `mod_of`, as `game.cfg` has them
- `features`: the words from vocab.toml's `[feature]` list for what the port adds (`online`, `rollback`, `training`,
  `widescreen`, `soundtrack`, `side-art`, `replays`, `modes`, `hit-boxes`, `colour-editor`, `model-viewer`,
  `stages`, `guest-stages`, `crt`, `save-states`). Name only what the game has, and update the list as a feature
  lands. Add a new word to vocab.toml before a game uses it, and never rename one.

```sh
make check-catalog        # every games/*/game.toml against vocab.toml and its game.cfg
make GAME=<id>            # deciphers the program (work/<id>/program.bin) and builds with no translated code yet
```

The first build gives a program you can run:

```sh
B=build/<id>/<id>
$B --rom rom/<id> --eeprom ee.bin --settings s.ini --headless --frames 3000 --shot-every 500:boot
```

Look at the pictures. Then find the game's code by made-up play:

```sh
make GAME=<id> explore    # a few minutes; it translates tens of thousands of 68000 instructions
```

`explore` rebuilds the program in rounds: never run tests on `build/<id>/<id>` while it runs (use a copy). Use a
fresh `--eeprom` and `--settings` file for each test, because the board's settings memory remembers the test menu,
and the modes write their best scores into the settings. The found addresses go in `games/<id>/entries.txt` and
`entries.txt.z80`: commit them. [BUILDING.md](BUILDING.md) explains why two trees with different entries still agree
on every picture that matters.

## 4. Find the game's addresses

Every fact goes in the game's names header (`games/<id>/src/<short>.h`) with how it was found. Take facts from other
projects if you like, never code, and confirm each fact here. The tools:

- `--dump-ram F:FILE` and a script to diff dumps between known situations
- `--watch LO-HI` prints the writer's PC and the cycle (the frame is the cycle divided by 268288; only the last
  `--watch` counts), and `--poke A=B` writes a value
- `--movie FILE`: lines `frame p1 p2` in hex. Right 1, left 2, down 4, up 8, buttons 1 to 3 are 10, 20, 40,
  buttons 4 to 6 are 80, 100, 200, Start 400, coin 800
- `--test-switch FROM:TO` holds the test switch for those frames
- `GAME=<id> python3 tools/lst.py LO HI` and `tools/lst.py -r REGEX` read the listing

What to find, and how it was found in the games so far (check it, do not assume it):

| What | How to find it |
| --- | --- |
| Step words (the game's mode variables) | `--watch FF8000-FF800F`, values only; the games so far use A5 = FF8000 |
| Credits | dumps after 1, 2 and 3 credits; the board may ask two coins a credit |
| The game's own free play | the test menu's coin mode list; the boot code that tests it sets a flag and two coin words |
| Players | the first player's record, 0x400 apart from the second's in most games; health is in it |
| Damage | `--watch` both players' health and count the writers; usually one routine |
| The round clock | `--watch` on it; look for a `subq.b #1` with a BCD copy beside it |
| Settings read at boot | `lst.py -r '804020\|804040'`, then the settings memory routines, then the routine that copies the record into variables; hook its caller's return address |
| A game begins | the writer of the step word when Start is pressed; it copies the difficulty |
| The title, to skip to it | `--watch` the step words with no coin for 6,000 frames, with pictures every 20 frames |
| Song table | the word at 0x9000 of the sound ROM is the count, the entries start at 0x9006 |

**The board's settings:** open the test menu (`--test-switch 600:606`), go to Configuration, then System or Game,
and step each option with Right while dumping the variable after each press. The variables change at once. Read the
option names from pictures of the menu, cropping each row.

## 5. The sources every game has

Copy them from `games/pocket_fighter/src` (or `games/sfa/src`) and change only the addresses, tables and words:

- `<short>.h`: the names, each with how it was found.
- `game.cpp`: the `RegisterGame` wiring (`beforeFrame` for the board, `frame` for the title and coins, `state` for
  what the sources keep).
- `coins.cpp`: **free play**, on in the Enhanced preset. Use the game's own free play (set the flag and coin
  words as its boot code does), else keep credits topped up. Also give `game.cfg` a `board_free_play` line (where
  the board keeps the operator's free play, [TOOLKIT.md](TOOLKIT.md), "Board options and cheats from game.cfg"), so the menu's Free play and
  the test menu are one. Free play that tops up credits must leave attract mode alone (`!modes::AttractMode()`).
- `title.cpp`: **straight to the title**. Skip from the first frame until the title, or, once booted, any step with
  credits or free play (`SetFastForward`).
- `board.cpp`: the **Board page**. A table of feature, variable and first value; `PutChoices` at the
  settings-read hook, and again when a game begins after the test menu; `BoardBeforeFrame` puts the board's own
  values back while the test switch is held; `BoardState` saves the flags.
- `cheats.cpp`: no damage (each player), one-hit knockouts, infinite time. `AddHook(0x..., name, fn)` runs before
  the instruction at that address; returning false goes on with the game's own code.
- `music.cpp`: `songTable` and `songCount`, for the custom soundtrack.

The mechanics of hooks, features and finding things out are in [FEATURES.md](FEATURES.md); readable rewrites of the
game's routines are in [READABLE.md](READABLE.md).

**Online play depends on the save state.** Every value the game's sources keep from one frame to the next must be
read and written in `TheGame().state`, new fields behind `ar.version`. Do not keep a `static` that changes during
play (a counter, a camera a frame ago, a step a cheat watches): online play runs frames again from the save
state, and a value kept outside it makes the two players' games come apart. Drawing, names and logs may keep their
own. Do not skip work under `RunningAhead()` that changes the game. A feature that changes play goes in the Game or
Board category; Cheats and the categories other than Display, Sound and Online are off during a match.
[TOOLKIT.md](TOOLKIT.md) ("Online play: what every game must keep to") has the full rules.

Then set `explore_features = free_play,no_damage,one_hit` (the same for `explore_ladder_features`) and run
`make GAME=<id> explore` again, so made-up play goes up the whole ladder.

Check each feature with a run: `--list-features`; free play (Start with no coin, FREE PLAY on the title); the title
skip on and off must give identical `--hash-log` files; each cheat (count the damage writer's hits, the clock held
at 99, one-hit puts the opponent down and the next match comes).

## 6. Movies

`games/<id>/movies/ladder.txt` and `versus.txt` are text files of input, as above. The ladder is made with
free play, no damage and one-hit: Start, choose, then forward and button 1 every 40 frames to the ending. The versus
movie has free play: both press Start, player 1 attacks, player 2 now and then. Look at pictures every 1,000 frames
to check that the ladder reaches the ending and the title again. A movie replays only in the timing it was
recorded in: record it again after a change of timing.

## 7. Everything the other fighting games have

Read [FIGHT.md](FIGHT.md) and the newest ports' sources (`games/sfa2/src`, `games/vampire_savior/src`) before you
start. Each piece below is a toolkit module that the game describes itself to, plus the game's own facts. List what
the newest fighting ports have (their READMEs' feature lists and `--list-features`) and match it. Never write a
mode or a training session again in a game: add a field to the module if a game needs something it lacks, and
compare the other games' pictures and hashes before and after.

Copy the descriptions from `games/pocket_fighter/src/modes.cpp` and `training.cpp`, the plainest. Vampire Savior's
and Street Fighter Alpha 2's show the fields for a game's own ways, and `games/sfa/src` shows a game whose panel is a
scroll screen.

- **Training mode** (`fight/session.h`, `fight/fight.h`): direct entry from the menu, stage choice, health and gauge
  refill, infinite time, the dummy (stand, crouch, jump, guard, record and replay, reversals, wake-up), input
  display, combo and damage readout, frame data and the frame meter, hit and hurt boxes drawn through the game's
  camera, position reset, pause and frame advance. It needs the player record (state, facing, can-act, attacking,
  in the air, boxes) and the hit test. Where a hook is not enough, rewrite the routines the aids read
  ([READABLE.md](READABLE.md)).
- **Alternative modes** (`fight/alternative.h`: the page, attract mode, the stage viewer; `fight/battle.h`:
  survival, endless battle, ring out; `model/model.h`: the model viewer). Facts they need: the step words, the
  players in, the character byte and the stage word, where the match is made, the sound queue, the camera record, the
  colour sets, the round's result, the computer-played byte, the thrown things' pool, and the animation tables.
- **The panel** (bars, names, clock): objects in most games, told apart by colour set and tile (`ThePanel`,
  `NotTheStage`). Where it is a scroll screen instead, leave that layer out of the stage and model viewers
  (`viewerLayers`) and give its bits as `battle::Description::panelLayers`.
- **Widescreen** and **invisible walls** (`games/sfa2/src/widescreen.cpp`, `Video::wide`), with a
  `games/<id>/check_widescreen.sh` that `make GAME=<id> check-widescreen` runs.
- **Custom colours** and the colour editor (`fight/colours.h`), **hidden characters** at a switch, and the **music's
  names** (`CPS2RECOMP_SOUNDTRACK_LOG`, `--music-test`).
- **Its stages in the other games**: the new game as a guest-stage source. `games/<id>/guest.h` describes it
  (see [TOOLKIT.md](TOOLKIT.md) and `games/sfa2/guest.h`), its header is included in `fight/all_guests.h`, and
  its id goes in each host game's `guests =` line in `game.cfg`. Check with `--stage-check`, the stage ends, and
  pictures on every host.
- **The camera's zoom** on a fighter or both (`port/zoom.h`): `modes::Focus(place, lift, tall)` in the game's
  `widescreen.cpp`. Tune `lift` and `tall` from frames rendered at 2x with and without widescreen
  (`--zoom` and `--present-every`).
- Optional, by the game: **tag team battle** (only where the game has no tag team of its own), **the CPU coach**
  for tag style and ring out (`battle::Description::computerPlaysModes`), game-specific training aids, and the
  **Ball battle** ([COURT.md](COURT.md), `fight/court.h`).

Every piece is opt-in, checked, listed in the game's README, and in its `PROGRESS.md`.

Traps found on the way:

- A person's player and the computer's may step through different routines: hook both, or frame data stays empty in
  training.
- A match-making routine may be entered more than one way (a `jmp` as well as a `jsr`): hook its last step, where
  every way meets, not one caller's return address.
- Attract parts that are skipped may step the game's own counters (which demonstration fight is next): step them
  where you skip.
- `--hash-log` takes the cycles in, and a rewrite charges its original's average. Compare "features off = no
  sources" with `--cpu interp --no-rewrites`, and let `check-rewrites` vouch for the rewrites. Widescreen runs do
  not belong in it: the margin differs from the original on purpose.

## 8. The checks

All must pass. [VERIFYING.md](VERIFYING.md) says what each compares.

```sh
make GAME=<id> check FRAMES=40000 MOVIE=games/<id>/movies/ladder.txt ARGS="--features free_play,no_damage,one_hit"
make GAME=<id> check FRAMES=12000 MOVIE=games/<id>/movies/versus.txt
make GAME=<id> check-blocks MOVIE=games/<id>/movies/ladder.txt FRAMES=40000
make GAME=<id> check-release FRAMES=40000
make GAME=<id> check-rewrites      # where the game has readable rewrites (games/<id>/check_rewrites.sh)
make GAME=<id> check-widescreen    # where the game has widescreen (games/<id>/check_widescreen.sh)
make GAME=<id> check-rollback      # frames put back and run again come out the same
make GAME=<id> check-online        # two copies play each other and match an offline replay
make check                         # the whole repository: audit, recomp-common's copy, the no-game build, the launcher
```

Run them one at a time, and never beside another build of the same game: two CMake runs in one `build/<id>` break.
`check-rollback` and `check-online` are what make a game safe to play online. A game that fails either is not ready.
A difference names its first frame: compare `--dump-ram` of the two runs there to find the value kept outside
`TheGame().state`, put it in the state, and run both again.

Then, by hand:

- **No interpreter fallback.** Run `--stats` over runs that explore never made: the ladder movie, made-up ladders
  (`--auto SEED:400:1` with the ladder features), versus, `--auto SEED:400` for two players, 20,000 frames of
  attract, and the test menu (`--test-switch 600:20000 --auto SEED:700`). Before that, add their entries by running
  the same things with `--sound-test SEED` for a few seeds and `--record-entries work/<id>/entries.txt`, then `make GAME=<id>`.
- **Features off = no sources.** Run `--cpu interp --features -free_play --hash-log` with an empty settings file.
  Then move `src/` aside, make an empty `src`, build with `make GAME=<id> B=build/<id>-nosrc NO_APP=1 port`, and
  run the same again. Put `src/` back. The two logs must be byte-identical.
- **Save state.** Run A: `--auto 5:400 --record a.mov --state-save 3000:st --hash-log`. Make movie B from A's lines
  from frame 2995 on. Run B: `--movie b.mov --state-load 3000:st --hash-log`. Lines from 3001 on must be alike.
- **Run-ahead.** `--features run_ahead=1` and `=2` give the same `--hash-log` as `=0`.
- **Board.** For each choice, `--features board_<name>=N --dump-ram 299:F` and read the variable; a run with
  choices and `--test-switch 600:606` shows the board's own values in the test menu; the `--eeprom` file is the same
  with and without choices.
- **Launcher.** Look at the game's pages in the launcher.

Say in the pull request which checks were run, with their numbers, and which were not.

## 9. Pages and the pull request

- `games/<id>/README.md` (copy a fighting game's, such as `games/sfa2/README.md`: what it has, the Board table, what
  you need) and `games/<id>/PROGRESS.md` (where it stands, every address and how it was found, the checks with
  their numbers, next steps). Most games here also have a `recomp.json`: copy the nearest game's.
- Two pictures made by the program in `docs/screenshots/<id>/` (the title and a fight). `tools/readme_shot.sh` puts a
  frame in the monitor's 4:3 shape.
- The main `README.md`: the games table, the trademark line, "What you need", the zip names in "Playing" and the
  list of ids. `docs/BUILDING.md`'s table of games. `CHANGELOG.md` under Unreleased.
- `tools/versions.py` and `tools/romdat.py`: CI runs each with `--check`, and it fails when the game's sets are
  not in `docs/VERSIONS.md` and `dat/cps2recomp.dat`. Run them without `--check` to regenerate. `romdat.py` needs
  MAME and the sets' own files.
- Run `make check` and `tools/audit.sh` before you push, and look at their exit codes. The audit takes any hex
  string of 32 digits or more for a key, a `check-release` picture hash among them: keep those hashes in the pull
  request text, not in files.
- Open the pull request with what is in it, what was checked, and what was not checked by a person.

## Gotchas

- The board's settings memory (`--eeprom`) keeps test menu changes between runs: use a fresh file every test.
- A free-play flag does not send the attract mode to the title; the board's free play shows the whole show too. Only
  credits do.
- The difficulty a new board starts at differs per game; the README's table says so.
- A game with a short entries list (Street Fighter Alpha started with 806 of 3,826) needs `make GAME=<id> explore`
  before its pictures and checks mean anything.
- The collection builds every game whose `rom/<id>` exists (`make games`, `make collection`).
