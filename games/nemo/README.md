# Nemo Recomp

> Part of **[CPS-2 Recomp](../../README.md)**: one download and one launcher for every Capcom arcade game this
> project has ported. This page is about Nemo; the [main page](../../README.md) says how to download and play.

An unofficial native PC port of the arcade game *Nemo* (Capcom, 1990, CPS-1 board) for macOS, Linux (Steam Deck included) and Windows, made
by static recompilation: a boy asked to Slumberland in his sleep, and Flip, who comes along, go by toy train, by balloon and through a
police station to Nightmare Land, to take on its king. With a start at any stage, hit boxes, stage and model viewers, free play and
cheats.

> **Early.** Made-up play has gone through every stage to the ending and the code is checked frame by frame against the
> interpreter, but nobody has played it from start to end by hand yet, and its sound has not been listened to. Please
> [report what you find](https://github.com/tmcleroy/cps2recomp/issues).

**No game files are included.** You need your own copy of the game: the arcade ROM set `nemo` (CPS-1, World 901130),
from a board you own. This project cannot help you get one.

This project is not affiliated with, endorsed by, or sponsored by Capcom. *Nemo* is a trademark of its owner.

![The title](../../docs/screenshots/nemo/title.png)

![The toy train](../../docs/screenshots/nemo/toy-train.png)

![The boat to Nightmare Land](../../docs/screenshots/nemo/nightmare-land.png)

## The controls

The stick and two buttons, as the arcade's: **Attack** (Nemo with his sceptre, Flip with his cane) and **Jump**. Down crawls, under what is
too low to walk under; up climbs a pole. What is found on the way makes the sceptre reach further, gives back vitality, or gives seven super
attacks.

## What it is

The game's 68000 program is translated ahead of time into C++ and compiled into the port, and so is its sound program. What
the program expects of the board is code written for this project, not an emulator: the CPS-1's video, its inputs, its switches and
its sound chips.

- **One or two players together**, at one machine or **online** (rollback, as the other games).
- An in-game menu (Esc or `F1`; on a gamepad, the left stick's click or Start and Select together) with save states, speed
  (1/8 to 8x: slow motion), pause and frame advance, rapid fire, run-ahead, the slowdown (arcade perfect or none), the cheats
  and every feature.
- **Pure** plays exactly as the board does. **Enhanced** (the default) adds free play, the board's own. Every other feature is a switch
  of its own.
- **Start at stage**: a new game starts at any of the seven.
- **Hit boxes**, on the Cheats page: what the game tests, as it tests it. Blue is where the players and what they fight can be hit, and red
  what hurts: the sceptre and the cane, shots, and whatever harms a player by touching him.
- **Alternative modes**, at the head of the in-game menu:
  - **Score attack**: one player and one credit, no continue and no cheats; the best score is kept.
  - **Stage viewer**: any stage with nobody on it, going by at the speed you choose, or as the controls take it.
  - **Model viewer**: Nemo or Flip (moved with your controls, or going through any of his animations), or any of 27 of those they meet, from
    the toy sailor to the stone giant, on any stage or on white or black, at any size.
  - **Attract mode**: the game's own show on a loop, with its sound on: all of it, or only the title, the story, the demonstrations or the
    ranking.
- **Custom soundtrack**: your own music files in place of the board's music ([how](../../docs/SOUNDTRACK.md),
  [its songs' names](../../docs/SONGS.md#nemo)).
- **The ranking** and the best score are kept from one play to the next, which the board does not do.
- **Cheats**: infinite lives, infinite vitality, infinite time, full power (the longest sceptre, and super attacks that never run out) and
  one-hit knockouts.
- **Slowdown** (the Game page): arcade perfect, the default: the game slows where and as much as the board does
  ([docs/TIMING.md](../../docs/TIMING.md)); or none: the processor overclocked, and the game seldom slows.
- **Straight to the title**: at a start or a reset, the board's tests, its warning and its ranking run unseen.
- Your ROM set is only ever read. Settings, save states and the ranking go in your own user folder, or beside the launcher in
  [portable mode](../../docs/LAUNCHER.md#portable-mode).

![The hit boxes](../../docs/screenshots/nemo/hitboxes.png)

![The model viewer: the drummer giant](../../docs/screenshots/nemo/model-viewer.png)

## The board's settings

The board's DIP switches, on the Board page, each "As the board is set" unless you choose. A new board has the settings in
bold.

| Setting | Choices |
| --- | --- |
| Difficulty | 1 (easiest) to 8 (hardest); **4** |
| Vitality | Low, **medium**, high |
| Lives | 1, **2**, 3, 4 a credit |
| Continues | Off, **on** |
| Demo sound | Off, **on** |

## What you need

- The ROM set `nemo` (*Nemo*, CPS-1, World 901130): `nemo.zip`, or a folder with the set's files. The launcher checks every file by checksum
  and tells you which is missing or different. The other sets (World 901109, and the two Japanese ones) are other programs: they will not
  do yet.
- One of: macOS 13 or later (Apple silicon or Intel); Linux x86_64 or arm64, or SteamOS; Windows 10 or 11, 64-bit.

## Building from source

With your own ROM set in `rom/nemo/` (ignored by Git), from the repository's top:

```sh
make GAME=nemo            # twice the first time
make GAME=nemo explore    # finds more of the game's code by made-up play, if you want it
make GAME=nemo run
make GAME=nemo check
```

[PROGRESS.md](PROGRESS.md) has what was found of the game; [docs/BUILDING.md](../../docs/BUILDING.md) has every platform.

## License and credits

GPL-3.0-only (see [LICENSE](../../LICENSE)); [THIRD_PARTY_NOTICES.md](../../THIRD_PARTY_NOTICES.md) lists what comes
from other projects. The repository holds no game data: the names header's addresses are numbers.
