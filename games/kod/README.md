# The King of Dragons Recomp

> Part of **[CPS-2 Recomp](../../README.md)**: one download and one launcher for every Capcom arcade game this
> project has ported. This page is about The King of Dragons; the [main page](../../README.md) says how to
> download and play.

An unofficial native PC port of the arcade game *The King of Dragons* (Capcom, 1991, classic CPS-1 board) for macOS,
Linux (Steam Deck included) and Windows, made by static recompilation: a fantasy beat-'em-up for up to three players
(four with the port's own fourth player), with online play, a stage to start at, score attack and a stage viewer.

> **Early.** Every one of its sixteen stages starts and its viewer goes across each, but nobody has played it from
> start to end yet.

**No game files are included.** You need your own copy of the game: the arcade ROM set `kod` (World 910805) or `kodj`
(Japan 910805), from a board you own. This project cannot help you get one.

This project is not affiliated with, endorsed by, or sponsored by Capcom. *The King of Dragons* is a trademark of Capcom.

![The title](../../docs/screenshots/kod/title.png)

![Stage 1](../../docs/screenshots/kod/play.png)

## What it is

The game's 68000 program and Z80 sound program are translated ahead of time into C++ and compiled into the port.
What the program expects of the board is code written for this project, not an emulator: the CPS-1's video, the
CPS-B-21's multiplier, three players' inputs, the DIP switches, and YM2151 + OKI MSM6295 sound.

- **Three players at once, or four** (below), each with a keyboard layout or a gamepad of their own, and online. The Elf, the Wizard,
  the Fighter, the Cleric and the Dwarf, each with the levels the game gives them.
- **Play options**: free play, straight to the title, and a start at any of the sixteen stages (at the level the game
  gives a character there).
- **Alternative modes**: score attack (one credit, no continue, the best experience points kept), a stage viewer with
  every stage, and attract mode, all of it or only the title, the demonstrations, the story and the characters, or the
  ranking.
- **Custom soundtrack**, the ranking kept from one play to the next, and the board's own **DIP switches** on the Board
  page.
- **Cheats**: infinite health, lives and time.

## Four players

The King of Dragons is a three-player game. The port adds a fourth player of its own, which the board's program does
not have.

- The Board page's **Players** setting has "Four, a chute each" and "Four, one chute".
- The four panels along the bottom, 12 columns each where the board has three of 16: a player in play keeps its name,
  level, health, weapon, armour and lives; one not in play has the stone slab with its words (insert coin, push button,
  continue and its count, game over, and the ranking's ENTER and YOUR NAME with its letters) carved in it.
- At the character select, a purple "4P" token in the hand of the others'.
- The title with four: each chute's "PUSH 4P / START" or "INSERT / COIN" and its credits, or with one chute "PUSH 1P AND
  2P AND 3P AND 4P START" when the credits start four.
- The fourth chooses its character, levels up, takes and deals blows, and has its own arrows, spells and swings; its
  score, continues and name among the best scores.
- The stages' scenes count it: it falls with the others when the floor gives way, a chest drops its power-up too (four
  lanes), a Cleric's spare healing reaches it, and it stands with the others in the ending.
- Enemies go for the fourth as for the others, and the four meet the enemies three would.
- For four players: a gamepad each, or keys chosen for the other players on the Controllers page. Online, as many as the
  host's Players seats.

![The title for four, a chute each](../../docs/screenshots/kod/four-players-title.png)

![Four players: the Elf, the Fighter, the Dwarf and the Wizard](../../docs/screenshots/kod/four-players.png)
