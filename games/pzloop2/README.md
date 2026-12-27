# Puzz Loop 2 Recomp

> Part of **[CPS-2 Recomp](../../README.md)**: one download and one launcher for every Capcom arcade game this
> project has ported. This page is about Puzz Loop 2; the [main page](../../README.md) says how to download and play.

An unofficial native PC port of the arcade game *Puzz Loop 2* (Mitchell, 2001, on Capcom's CPS-2 board) for macOS, Linux
(Steam Deck included) and Windows, made by static recompilation: balls roll along a rail to the middle of the screen, where a gunner turns
round and shoots others among them; three or more of a colour burst. With a start at any stage of its map, stage and model
viewers, score attack, free play and cheats.

> **Early.** Made-up play has gone to the endings of Stage and Panic and far into Power, and the code is checked frame by frame against the
> interpreter, but nobody has played it from start to end by hand yet, and its sound has not been listened to. Please
> [report what you find](https://github.com/tmcleroy/cps2recomp/issues).

**No game files are included.** You need your own copy of the game: the arcade ROM set `pzloop2` (CPS-2, Europe 010302),
from a board you own. This project cannot help you get one.

This project is not affiliated with, endorsed by, or sponsored by Capcom or Mitchell. *Puzz Loop 2* is a trademark of its owner.

![The title](../../docs/screenshots/pzloop2/title.png)

![Stage](../../docs/screenshots/pzloop2/stage.png)

![Versus](../../docs/screenshots/pzloop2/versus.png)

## The controls

The stick and one button, as the arcade's: **Shot**. The gun turns to the side the stick is pushed to, one of eight, by the shorter way; on
the Board page (Lever) it can be left and right alone. The board could also have a paddle, which this port does not have.

## What it is

The game's 68000 program is translated ahead of time into C++ and compiled into the port, and so is its sound program. What
the program expects of the board is code written for this project, not an emulator: the CPS-2's video, its inputs, its settings
memory and its sound chip.

- **All four of the game's modes**: **Stage** (25 stages, by the way chosen on a map of nine courses), **Panic**, **Power**, and **Versus** for
  two players, at one machine or **online** (rollback, as the other games).
- An in-game menu (Esc or `F1`; on a gamepad, the left stick's click or Start and Select together) with save states, speed
  (1/8 to 8x: slow motion), pause and frame advance, rapid fire, run-ahead, the slowdown (arcade perfect or none), the cheats
  and every feature.
- **Pure** plays exactly as the board does. **Enhanced** (the default) adds free play, the board's own. Every other feature is a switch
  of its own.
- **Start at stage**: a new game of Stage starts at any of the map's 45 stages, and goes on from there.
- **Alternative modes**, at the head of the in-game menu:
  - **Score attack**: one player, one credit and Stage from its first stage, no continue and no cheats; the best score is kept.
  - **Stage viewer**: any of the 45 stages with nobody on it and no balls, with its music.
  - **Model viewer**: the gunner (turned with your controls, or going through any of its animations, the ones of the other screens too),
    player 2's, or the winged beast, on any stage or on white or black, at any size.
  - **Attract mode**: the game's own show on a loop, with its sound on: all of it, or only the title, how to play, the demonstrations, or
    the rankings.
- **Custom soundtrack**: your own music files in place of the board's music ([how](../../docs/SOUNDTRACK.md),
  [its songs' names](../../docs/SONGS.md#puzz-loop-2)).
- **The three rankings** and the best score are kept from one play to the next, which the board does not do.
- **Cheats**: no game over (the balls stop short of the middle; not in Versus), slower balls (3/4, 1/2 or 1/4 of their speed), and fewer
  colours (4, 3, 2 or 1).
- **Slowdown** (the Game page): arcade perfect, the default: the game slows where and as much as the board does
  ([docs/TIMING.md](../../docs/TIMING.md)); or none: the processor overclocked, and the game seldom slows.
- **Straight to the title**: at a start or a reset, the board's tests, its warning and the maker's name run unseen.
- Your ROM set is only ever read. Settings, save states and the rankings go in your own user folder, or beside the launcher in
  [portable mode](../../docs/LAUNCHER.md#portable-mode).

![A course of the map is chosen](../../docs/screenshots/pzloop2/route.png)

![The model viewer: the winged beast](../../docs/screenshots/pzloop2/model-viewer.png)

## The board's settings

What the board's test menu sets, on the Board page, each "As the board is set" unless you choose. A new board has the settings in
bold.

| Setting | Choices |
| --- | --- |
| Difficulty | 1 (easiest) to 8 (hardest); **4** |
| Versus: wins | 1, **2**, 3 |
| Versus: balls | 100, **200**, 300 |
| Continue | Off, **on** |
| Demo sound | Off, **on** |
| Lever | **8 ways**, 2 ways |

## What you need

- The ROM set `pzloop2` (*Puzz Loop 2*, CPS-2, Europe 010302) with its key: `pzloop2.zip`, or a folder with the set's files. The launcher
  checks every file by checksum and tells you which is missing or different. The Japanese sets will not do yet.
- One of: macOS 13 or later (Apple silicon or Intel); Linux x86_64 or arm64, or SteamOS; Windows 10 or 11, 64-bit.

## Building from source

With your own ROM set in `rom/pzloop2/` (ignored by Git), from the repository's top:

```sh
make GAME=pzloop2            # twice the first time
make GAME=pzloop2 explore    # finds more of the game's code by made-up play, if you want it
make GAME=pzloop2 run
make GAME=pzloop2 check
```

[PROGRESS.md](PROGRESS.md) has what was found of the game; [docs/BUILDING.md](../../docs/BUILDING.md) has every platform.

## License and credits

GPL-3.0-only (see [LICENSE](../../LICENSE)); [THIRD_PARTY_NOTICES.md](../../THIRD_PARTY_NOTICES.md) lists what comes
from other projects. The repository holds no game data: the names header's addresses are numbers.
