# Gulun.Pa! Recomp

> Part of **[CPS-2 Recomp](../../README.md)**: one download and one launcher for every Capcom arcade game this
> project has ported. This page is about Gulun.Pa!; the [main page](../../README.md) says how to download and play.

An unofficial native PC port of the arcade game *Gulun.Pa!* (Capcom, 1993, a prototype on its CPS-1 board) for macOS, Linux (Steam Deck
included) and Windows, made by static recompilation: a ring turns four critters at a time, four or more of a colour in a line, straight or
slanted, go, and new rows come up from below. For one player, or two against each other or side by side. With a start at any level, a
viewer of its pictures, score attack, free play and cheats.

> **Early.** Made-up play has climbed all the levels, from the first to the 99th, and the code is checked frame by frame against the
> interpreter, but nobody has played it from start to end by hand yet, and its sound has not been listened to. Please
> [report what you find](https://github.com/tmcleroy/cps2recomp/issues).

> **A prototype.** The game was tested and never sold: what the board has is what there is. It has no ending (the levels stop at 99, and the
> game goes on), and more songs than it plays.

**No game files are included.** You need your own copy of the game: the arcade ROM set `gulunpa` (CPS-1, Japan 931220 L, prototype),
from a board you own. This project cannot help you get one.

This project is not affiliated with, endorsed by, or sponsored by Capcom. *Gulun.Pa!* is a trademark of its owner.

![The title](../../docs/screenshots/gulunpa/title.png)

![Against each other](../../docs/screenshots/gulunpa/versus.png)

![Alone, at level 44](../../docs/screenshots/gulunpa/alone.png)

## The controls

The stick and two buttons, as the arcade's: the stick moves the ring, and the buttons turn the four critters in it one way or the other. Down,
held, brings a row up.

## What it is

The game's 68000 program is translated ahead of time into C++ and compiled into the port, and so is its sound program. What
the program expects of the board is code written for this project, not an emulator: the CPS-1's video, its inputs, its switches
and its sound chips.

- **All three of the game's modes**: alone, two players **against each other** (a full gauge pushes the other's space up), and two
  players **side by side**, at one machine or **online** (rollback, as the other games).
- An in-game menu (Esc or `F1`; on a gamepad, the left stick's click or Start and Select together) with save states, speed
  (1/8 to 8x: slow motion), pause and frame advance, rapid fire, run-ahead, the slowdown (arcade perfect or none), the cheats
  and every feature.
- **Pure** plays exactly as the board does. **Enhanced** (the default) adds free play, which the program has the words for but no way to
  turn on. Every other feature is a switch of its own.
- **Start at level**: a new game starts at any of the 99 levels, with its speed, its picture and its music.
- **Music**: a game's music can be any of the board's other songs, twenty-one of them, which it only plays in its test menu.
- **Alternative modes**, at the head of the in-game menu:
  - **Score attack**: one player, alone from level 1, no cheats; the best score is kept.
  - **Stage viewer**: the five pictures behind the players, with nothing over them, with the music.
  - **Attract mode**: the game's own show on a loop, with its sound on: all of it, or only the title, how to play, the demonstration, or the
    rankings.
- **Custom soundtrack**: your own music files in place of the board's music ([how](../../docs/SOUNDTRACK.md),
  [its songs' names](../../docs/SONGS.md#gulunpa)).
- **The two rankings** (alone, and against each other) and the best score are kept from one play to the next, which the board does not do.
- **Cheats**: no game over (a space full to its top is emptied but for its lowest rows; not against each other), rows that wait for Down, and
  fewer colours (six, five, four or three).
- **Slowdown** (the Game page): arcade perfect, the default: the game slows where and as much as the board does
  ([docs/TIMING.md](../../docs/TIMING.md)); or none: the processor overclocked, and the game seldom slows.
- **Straight to the title**: at a start or a reset, the board's tests and its warning run unseen.
- Your ROM set is only ever read. Settings, save states and the rankings go in your own user folder, or beside the launcher in
  [portable mode](../../docs/LAUNCHER.md#portable-mode).

There is no model viewer: the critters are of the letters' tiles, on a scroll screen, and it shows objects.

![How to play](../../docs/screenshots/gulunpa/how-to-play.png)

![The stage viewer: levels 60 to 79](../../docs/screenshots/gulunpa/stage-viewer.png)

## The board's settings

What the board's DIP switches set, on the Board page, each "As the board is set" unless you choose. This port's board has the settings in
bold.

| Setting | Choices |
| --- | --- |
| Difficulty | 1 (easiest), 2, 3, **4**, 5, 6, 7, 8 (hardest) |
| Demo sound | Off, **on** |

## What you need

- The ROM set `gulunpa` (*Gulun.Pa!*, CPS-1, Japan 931220 L, prototype): `gulunpa.zip`, or a folder with the set's files. The launcher checks
  every file by checksum and tells you which is missing or different.
- One of: macOS 13 or later (Apple silicon or Intel); Linux x86_64 or arm64, or SteamOS; Windows 10 or 11, 64-bit.

## Building from source

With your own ROM set as `rom/gulunpa.zip` (ignored by Git), from the repository's top:

```sh
make GAME=gulunpa ROM=rom/gulunpa.zip            # twice the first time
make GAME=gulunpa ROM=rom/gulunpa.zip explore    # finds more of the game's code by made-up play, if you want it
make GAME=gulunpa ROM=rom/gulunpa.zip run
make GAME=gulunpa ROM=rom/gulunpa.zip check
```

[PROGRESS.md](PROGRESS.md) has what was found of the game; [docs/BUILDING.md](../../docs/BUILDING.md) has every platform.

## License and credits

GPL-3.0-only (see [LICENSE](../../LICENSE)); [THIRD_PARTY_NOTICES.md](../../THIRD_PARTY_NOTICES.md) lists what comes
from other projects. The repository holds no game data: the names header's addresses are numbers.
