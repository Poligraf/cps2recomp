# Muscle Bomber Duo Recomp

> Part of **[CPS-2 Recomp](../../README.md)**: one download and one launcher for every Capcom arcade game this
> project has ported. This page is about Muscle Bomber Duo; the [main page](../../README.md) says how to download and play.

An unofficial native PC port of the arcade game *Muscle Bomber Duo: Ultimate Team Battle* (Capcom, 1993, CPS-1 board with
QSound) for macOS, Linux (Steam Deck included) and Windows, made by static recompilation: the second game after
[*Saturday Night Slam Masters*](../slammast/README.md), all team matches, two wrestlers against two.

> **Early.** Matches play, here and online, and the code is checked instruction by instruction. It doesn't have most of what
> the collection's other games have yet (modes, the Board page), and nobody has played it through by hand.

**No game files are included.** You need your own copy of the game: the arcade ROM set `mbombrd` (World 931206), from a
board you own. This project cannot help you get one.

This project is not affiliated with, endorsed by, or sponsored by Capcom. *Muscle Bomber* and *Saturday Night Slam Masters*
are trademarks of Capcom.

![The title](../../docs/screenshots/mbombrd/title.png)

![A team match](../../docs/screenshots/mbombrd/play.png)

![A four-player match in widescreen](../../docs/screenshots/mbombrd/widescreen-match.png)

## What it is

The game's 68000 program and Z80 sound program are translated ahead of time into C++ and compiled into the port.
What the program expects of the board is code written for this project, not an emulator: the CPS-1's video, four
players' inputs, the settings memory and the QSound chip.

- **Up to four players**, each with a keyboard layout or a gamepad of their own, and online.
- **Widescreen**: the whole game in 16:9. In a match more of the ring and the crowd on each side, and the wrestlers can
  go to the wide picture's edges; the entrances show the arena to its ends, and the screens between matches and the
  ending have their backgrounds carried on to the sides.
- **Free play**, and straight to the title.
- **Cheats**: infinite health, infinite time, and worn out in one hit (for wrestlers the computer plays).
- The board's own settings are in its test menu (the in-game menu's **Test menu**).
