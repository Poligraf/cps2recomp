# Notes for agents

- Adding a game: [docs/ADDING_A_GAME.md](docs/ADDING_A_GAME.md), step by step: the ROM set, `game.cfg`, the catalog
  entry, translating the code, the game's own sources, the checks and the pages. A fighting game gets every feature
  the other fighting games have, in the same piece of work.
- The rules: [CONTRIBUTING.md](CONTRIBUTING.md). Nothing from a game goes in the repository (no ROM data, keys, dumps,
  generated code, recordings), no emulator code beyond `THIRD_PARTY_NOTICES.md`, and no game's addresses outside
  `games/`. Never point to where ROM sets or keys can be found.
- Building: [docs/BUILDING.md](docs/BUILDING.md). Releases: [docs/RELEASING.md](docs/RELEASING.md). What each check
  proves: [docs/VERIFYING.md](docs/VERIFYING.md). The toolkit and what every game must keep to: [docs/TOOLKIT.md](docs/TOOLKIT.md).
- Accuracy comes first: every game runs at its board's speed, slowdown included, by default; anything faster is opt-in
  ([docs/ACCURACY.md](docs/ACCURACY.md), [docs/ARCADE_ACCURACY.md](docs/ARCADE_ACCURACY.md)). Nothing may add input lag.
- With every feature off a game must run exactly as before. Everything a game's sources keep from one frame to the next
  goes in its save state, or online play breaks (`make GAME=<id> check-rollback` and `check-online`).
- `recomp-common/` is a copy: change it in its own repository, then `tools/sync-common.sh`.
- `make check` needs no game. Say in a pull request which checks were run, and which were not.
