# Three Wonders Recomp

> Part of **[CPS-2 Recomp](../../README.md)**: one download and one launcher for every Capcom arcade game this
> project has ported. This page is about Three Wonders; the [main page](../../README.md) says how to download and play.

An unofficial native PC port of the arcade game *Three Wonders* (Capcom, 1991, CPS-1 board) for macOS, Linux
(Steam Deck included) and Windows, made by static recompilation. It is three games on one board, for one or two players:
**Midnight Wanderers**, a run-and-jump adventure, **Chariot**, a horizontal shooter with the same two heroes, and **Don't Pull**, a puzzle of
blocks to push. With a start at any stage of each, hit boxes, stage and model viewers, free play and cheats.

> **Early.** Made-up play has gone through each of the three games to its ending (all thirty-two rounds of Don't Pull), and the code is
> checked frame by frame against the interpreter, but nobody has played them from start to end by hand yet, and their sound has not been
> listened to. Please
> [report what you find](https://github.com/tmcleroy/cps2recomp/issues).

**No game files are included.** You need your own copy of the game: the arcade ROM set `3wonders` (CPS-1, World 910520),
from a board you own. This project cannot help you get one.

This project is not affiliated with, endorsed by, or sponsored by Capcom. *Three Wonders* is a trademark of its owner.

![The choice of a game](../../docs/screenshots/3wonders/title.png)

![Midnight Wanderers](../../docs/screenshots/3wonders/wanderers.png)

![Chariot](../../docs/screenshots/3wonders/chariot.png)

![Don't Pull](../../docs/screenshots/3wonders/dont-pull.png)

## The controls

The stick and two buttons, as the arcade's: **Shot** and **Jump**. Start (or a coin) brings the choice of a game: left and right, then Start.

- **Midnight Wanderers**: Shot shoots, eight ways with the stick; Jump jumps, and slides with the stick down.
- **Chariot**: hold Shot to shoot; Jump spends three parts of the dragon's tail on a stronger attack.
- **Don't Pull**: Shot pushes the block in front, to crush what is behind it.

## What it is

The game's 68000 program is translated ahead of time into C++ and compiled into the port, and so is its sound program. What
the program expects of the board is code written for this project, not an emulator: the CPS-1's video, its inputs, its DIP
switches and its sound chips.

- **One or two players together**, at one machine or **online** (rollback, as the other games), in all three games.
- An in-game menu (Esc or `F1`; on a gamepad, the left stick's click or Start and Select together) with save states, speed
  (1/8 to 8x: slow motion), pause and frame advance, rapid fire, run-ahead, the slowdown (arcade perfect or none), the cheats
  and every feature.
- **Pure** plays exactly as the board does. **Enhanced** (the default) adds free play, the board's own. Every other feature is a switch
  of its own.
- **Start at a stage**: a new game starts at any of the five stages of Midnight Wanderers, the seven of Chariot or the thirty-two
  rounds of Don't Pull. Each game has its own choice.
- **Hit boxes**, on the Cheats page: what each game tests, as it tests it. Blue is where players and enemies can be hit; red is what
  harms: shots, and what only the players touch.
- **Alternative modes**, at the head of the in-game menu:
  - **Score attack**: one player, one credit and the game you choose from its first stage, no continue and no cheats; each of the three keeps
    its own best score.
  - **Stage viewer**: any stage or round of the three games with nobody on it, with its music.
  - **Model viewer**: Lou and Siva as they are in Midnight Wanderers and in Chariot, and the two of Don't Pull, moved with your
    controls or going through any of their animations, on any stage of their game or on white or black, at any size.
  - **Attract mode**: the game's own show on a loop, with its sound on: all of it, or only the opening, the demonstrations with their
    stories, or the rankings.
- **Custom soundtrack**: your own music files in place of the board's music ([how](../../docs/SOUNDTRACK.md),
  [its songs' names](../../docs/SONGS.md#three-wonders)).
- **The three rankings** are kept from one play to the next, which the board does not do.
- **Cheats**: invincibility, infinite lives, infinite time (Midnight Wanderers and Don't Pull), and full power (Chariot: the longest tail and both wings).
- **Slowdown** (the Game page): arcade perfect, the default: the game slows where and as much as the board does
  ([docs/TIMING.md](../../docs/TIMING.md)); or none: the processor overclocked, and the game seldom slows.
- **Straight to the title**: at a start or a reset, the board's tests and its warning run unseen.
- Your ROM set is only ever read. Settings, save states and the rankings go in your own user folder, or beside the launcher in
  [portable mode](../../docs/LAUNCHER.md#portable-mode).

![The hit boxes](../../docs/screenshots/3wonders/hitboxes.png)

![The model viewer](../../docs/screenshots/3wonders/model-viewer.png)

## The board's settings

What the board's DIP switches set, on the Board page, each "As the board is set" unless you choose. A new board has the settings in
bold.

| Setting | Choices |
| --- | --- |
| Difficulty, of each of the three games | Easy, **normal**, hard, hardest |
| Lives, of each of the three games | 1, 2, 3, 5 (Midnight Wanderers **2**, Chariot **3**, Don't Pull **3**) |
| Continues | Off, **on** |
| Demo sound | Off, **on** |

## What you need

- The ROM set `3wonders` (*Three Wonders*, CPS-1, World 910520): `3wonders.zip`, or a folder with the set's files. The launcher checks every
  file by checksum and tells you which is missing or different. The other sets (World 910513, USA, Japan) will not do yet.
- One of: macOS 13 or later (Apple silicon or Intel); Linux x86_64 or arm64, or SteamOS; Windows 10 or 11, 64-bit.

## Building from source

With your own ROM set in `rom/3wonders/` (ignored by Git), from the repository's top:

```sh
make GAME=3wonders            # twice the first time
make GAME=3wonders explore    # finds more of the game's code by made-up play, if you want it
make GAME=3wonders run
make GAME=3wonders check
```

[PROGRESS.md](PROGRESS.md) has what was found of the game; [docs/BUILDING.md](../../docs/BUILDING.md) has every platform.

## License and credits

GPL-3.0-only (see [LICENSE](../../LICENSE)); [THIRD_PARTY_NOTICES.md](../../THIRD_PARTY_NOTICES.md) lists what comes
from other projects. The repository holds no game data: the names header's addresses are numbers.
