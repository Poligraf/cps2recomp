# Capcom World 2 Recomp

> Part of **[CPS-2 Recomp](../../README.md)**: one download and one launcher for every Capcom arcade game this
> project has ported. This page is about Capcom World 2; the [main page](../../README.md) says how to download and play.

An unofficial native PC port of the arcade game *Adventure Quiz: Capcom World 2* (Capcom, 1992, CPS-1 board) for macOS, Linux
(Steam Deck included) and Windows, made by static recompilation: one or two of four heroes cross a kingdom by the throw of a die, over
three courses, and beat the Capcom characters they stop at by answering questions. With a start at any stage, a stage viewer, score
attack, free play and cheats.

> **Early.** Made-up play has gone through the three courses to the ending with the cheats, and the code is checked frame by frame
> against the interpreter, but nobody has played it from start to end by hand yet, and its sound has not been listened to. Please
> [report what you find](https://github.com/tmcleroy/cps2recomp/issues).

**The game is in Japanese**, its questions too: it came out in Japan alone, and there is no translation in it.

**No game files are included.** You need your own copy of the game: the arcade ROM set `cworld2j` (CPS-1, Japan 920611),
from a board you own. This project cannot help you get one.

This project is not affiliated with, endorsed by, or sponsored by Capcom. *Capcom World* is a trademark of its owner.

![The title](../../docs/screenshots/cworld2j/title.png)

![The four heroes](../../docs/screenshots/cworld2j/select.png)

![A question](../../docs/screenshots/cworld2j/question.png)

## The controls

Four buttons and no stick, as the arcade's: **Answer 1** to **Answer 4**, from the top. They choose in its menus and throw the die,
too.

## What it is

The game's 68000 program is translated ahead of time into C++ and compiled into the port, and so is its sound program. What
the program expects of the board is code written for this project, not an emulator: the CPS-1's video, its inputs, its switches
and its sound chips.

- **One or two players together**, at one machine or **online** (rollback, as the other games).
- An in-game menu (Esc or `F1`; on a gamepad, the left stick's click or Start and Select together) with save states, speed
  (1/8 to 8x: slow motion), pause and frame advance, rapid fire, run-ahead, the slowdown (arcade perfect or none), the cheats
  and every feature.
- **Pure** plays exactly as the board does. **Enhanced** (the default) adds free play, the board's own. Every other feature is a switch
  of its own.
- **Start at stage**: a new game begins at any of the sixteen stages of the three courses (beginner, normal and expert).
- **Alternative modes**, at the head of the in-game menu:
  - **Score attack**: one player and one credit from the start, no continue and no cheats; the best score is kept.
  - **Stage viewer**: any of the sixteen stages with nobody on it, along its way with the stick or by itself, with its music.
  - **Attract mode**: the game's own show on a loop, with its sound on: all of it, or only the story, the title, the four heroes or the ranking.
- **Custom soundtrack**: your own music files in place of the board's music ([how](../../docs/SOUNDTRACK.md),
  [its songs' names](../../docs/SONGS.md#capcom-world-2)).
- **The ranking** is kept from one play to the next, which the board does not do.
- **Cheats**: the right answer marked, no clock, one right answer wins, infinite vitality, and what the die shows.
- **Slowdown** (the Game page): arcade perfect, the default: the game slows where and as much as the board does
  ([docs/TIMING.md](../../docs/TIMING.md)); or none: the processor overclocked, and the game seldom slows.
- **Straight to the title**: at a start or a reset, the board's tests, its notices and the story run unseen.
- Your ROM set is only ever read. Settings, save states and the ranking go in your own user folder, or beside the launcher in
  [portable mode](../../docs/LAUNCHER.md#portable-mode).

![Dr. Wily, at the end of the first stage](../../docs/screenshots/cworld2j/stage.png)

## The board's settings

The board's DIP switches, on the Board page, each "As the board is set" unless you choose. A new board has the settings in
bold.

| Setting | Choices |
| --- | --- |
| Difficulty | **0** to 4 |
| Extra vitality (how easily more is won) | Easy, **normal**, difficult |
| Vitality (the mistakes a player starts with) | 1 to 5: **3** |
| Continues | Off, **on** |
| Demo sound | Off, **on** |
| 2 coins to start | **Off**, on |

## What you need

- The ROM set `cworld2j` (*Adventure Quiz: Capcom World 2*, CPS-1, Japan 920611): `cworld2j.zip`, or a folder with the set's files.
  The launcher checks every file by checksum and tells you which is missing or different. The other two sets are the same game
  on other boards, in other files: they will not do.
- One of: macOS 13 or later (Apple silicon or Intel); Linux x86_64 or arm64, or SteamOS; Windows 10 or 11, 64-bit.

## Building from source

With your own ROM set in `rom/cworld2j/` (ignored by Git), from the repository's top:

```sh
make GAME=cworld2j            # twice the first time
make GAME=cworld2j explore    # finds more of the game's code by made-up play, if you want it
make GAME=cworld2j run
make GAME=cworld2j check
```

[PROGRESS.md](PROGRESS.md) has what was found of the game; [docs/BUILDING.md](../../docs/BUILDING.md) has every platform.

## License and credits

GPL-3.0-only (see [LICENSE](../../LICENSE)); [THIRD_PARTY_NOTICES.md](../../THIRD_PARTY_NOTICES.md) lists what comes
from other projects. The repository holds no game data: the names header's addresses are numbers.
