# Forgotten Worlds Recomp

> Part of **[CPS-2 Recomp](../../README.md)**: one download and one launcher for every Capcom arcade game this
> project has ported. This page is about Forgotten Worlds; the [main page](../../README.md) says how to download and play.

An unofficial native PC port of the arcade game *Forgotten Worlds* (Capcom, 1988, CPS-1 board: the first game made for it;
*Lost Worlds* in Japan) for macOS, Linux (Steam Deck included) and Windows, made by static recompilation: two flying soldiers
who shoot all around them, over nine stages with a shop in each and a god at the end of most, with training mode, a boss
rush, hit boxes, stage and model viewers, free play and cheats.

> **Early.** Made-up play has gone through the nine stages to the ending and the code is checked frame by frame against the
> interpreter, but nobody has played it from start to end by hand yet, and its sound has not been listened to. Please
> [report what you find](https://github.com/tmcleroy/cps2recomp/issues).

**No game files are included.** You need your own copy of the game: the arcade ROM set `forgottn` (CPS-1, World, the newer
one), from a board you own. This project cannot help you get one.

This project is not affiliated with, endorsed by, or sponsored by Capcom. *Forgotten Worlds* is a trademark of Capcom.

![The title](../../docs/screenshots/forgottn/title.png)

![Two players over the third stage](../../docs/screenshots/forgottn/two-players.png)

![Two players and the Dust Dragon](../../docs/screenshots/forgottn/dust-dragon.png)

## The controls

The arcade's stick moved the soldier and, turned like a knob, aimed him; its one button fired. Here:

- **Shot** fires; **Turn left** and **Turn right** turn the aim. **Turning speed** (the Game page) says how fast: a whole turn
  in 1.1 seconds unless you choose another.
- Or **Aim with the right stick** (the Game page; on in Enhanced): a gamepad's right stick points where the soldier aims. The
  turn buttons still work. It is quicker than a hand on the arcade's stick, so **Pure** leaves it out.
- Shot pressed twice fast sets off a blast that hurts all there is on the screen, at the price of a bar of vitality.

## What it is

The game's 68000 program is translated ahead of time into C++ and compiled into the port, and so is its sound program. What
the program expects of the board is code written for this project, not an emulator: the CPS-1's video with its two fields of
stars, its inputs, its stick's counters, its switches and its sound chips.

- **One or two players at once**, each with a keyboard layout or a gamepad of their own, and **online** with another player
  (rollback, as the other games).
- An in-game menu (Esc or `F1`; on a gamepad, the left stick's click or Start and Select together) with save states, speed
  (1/8 to 8x: slow motion), pause and frame advance, rapid fire, run-ahead, the slowdown (arcade perfect or none), the cheats
  and every feature.
- **Pure** plays exactly as the board does. **Enhanced** (the default) adds free play and the right stick. Every other feature is
  a switch of its own. (The board has no free play: with it, the port puts a credit in as Start is pressed.)
- **Start at stage**: a new game starts at any of the nine stages.
- **Training mode**: any stage, from its start or straight at its boss, with the vitality you choose. One button (Backspace, or
  a gamepad's left shoulder) puts it back as it began, at once; another replays your last attempt. Its aids: a readout of the
  vitality and the zenny, and a summary when a boss comes and at each stage's end. The cheats work in training mode too.
  [All about training mode →](../../docs/PRACTICE.md)
- **Hit boxes**, on the Cheats page and in every mode, the board's own game too: the one point of a soldier where he is hit
  (green), the enemies (orange) and their shots (yellow), each a switch of its own. The largest bosses' own bodies are tested by
  code of their own, and have none.
- **Alternative modes**, at the head of the in-game menu:
  - **Score attack**: one player and one credit from the first stage, no continue and no cheats; the best score is kept.
  - **Caravan**: a score attack against the clock: two, three or five minutes; the best score in the time is kept.
  - **Boss rush**: every boss in turn, the way between them run unseen; the best score is kept, and the time.
  - **Stage viewer**: a stage scrolling by with nobody on it, at the speed you choose, or as the controls take it.
  - **Model viewer**: either soldier (moved and aimed with your controls), their satellites, or any of 37 enemies and bosses
    alone, on any of the stages or on a plain colour, at any size, going through any of their animations.
  - **Attract mode**: the game's own show on a loop, with its sound on: all of it, or only the demonstrations.
- **Custom soundtrack**: your own music files in place of the board's music ([how](../../docs/SOUNDTRACK.md),
  [its songs' names](../../docs/SONGS.md#forgotten-worlds)).
- **The ranking** is kept from one play to the next, which the board does not do.
- **Cheats**: infinite vitality, a full purse for the shops, and enemies who fall in one hit.
- **Slowdown** (the Game page): arcade perfect, the default: the game slows where and as much as the board does
  ([docs/TIMING.md](../../docs/TIMING.md)); or none: the processor overclocked, and the game seldom slows.
- **Straight to the title**: at a start or a reset, the board's memory test and its warning run unseen.
- Your ROM set is only ever read. Settings, save states and the ranking go in your own user folder, or beside the launcher in
  [portable mode](../../docs/LAUNCHER.md#portable-mode).

![The hit boxes: two players in the first stage](../../docs/screenshots/forgottn/hitboxes.png)

![The model viewer: the Dust Dragon's head, over its stage](../../docs/screenshots/forgottn/model-viewer.png)

## The board's settings

The board's DIP switches, on the Board page, each "As the board is set" unless you choose. A new board has the settings in
bold.

| Setting | Choices |
| --- | --- |
| Difficulty | 1 (easiest) to 8 (hardest); **4 (normal)** |
| Credits to start | **1**, 2 (one goes on with a game either way) |
| Demo sound | Off, **on** |

## What you need

- The ROM set `forgottn` (*Forgotten Worlds*, CPS-1, World, newer): `forgottn.zip`, or a folder with the set's files. The
  launcher checks every file by checksum and tells you which is missing or different. The other World set (`forgottna`) and the
  first USA one (`forgottnuaa`) play too, with the first set's zip beside them (or all in one). The later USA sets and the
  Japanese *Lost Worlds* are other revisions, other programs to the port: they will not do yet.
- One of: macOS 13 or later (Apple silicon or Intel); Linux x86_64 or arm64, or SteamOS; Windows 10 or 11, 64-bit.
- For two players: two gamepads, or keys chosen for the second player on the Controllers page.

## Building from source

With your own ROM set in `rom/forgottn/` (ignored by Git), from the repository's top:

```sh
make GAME=forgottn            # twice the first time
make GAME=forgottn explore    # finds more of the game's code by made-up play, if you want it
make GAME=forgottn run
make GAME=forgottn check
```

[PROGRESS.md](PROGRESS.md) has what was found of the game; [docs/BUILDING.md](../../docs/BUILDING.md) has every platform.

## License and credits

GPL-3.0-only (see [LICENSE](../../LICENSE)); [THIRD_PARTY_NOTICES.md](../../THIRD_PARTY_NOTICES.md) lists what comes
from other projects. The repository holds no game data: the names header's addresses are numbers.
