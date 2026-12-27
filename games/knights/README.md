# Knights of the Round Recomp

> Part of **[CPS-2 Recomp](../../README.md)**: one download and one launcher for every Capcom arcade game this
> project has ported. This page is about Knights of the Round; the [main page](../../README.md) says how to
> download and play.

An unofficial native PC port of the arcade game *Knights of the Round* (Capcom, 1991, classic CPS-1 board) for macOS,
Linux (Steam Deck included) and Windows, made by static recompilation: a beat-'em-up for up to three players, or four with the
port's own, with online play, a stage to start at, score attack, and stage and model viewers.

> **Early.** Made-up play has gone through all seven stages, the last boss, the ending and the staff, and the code is
> checked frame by frame against the interpreter, but nobody has played it from start to end by hand yet. Please
> [report what you find](https://github.com/tmcleroy/cps2recomp/issues).

**No game files are included.** You need your own copy of the game: the arcade ROM set `knights` (World 911127), from
a board you own. This project cannot help you get one.

This project is not affiliated with, endorsed by, or sponsored by Capcom. *Knights of the Round* is a trademark of
Capcom.

![The title](../../docs/screenshots/knights/title.png)

![Stage 1](../../docs/screenshots/knights/play.png)

## What it is

The game's 68000 program and Z80 sound program are translated ahead of time into C++ and compiled into the port.
What the program expects of the board is code written for this project, not an emulator: the CPS-1's video, the
CPS-B-21's multiplier, three players' inputs, the DIP switches, and YM2151 + OKI MSM6295 sound.

- **Three players at once**, each with a keyboard layout or a gamepad of their own, and online: Lancelot, Arthur and
  Perceval, whose armour and weapons change as they go up in level. The buttons are called what the game calls them:
  **Attack** and **Jump** (both together, the knight's great blow).
- **Four players**, the port's own ([below](#four-players)).
- **Play options**: free play, straight to the title, and a start at any of the seven stages (at the least level the
  game gives a knight who joins there).
- **Alternative modes**: score attack (one credit, no continue, the best score kept), a stage viewer with every part of
  the seven stages, a model viewer, and attract mode, all of it or only the title, the story, the knights, how to play,
  the demonstrations or the ranking.
- **Model viewer**: Lancelot, Arthur or Perceval by himself, at any size, on any part of a stage or on white or black,
  moved with player 1's controls or going through his actions, at any of his sixteen **levels**: his armour, his weapon
  and their colours change as you change it.
- **Custom soundtrack** ([how](../../docs/SOUNDTRACK.md); its songs are in [SONGS.md](../../docs/SONGS.md)), the
  ranking of fifty kept from one play to the next, and the board's own **DIP switches** on the Board page.
- **Cheats**: infinite health, lives and time, and enemies who fall in one hit.
- An in-game menu (Esc or `F1`; on a gamepad, the left stick's click or Start and Select together) with save states,
  speed, pause and frame advance, rapid fire, run-ahead and the display options every game here has.

![Three knights in stage 7, in their armour of level 9](../../docs/screenshots/knights/three-players.png)

![The model viewer: Arthur at level 10, large](../../docs/screenshots/knights/model-viewer.png)

## Four players

Knights of the Round is a three-player game. The port adds a fourth player of its own, which the board's program does
not have.

- The Board page's **Players** setting has "Four, a chute each" and "Four, one chute".
- **The character select** is laid out anew: the three portraits are the knights', and under them are the four players'
  boxes, each with the three faces and the game's cursor. With three knights for four, **two players can be the same
  knight**, and no more: when three or four pick the same one, the Lady of the Lake decides which two keep him, by the
  game's own draw (it holds one for two players at one knight), and the rest choose again.
- The second to pick a knight has **colours of his own**: a pink Lancelot, a teal Arthur, a violet Perceval. Only what tells
  the knight changes, at each of the five looks his armour has, and with it his name over him and in his panel, his face at
  the select, his points as a stage is cleared, his badge in the ranking and his line in the ending's cast.
- **Two players per knight** (Board page) gives two or three players the same: two can be one knight, the second in his own
  colours, by the same draw when all three pick him. Off, their select is the board's. With four it is always so.
- The four panels along the top, 12 columns each where the board has three of 16: the name, lives, health, level and
  points, without the portrait. PUSH START, INSERT COIN, GAME OVER, the count to continue and the choice of a knight for
  one who joins are there too.
- The fourth takes and deals blows, rides, goes up in level, continues, and has his place in the stage's tally, in the
  ranking and in the ending's cast.
- **The ending** has all four in its scene. Whoever presses a button first goes to the grail, as on the board; Lancelot and
  Perceval leave it to Arthur. The scene needs an Arthur: where nobody is him, the last of the second knights is, for that
  scene only.
- Enemies go for the fourth as for the others, and the four meet the enemies three would.
- For four players: a gamepad each, or keys chosen for the other players on the Controllers page. Online, as many as the
  host's Players seats.

![Four players at the select: the second Lancelot and the second Arthur in colours of their own](../../docs/screenshots/knights/four-players-select.png)

![Four players in stage 6: two Lancelots, blue and pink, and two Arthurs, red and teal](../../docs/screenshots/knights/four-players.png)

## The board's settings

On the Board page, each "As the board is set" unless you choose. A new board has the settings in bold.

| Setting | Choices |
| --- | --- |
| Players | Two on one chute, **three with a chute each**, three on one chute; four on one chute or with a chute each (the port's own) |
| Two players per knight | **Off**, on (the port's own; always on with four players) |
| Enemies' attacks (how often) | 1 to 8, **4** |
| Enemies' power | 1 to 8, **4** |
| Lives | 1, **2**, 3, 4 |
| Continue | No, **yes** |
| Demo sound | Off, **on** |
| 2 coins to start | **Off**, on |

## What you need

- The ROM set `knights` (*Knights of the Round*, World 911127): `knights.zip` or a folder with the set's files. The
  launcher checks every file by checksum and tells you which is missing or different. The USA and Japanese sets
  (`knightsu`, `knightsj`) are other programs to the port, though of the same date, and will not do yet.
- One of: macOS 13 or later (Apple silicon or Intel); Linux x86_64 or SteamOS; Windows 10 or 11, 64-bit.

## How it was made

[PROGRESS.md](PROGRESS.md) has what is known of the game's program, what was checked and what is left to do.
