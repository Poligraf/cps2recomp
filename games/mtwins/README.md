# Mega Twins Recomp

> Part of **[CPS-2 Recomp](../../README.md)**: one download and one launcher for every Capcom arcade game this
> project has ported. This page is about Mega Twins; the [main page](../../README.md) says how to download and play.

An unofficial native PC port of the arcade game *Mega Twins* (Capcom, 1990, CPS-1 board; *Chiki Chiki Boys* in Japan) for macOS, Linux
(Steam Deck included) and Windows, made by static recompilation: the king's twin sons, fifteen years after a monster took their
land, look for the Dragon Blue Eyes on the earth, in the heavens and under the sea, and carry the fight to Monster Castle. With a start
at any round, hit boxes, round and model viewers, free play and cheats.

> **Early.** Made-up play has gone through every round to the ending and the code is checked frame by frame against the
> interpreter, but nobody has played it from start to end by hand yet, and its sound has not been listened to. Please
> [report what you find](https://github.com/tmcleroy/cps2recomp/issues).

**No game files are included.** You need your own copy of the game: the arcade ROM set `mtwins` (CPS-1, World 900619),
from a board you own. This project cannot help you get one.

This project is not affiliated with, endorsed by, or sponsored by Capcom. *Mega Twins* is a trademark of its owner.

![The title](../../docs/screenshots/mtwins/title.png)

![The winged turtle of the heavens](../../docs/screenshots/mtwins/winged-turtle.png)

![The boy with the winds](../../docs/screenshots/mtwins/wind-and-thunder.png)

## The controls

The stick and three buttons, as the arcade's: **Attack**, **Jump** (in the heavens it beats the wings, and under the sea it swims up) and
**Magic**. Magic is a few uses to a life, and another kind of it is found on the way; without any, holding off attacking fills the gauge at the
bottom, and the next blow is as strong as it is full. Down and Jump drops through a ledge.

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
- **Start at round**: a new game starts at any round, those inside Monster Castle and the last one too, with the sword, the vitality and the
  magic of a player who joins there. The board gives a choice of the first three, and only goes on from there.
- **Hit boxes**, on the Cheats page: what the game tests, as it tests it. Blue is where the twins and what they fight can be hit, and red
  what hurts: the swords, the magic, and whatever harms a twin by touching him.
- **Alternative modes**, at the head of the in-game menu:
  - **Score attack**: one player and one credit, no continue and no cheats; the best score is kept.
  - **Stage viewer**: any round with nobody on it, going by at the speed you choose, or as the controls take it.
  - **Model viewer**: the elder twin (moved with your controls, or going through any of his animations), his brother, or any of 41 of
    those they meet, from the beans to the clown of the last battle, on any round or on white or black, at any size.
  - **Attract mode**: the game's own show on a loop, with its sound on: all of it, or only the title, the story, the demonstrations or the
    ranking.
- **Custom soundtrack**: your own music files in place of the board's music ([how](../../docs/SOUNDTRACK.md),
  [its songs' names](../../docs/SONGS.md#mega-twins)).
- **The ranking** and the best score are kept from one play to the next, which the board does not do.
- **Cheats**: infinite lives, infinite vitality, infinite time, infinite magic, full power (the strongest sword and the most vitality) and
  one-hit knockouts.
- **Slowdown** (the Game page): arcade perfect, the default: the game slows where and as much as the board does
  ([docs/TIMING.md](../../docs/TIMING.md)); or none: the processor overclocked, and the game seldom slows.
- **Straight to the title**: at a start or a reset, the board's tests and its warning run unseen.
- Your ROM set is only ever read. Settings, save states and the ranking go in your own user folder, or beside the launcher in
  [portable mode](../../docs/LAUNCHER.md#portable-mode).

![The hit boxes](../../docs/screenshots/mtwins/hitboxes.png)

![The model viewer: the great lantern fish](../../docs/screenshots/mtwins/model-viewer.png)

## The board's settings

The board's DIP switches, on the Board page, each "As the board is set" unless you choose. A new board has the settings in
bold.

| Setting | Choices |
| --- | --- |
| Difficulty | 1 (easiest) to 8 (hardest); **4** |
| Lives | 1, **2**, 3, 4 a credit |
| Continues | Off, **on** |
| Demo sound | Off, **on** |

## What you need

- The ROM set `mtwins` (*Mega Twins*, CPS-1, World 900619): `mtwins.zip`, or a folder with the set's files. The launcher checks every file
  by checksum and tells you which is missing or different. The Japanese set (*Chiki Chiki Boys*) is another program: it will not do yet.
- One of: macOS 13 or later (Apple silicon or Intel); Linux x86_64 or arm64, or SteamOS; Windows 10 or 11, 64-bit.

## Building from source

With your own ROM set in `rom/mtwins/` (ignored by Git), from the repository's top:

```sh
make GAME=mtwins            # twice the first time
make GAME=mtwins explore    # finds more of the game's code by made-up play, if you want it
make GAME=mtwins run
make GAME=mtwins check
```

[PROGRESS.md](PROGRESS.md) has what was found of the game; [docs/BUILDING.md](../../docs/BUILDING.md) has every platform.

## License and credits

GPL-3.0-only (see [LICENSE](../../LICENSE)); [THIRD_PARTY_NOTICES.md](../../THIRD_PARTY_NOTICES.md) lists what comes
from other projects. The repository holds no game data: the names header's addresses are numbers.
