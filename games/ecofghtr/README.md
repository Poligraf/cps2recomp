# Eco Fighters Recomp

> Part of **[CPS-2 Recomp](../../README.md)**: one download and one launcher for every Capcom arcade game this
> project has ported. This page is about Eco Fighters; the [main page](../../README.md) says how to download and play.

An unofficial native PC port of the arcade game *Eco Fighters* (Capcom, 1994, CPS-2 board; *Ultimate Ecology* in Japan)
for macOS, Linux (Steam Deck included) and Windows, made by static recompilation: a horizontal shoot-'em-up for one or
two players, whose ships carry a weapon on an arm that turns all the way round, with a training mode, a score attack, a
caravan, a boss rush, free play, the board's own settings and cheats.

> **Early.** Made-up play has gone through all seven stages to the ending and the code is checked frame by frame against
> the interpreter, but nobody has played it from start to end by hand yet, and its sound has not been listened to. Please
> [report what you find](https://github.com/tmcleroy/cps2recomp/issues).

**No game files are included.** You need your own copy of the game: the arcade ROM set `ecofghtru` (USA 940215), from a
board you own. This project cannot help you get one.

This project is not affiliated with, endorsed by, or sponsored by Capcom. *Eco Fighters* is a trademark of Capcom.

![The title](../../docs/screenshots/ecofghtr/title.png)

![Stage 2's ship, with its hit boxes](../../docs/screenshots/ecofghtr/hitboxes.png)

## What it is

The game's 68000 program is translated ahead of time into C++ and compiled into the port, and so is its sound
program. What the program expects of the board is code written for this project, not an emulator: the CPS-2's video,
its inputs, its settings memory and QSound.

- **One or two players at once**, each with a keyboard layout or a gamepad of their own, and **online** with another
  player (rollback, as the other games). The buttons are what the game has: **Shot** (held, it shoots by itself; let go
  after a moment, it lets the arm's great blow go), **Turn left** and **Turn right**, which turn the arm.
- An in-game menu (Esc or `F1`; on a gamepad, the left stick's click or Start and Select together) with save states,
  speed (1/8 to 8x: slow motion), pause and frame advance, rapid fire, run-ahead, the slowdown (arcade perfect or none),
  the cheats and every feature.
- **Pure** plays exactly as the board does. **Enhanced** (the default) adds free play (the board's own). Every other
  feature is a switch of its own.
- **Training mode**: any of the seven stages, from its start or straight at its boss, with the ships and the arm's level
  you choose. One button (Backspace, or a gamepad's left shoulder) puts it back as it began, at once; another replays
  your last attempt. Its aids: a readout of the arm and its charge, and a summary when a boss comes and at each stage's
  end (the time, the points scored, ships lost). The cheats work in training mode too. [All about training mode
  →](../../docs/PRACTICE.md)
- **Hit boxes**, on the Cheats page and in every mode, the board's own game too: the ships', the enemies' (big ones in
  all their parts) and their shots', each a switch of its own, as the game tests them.
- **Alternative modes**, at the head of the in-game menu:
  - **Score attack**: one player and one credit from the first stage, no continue and no cheats; the best score is
    kept.
  - **Caravan**: a score attack against the clock: two, three or five minutes from the first stage, a ship for every one
    lost; the best score in the time is kept for each length.
  - **Boss rush**: every boss in turn, the way between them run unseen; the best score is kept, and the time.
  - **Stage viewer**: a stage scrolling by with nobody on it: no ships, enemies, shots or panel. Its speed is yours to
    choose; up or right scrolls it faster, down or left back the way it came, and the shot button stops it.
  - **Attract mode**: the game's own show on a loop, with its sound on: all of it, or only the story, the title, the
    demonstrations, the four arms explained or the high scores.
- **Start at stage**: a new game starts at the beginning of any of the seven stages.
- **Custom soundtrack**: your own music files in place of the board's music ([how](../../docs/SOUNDTRACK.md),
  [its songs' names](../../docs/SONGS.md#eco-fighters)).
- **The high scores** are kept from one play to the next, which the board does not do.
- **Cheats**: infinite ships, the arm always at its highest level, enemies who fall in one hit, and invincibility for
  each player.
- **Slowdown** (the Game page): arcade perfect, the default: the processor waits for its memory and the video chip as
  on the board, so the game slows where and as much as the board does ([docs/TIMING.md](../../docs/TIMING.md)); or none:
  the processor overclocked, and the game seldom slows.
- **Straight to the title**: at a start or a reset, the board's start, its warnings, the logos and the story run unseen.
- Your ROM set is only ever read. Settings, save states and the board's settings memory go in your own user folder,
  or beside the launcher in [portable mode](../../docs/LAUNCHER.md#portable-mode).

![Training mode at stage 3](../../docs/screenshots/ecofghtr/training.png)

## The board's settings

On the Board page, each "As the board is set" unless you choose. A new board has the settings in bold. They are taken
when the game starts or is reset.

| Setting | Choices |
| --- | --- |
| Difficulty | 1 to 8, **5** |
| Ships | 2, **3**, 4, 5 |
| Extra ships | **400,000 and 800,000**, 600,000 and 1,000,000, only at 600,000, none |
| Continue | Off, **on** |
| Demo sound | **Off**, on |

## What you need

- The ROM set `ecofghtru` (*Eco Fighters*, USA 940215): `ecofghtru.zip` (with `ecofghtr.zip` beside it if your collection
  keeps the shared graphics and sound there), a merged `ecofghtr.zip` that has this set in it, or a folder with the
  set's files, the key file `ecofghtru.key` among them. The launcher checks every file by checksum and tells you which is
  missing or different. The sets of 931203 (`ecofghtr`, `ecofghtru1`, `ecofghtra`, `ecofghtrh` and Japan's `uecology`) are
  the game's earlier revision, another program to the port, and will not do yet.
- One of: macOS 13 or later (Apple silicon or Intel); Linux x86_64 or arm64, or SteamOS; Windows 10 or 11, 64-bit.
- For two players: two gamepads, or keys chosen for the second player on the Controllers page.

Some cabinets had a dial to turn the arm with. The port has the other cabinets' two buttons; the dial is not there yet.

## Building from source

With your own ROM set in `rom/ecofghtr/` (ignored by Git), from the repository's top:

```sh
make GAME=ecofghtr            # twice the first time
make GAME=ecofghtr explore    # finds more of the game's code by made-up play, if you want it
make GAME=ecofghtr run
make GAME=ecofghtr check
```

[PROGRESS.md](PROGRESS.md) has what was found of the game; [docs/BUILDING.md](../../docs/BUILDING.md) has every
platform.

## License and credits

GPL-3.0-only (see [LICENSE](../../LICENSE)); [THIRD_PARTY_NOTICES.md](../../THIRD_PARTY_NOTICES.md) lists what comes
from other projects. The repository holds no game data and no key: the names header's addresses are numbers.
