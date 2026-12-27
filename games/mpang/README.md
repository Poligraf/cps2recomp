# Mighty! Pang Recomp

> Part of **[CPS-2 Recomp](../../README.md)**: one download and one launcher for every Capcom arcade game this
> project has ported. This page is about Mighty! Pang; the [main page](../../README.md) says how to download and play.

An unofficial native PC port of the arcade game *Mighty! Pang* (Mitchell, 2000, on Capcom's CPS-2 board) for macOS, Linux
(Steam Deck included) and Windows, made by static recompilation: one or two hunters split the balls that bounce around
22 places of the world, with a harpoon that only goes straight up. With a start at any stage of the Tour, hit boxes, stage and
model viewers, free play and cheats.

> **Early.** Made-up play has gone to the end of all three modes and the code is checked frame by frame against the
> interpreter, but nobody has played it from start to end by hand yet, and its sound has not been listened to. Please
> [report what you find](https://github.com/tmcleroy/cps2recomp/issues).

**No game files are included.** You need your own copy of the game: the arcade ROM set `mpang` (CPS-2, Europe 001010),
from a board you own. This project cannot help you get one.

This project is not affiliated with, endorsed by, or sponsored by Capcom or Mitchell. *Mighty! Pang* is a trademark of its owner.

![The title](../../docs/screenshots/mpang/title.png)

![The Tour: Kilimanjaro](../../docs/screenshots/mpang/kilimanjaro.png)

![Panic](../../docs/screenshots/mpang/panic.png)

## The controls

The stick and one button, as the arcade's: **Shot**. Left and right walk, up and down climb a ladder. A shot goes straight up from
where the hunter stands, and its rope hits as well as its point.

## What it is

The game's 68000 program is translated ahead of time into C++ and compiled into the port, and so is its sound program. What
the program expects of the board is code written for this project, not an emulator: the CPS-2's video, its inputs, its settings
memory and its sound chip.

- **One or two players together**, at one machine or **online** (rollback, as the other games), in all three of the game's modes:
  **Tour** (57 stages), **Panic** and **Expert**.
- An in-game menu (Esc or `F1`; on a gamepad, the left stick's click or Start and Select together) with save states, speed
  (1/8 to 8x: slow motion), pause and frame advance, rapid fire, run-ahead, the slowdown (arcade perfect or none), the cheats
  and every feature.
- **Pure** plays exactly as the board does. **Enhanced** (the default) adds free play, the board's own. Every other feature is a switch
  of its own.
- **Start at stage**: a new Tour starts at any of its stages, on either of the two ways it has from stage 16 to 24, where the board
  gives a choice of places on its map.
- **Hit boxes**, on the Cheats page: what the game tests, as it tests it. Blue is where a player can be hit; red is the balls, the
  animals, and the players' shots with their ropes.
- **Alternative modes**, at the head of the in-game menu:
  - **Score attack**: one player, one credit and the Tour from its first stage, no continue and no cheats; the best score is kept.
  - **Stage viewer**: any stage of the Tour with nobody on it, with its music.
  - **Model viewer**: player 1's hunter (moved with your controls, or going through any of his animations), player 2's, or one of the
    three animals that get in the way, on any stage or on white or black, at any size.
  - **Attract mode**: the game's own show on a loop, with its sound on: all of it, or only the title, the demonstrations, how to
    play, or the rankings.
- **Custom soundtrack**: your own music files in place of the board's music ([how](../../docs/SOUNDTRACK.md),
  [its songs' names](../../docs/SONGS.md#mighty-pang)).
- **The three rankings** and the best score are kept from one play to the next, which the board does not do.
- **Cheats**: invincibility, infinite lives, infinite time, and one weapon for good (the harpoon, the double harpoon, the power wire or
  the vulcan missile).
- **Slowdown** (the Game page): arcade perfect, the default: the game slows where and as much as the board does
  ([docs/TIMING.md](../../docs/TIMING.md)); or none: the processor overclocked, and the game seldom slows.
- **Straight to the title**: at a start or a reset, the board's tests, its warning and the maker's name run unseen.
- Your ROM set is only ever read. Settings, save states and the rankings go in your own user folder, or beside the launcher in
  [portable mode](../../docs/LAUNCHER.md#portable-mode).

![The hit boxes](../../docs/screenshots/mpang/hitboxes.png)

![The model viewer: the dog, at the Great Wall](../../docs/screenshots/mpang/model-viewer.png)

## The board's settings

What the board's test menu sets, on the Board page, each "As the board is set" unless you choose. A new board has the settings in
bold.

| Setting | Choices |
| --- | --- |
| Difficulty | 1 (easiest) to 8 (hardest); **4** |
| Lives | 1, 2, **3**, 4, 5 |
| Continue | Off, **on** |
| Demo sound | Off, **on** |

## What you need

- The ROM set `mpang` (*Mighty! Pang*, CPS-2, Europe 001010) with its key: `mpang.zip`, or a folder with the set's files. The launcher
  checks every file by checksum and tells you which is missing or different. The USA, Asian and Japanese sets and the other European one
  will not do yet.
- One of: macOS 13 or later (Apple silicon or Intel); Linux x86_64 or arm64, or SteamOS; Windows 10 or 11, 64-bit.

## Building from source

With your own ROM set in `rom/mpang/` (ignored by Git), from the repository's top:

```sh
make GAME=mpang            # twice the first time
make GAME=mpang explore    # finds more of the game's code by made-up play, if you want it
make GAME=mpang run
make GAME=mpang check
```

[PROGRESS.md](PROGRESS.md) has what was found of the game; [docs/BUILDING.md](../../docs/BUILDING.md) has every platform.

## License and credits

GPL-3.0-only (see [LICENSE](../../LICENSE)); [THIRD_PARTY_NOTICES.md](../../THIRD_PARTY_NOTICES.md) lists what comes
from other projects. The repository holds no game data: the names header's addresses are numbers.
