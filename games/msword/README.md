# Magic Sword Recomp

> Part of **[CPS-2 Recomp](../../README.md)**: one download and one launcher for every Capcom arcade game this
> project has ported. This page is about Magic Sword; the [main page](../../README.md) says how to download and play.

An unofficial native PC port of the arcade game *Magic Sword: Heroic Fantasy* (Capcom, 1990, CPS-1 board) for macOS, Linux
(Steam Deck included) and Windows, made by static recompilation: one or two warriors climb the fifty floors of the Dragon's Tower,
each with a companion let out of its cells, to break the Black Orb. With a start at any floor, hit boxes, floor and model viewers,
free play and cheats.

> **Early.** Made-up play has gone from the village to both endings and the code is checked frame by frame against the
> interpreter, but nobody has played it from start to end by hand yet, and its sound has not been listened to. Please
> [report what you find](https://github.com/tmcleroy/cps2recomp/issues).

**No game files are included.** You need your own copy of the game: the arcade ROM set `msword` (CPS-1, World 900725),
from a board you own. This project cannot help you get one.

This project is not affiliated with, endorsed by, or sponsored by Capcom. *Magic Sword* is a trademark of Capcom.

![The title](../../docs/screenshots/msword/title.png)

![The dragon of floor 17](../../docs/screenshots/msword/dragon.png)

![The chimera of floor 49](../../docs/screenshots/msword/chimera.png)

## The controls

The stick and two buttons, as the arcade's: **Attack** and **Jump**. Hold off attacking and the gauge at the bottom fills: the
fuller it is, the stronger the next blow and its magic. Both buttons at once give up some vitality for magic all around. Up opens a
door, with the key for it.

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
- **Start at floor**: a new game starts at any of the fifty floors, on either of the two ways the tower has from floor 29 to 32 and
  from floor 41 to 46, with a companion of a level to match, where the board gives a choice of eight.
- **Hit boxes**, on the Cheats page: what the game tests, as it tests it. Blue is where the players and their companions can be hit, and
  red what hurts them; as somebody strikes, the blow is red and what it can hit is blue.
- **Alternative modes**, at the head of the in-game menu:
  - **Score attack**: one player and one credit, no continue and no cheats; the best score is kept.
  - **Stage viewer**: any floor with nobody on it, going by at the speed you choose, or as the controls take it.
  - **Model viewer**: the hero (moved with your controls, or going through any of his animations), the second player's, the eight
    companions, or any of 24 of those they fight, from the orcs to the chimeras, on any floor or on white or black, at any size.
  - **Attract mode**: the game's own show on a loop, with its sound on: all of it, or only the title and the story, the
    demonstrations, the companions and the items, or the ranking.
- **Custom soundtrack**: your own music files in place of the board's music ([how](../../docs/SOUNDTRACK.md),
  [its songs' names](../../docs/SONGS.md#magic-sword)).
- **The ranking** and the best score are kept from one play to the next, which the board does not do.
- **Cheats**: infinite health, infinite time, infinite keys, the gauge always full, and one-hit knockouts.
- **Slowdown** (the Game page): arcade perfect, the default: the game slows where and as much as the board does
  ([docs/TIMING.md](../../docs/TIMING.md)); or none: the processor overclocked, and the game seldom slows.
- **Straight to the title**: at a start or a reset, the board's tests and its warning run unseen.
- Your ROM set is only ever read. Settings, save states and the ranking go in your own user folder, or beside the launcher in
  [portable mode](../../docs/LAUNCHER.md#portable-mode).

![The hit boxes](../../docs/screenshots/msword/hitboxes.png)

![The model viewer: the chimera at the tower's gate](../../docs/screenshots/msword/model-viewer.png)

## The board's settings

The board's DIP switches, on the Board page, each "As the board is set" unless you choose. A new board has the settings in
bold.

| Setting | Choices |
| --- | --- |
| Vitality used up | how fast it goes down by itself: 1 (slowest) to 8 (fastest); **4** |
| Enemies' strength | 1 (weakest) to 8 (strongest); **4** |
| Vitality packs | 1, **2**, 3, 4 a credit |
| Choice of a floor | Off, **on**: the board's own, one of eight, as a game begins |
| Continues | Off, **on** |
| Demo sound | Off, **on** |
| 2 coins to start | **Off**, on |

## What you need

- The ROM set `msword` (*Magic Sword: Heroic Fantasy*, CPS-1, World 900725): `msword.zip`, or a folder with the set's files. The
  launcher checks every file by checksum and tells you which is missing or different. The USA and Japanese sets and the older World one
  are other programs: they will not do yet.
- One of: macOS 13 or later (Apple silicon or Intel); Linux x86_64 or arm64, or SteamOS; Windows 10 or 11, 64-bit.

## Building from source

With your own ROM set in `rom/msword/` (ignored by Git), from the repository's top:

```sh
make GAME=msword            # twice the first time
make GAME=msword explore    # finds more of the game's code by made-up play, if you want it
make GAME=msword run
make GAME=msword check
```

[PROGRESS.md](PROGRESS.md) has what was found of the game; [docs/BUILDING.md](../../docs/BUILDING.md) has every platform.

## License and credits

GPL-3.0-only (see [LICENSE](../../LICENSE)); [THIRD_PARTY_NOTICES.md](../../THIRD_PARTY_NOTICES.md) lists what comes
from other projects. The repository holds no game data: the names header's addresses are numbers.
