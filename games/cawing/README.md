# Carrier Air Wing Recomp

> Part of **[CPS-2 Recomp](../../README.md)**: one download and one launcher for every Capcom arcade game this
> project has ported. This page is about Carrier Air Wing; the [main page](../../README.md) says how to download and play.

An unofficial native PC port of the arcade game *Carrier Air Wing* (Capcom, 1990, CPS-1 board; *U.S. Navy* in Japan) for macOS, Linux
(Steam Deck included) and Windows, made by static recompilation: one or two of a carrier's three planes fly ten missions against
Rabu, on fuel that runs down, and buy their weapons in the hangar with what they have shot down. With a training mode, hit boxes, a start
at any mission, score attack, boss rush, stage and model viewers, free play and cheats.

> **Early.** Made-up play has flown all ten missions to the ending and the code is checked frame by frame against the
> interpreter, but nobody has played it from start to end by hand yet, and its sound has not been listened to. Please
> [report what you find](https://github.com/tmcleroy/cps2recomp/issues).

**No game files are included.** You need your own copy of the game: the arcade ROM set `cawing` (CPS-1, World 901012),
from a board you own. This project cannot help you get one.

This project is not affiliated with, endorsed by, or sponsored by Capcom. *Carrier Air Wing* is a trademark of Capcom.

![The title](../../docs/screenshots/cawing/title.png)

![Mission 1: the bomber at its end](../../docs/screenshots/cawing/bomber.png)

![Mission 8: the armoured train](../../docs/screenshots/cawing/train.png)

## The controls

The stick and two buttons, as the arcade's: **Shot**, and **Special**, which fires the plane's special weapon.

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
- **Training mode**: any mission, from its start or straight at its boss, with the plane, the fuel and the gun's level you choose.
  One button (Backspace, or a gamepad's left shoulder) puts it back as it began, at once; another replays your last attempt. Its aids:
  a readout of the fuel and the money, and a summary when a boss comes and at each mission's end.
  [All about training mode](../../docs/PRACTICE.md)
- **Hit boxes**, on the Cheats page and in every mode, the board's own game too: the planes', the enemies' and their shots', each a
  switch of its own.
- **Alternative modes**, at the head of the in-game menu:
  - **Score attack**: one player and one credit from the first mission, no continue and no cheats; the best score is kept.
  - **Caravan**: a score attack against the clock: two, three or five minutes; the best score is kept for each length.
  - **Boss rush**: every boss in turn, the way between them run unseen; the best score is kept, and the time.
  - **Stage viewer**: a mission going by with nobody on it, at the speed you choose, or as the controls take it.
  - **Model viewer**: the three planes (flown with your controls, or in any of their pictures) and 50 of those they fight, from the fighters
    to the space shuttle, over any mission or on white or black, at any size.
  - **Attract mode**: the game's own show on a loop, with its sound on: all of it, or only the demonstrations.
- **Start at mission**: a new game starts at any of the ten, with the money and the gun's level the game gives a player who joins there.
- **Custom soundtrack**: your own music files in place of the board's music ([how](../../docs/SOUNDTRACK.md),
  [its songs' names](../../docs/SONGS.md#carrier-air-wing)).
- **The ranking** and the best score are kept from one play to the next, which the board does not do.
- **Cheats**: infinite fuel, special weapons that never run out, the gun always at its highest level, a full purse in the hangar, and
  one-hit knockouts.
- **Slowdown** (the Game page): arcade perfect, the default: the game slows where and as much as the board does
  ([docs/TIMING.md](../../docs/TIMING.md)); or none: the processor overclocked, and the game seldom slows.
- **Straight to the title**: at a start or a reset, the board's tests and its warning run unseen.
- Your ROM set is only ever read. Settings, save states and the ranking go in your own user folder, or beside the launcher in
  [portable mode](../../docs/LAUNCHER.md#portable-mode).

![The hit boxes](../../docs/screenshots/cawing/hitboxes.png)

![The model viewer: the great helicopter, over mission 5](../../docs/screenshots/cawing/model-viewer.png)

## The board's settings

The board's DIP switches, on the Board page, each "As the board is set" unless you choose. A new board has the settings in
bold.

| Setting | Choices |
| --- | --- |
| Enemies | 1 (easiest) to 8 (hardest); **4** |
| Damage | Small, **normal**, big, biggest |
| Continues | Off, **on** |
| Demo sound | Off, **on** |

## What you need

- The ROM set `cawing` (*Carrier Air Wing*, CPS-1, World 901012): `cawing.zip`, or a folder with the set's files. The launcher checks every
  file by checksum and tells you which is missing or different. The USA and Japanese sets (*U.S. Navy*) will not do yet.
- One of: macOS 13 or later (Apple silicon or Intel); Linux x86_64 or arm64, or SteamOS; Windows 10 or 11, 64-bit.

## Building from source

With your own ROM set in `rom/cawing/` (ignored by Git), from the repository's top:

```sh
make GAME=cawing            # twice the first time
make GAME=cawing explore    # finds more of the game's code by made-up play, if you want it
make GAME=cawing run
make GAME=cawing check
```

[PROGRESS.md](PROGRESS.md) has what was found of the game; [docs/BUILDING.md](../../docs/BUILDING.md) has every platform.

## License and credits

GPL-3.0-only (see [LICENSE](../../LICENSE)); [THIRD_PARTY_NOTICES.md](../../THIRD_PARTY_NOTICES.md) lists what comes
from other projects. The repository holds no game data: the names header's addresses are numbers.
