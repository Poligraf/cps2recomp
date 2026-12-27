# U.N. Squadron Recomp

> Part of **[CPS-2 Recomp](../../README.md)**: one download and one launcher for every Capcom arcade game this
> project has ported. This page is about U.N. Squadron; the [main page](../../README.md) says how to download and play.

An unofficial native PC port of the arcade game *U.N. Squadron* (Capcom, 1989, CPS-1 board; *Area 88* in Japan) for macOS, Linux
(Steam Deck included) and Windows, made by static recompilation: one or two of three pilots fly ten missions against the arms dealers
of Project 4, and buy their weapons in a shop with what they have shot down. With a training mode, hit boxes, a start at any
mission, score attack, boss rush, stage and model viewers, free play and cheats.

> **Early.** Made-up play has flown all ten missions to the ending and the code is checked frame by frame against the
> interpreter, but nobody has played it from start to end by hand yet, and its sound has not been listened to. Please
> [report what you find](https://github.com/tmcleroy/cps2recomp/issues).

**No game files are included.** You need your own copy of the game: the arcade ROM set `unsquad` (CPS-1, USA),
from a board you own. This project cannot help you get one.

This project is not affiliated with, endorsed by, or sponsored by Capcom. *U.N. Squadron* is a trademark of Capcom.

![The title](../../docs/screenshots/unsquad/title.png)

![The stealth bomber of mission 2](../../docs/screenshots/unsquad/stealth.png)

![The battleship of mission 8](../../docs/screenshots/unsquad/battleship.png)

## The controls

The stick and two buttons, as the arcade's: **Shot**, and **Special**, which fires the weapon bought in the shop.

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
- **Training mode**: any mission, from its start or straight at its boss, with the pilot, the vitality and the gun's level you choose.
  One button (Backspace, or a gamepad's left shoulder) puts it back as it began, at once; another replays your last attempt. Its aids:
  a readout of the vitality and the money, and a summary when a boss comes and at each mission's end.
  [All about training mode](../../docs/PRACTICE.md)
- **Hit boxes**, on the Cheats page and in every mode, the board's own game too: the planes', the enemies' and their shots', each a
  switch of its own.
- **Alternative modes**, at the head of the in-game menu:
  - **Score attack**: one player and one credit from the first mission, no continue and no cheats; the best score is kept.
  - **Caravan**: a score attack against the clock: two, three or five minutes; the best score is kept for each length.
  - **Boss rush**: every boss in turn, the way between them run unseen; the best score is kept, and the time.
  - **Stage viewer**: a mission going by with nobody on it, at the speed you choose, or as the controls take it.
  - **Model viewer**: the three pilots' planes (flown with your controls, or in any of their pictures) and 43 of those they fight, from
    the helicopters to the airliner, over any mission or on white or black, at any size.
  - **Attract mode**: the game's own show on a loop, with its sound on: all of it, or only the demonstrations.
- **Start at mission**: a new game starts at any of the ten, with its shop before it; or at the special mission, which this set has and
  never plays.
- **Custom soundtrack**: your own music files in place of the board's music ([how](../../docs/SOUNDTRACK.md),
  [its songs' names](../../docs/SONGS.md#un-squadron)).
- **The ranking** and the best score are kept from one play to the next, which the board does not do.
- **Cheats**: infinite vitality, special weapons that never run out, the gun always at its highest level, $999,000 at every shop, and
  one-hit knockouts.
- **Slowdown** (the Game page): arcade perfect, the default: the game slows where and as much as the board does
  ([docs/TIMING.md](../../docs/TIMING.md)); or none: the processor overclocked, and the game seldom slows.
- **Straight to the title**: at a start or a reset, the board's memory test runs unseen.
- Your ROM set is only ever read. Settings, save states and the ranking go in your own user folder, or beside the launcher in
  [portable mode](../../docs/LAUNCHER.md#portable-mode).

![The hit boxes](../../docs/screenshots/unsquad/hitboxes.png)

![The model viewer: the transport plane over mission 8](../../docs/screenshots/unsquad/model-viewer.png)

## The board's settings

The board's DIP switches, on the Board page, each "As the board is set" unless you choose. A new board has the settings in
bold.

| Setting | Choices |
| --- | --- |
| Difficulty | Super easy, very easy, easy, **normal**, difficult, very difficult, super difficult, ultra super difficult |
| Damage | Small, **normal**, big, biggest |
| Continues | Off, **on** |
| Demo sound | Off, **on** |

## What you need

- The ROM set `unsquad` (*U.N. Squadron*, CPS-1, USA): `unsquad.zip`, or a folder with the set's files. The launcher checks every
  file by checksum and tells you which is missing or different. The Japanese sets, *Area 88*, will not do yet.
- One of: macOS 13 or later (Apple silicon or Intel); Linux x86_64 or arm64, or SteamOS; Windows 10 or 11, 64-bit.

## Building from source

With your own ROM set in `rom/unsquad/` (ignored by Git), from the repository's top:

```sh
make GAME=unsquad            # twice the first time
make GAME=unsquad explore    # finds more of the game's code by made-up play, if you want it
make GAME=unsquad run
make GAME=unsquad check
```

[PROGRESS.md](PROGRESS.md) has what was found of the game; [docs/BUILDING.md](../../docs/BUILDING.md) has every platform.

## License and credits

GPL-3.0-only (see [LICENSE](../../LICENSE)); [THIRD_PARTY_NOTICES.md](../../THIRD_PARTY_NOTICES.md) lists what comes
from other projects. The repository holds no game data: the names header's addresses are numbers.
