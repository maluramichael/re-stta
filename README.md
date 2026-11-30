# re-stta

<!-- links:start -->
[![Support me on Ko-fi](https://malura.de/assets/badge/kofi.svg)](https://malura.de/go/kofi?ref=re-stta)
[![Check out my page](https://malura.de/assets/badge/malura.svg)](https://malura.de/go/site?ref=re-stta)
<!-- links:end -->

A full reverse engineering of **Starship Troopers: Terran Ascendancy** (Blue Tongue Software / Hasbro Interactive, 2000, English PC version). The goal is a working executable built from our own code that runs the game with the assets of an existing installation, plus a fully named Ghidra project.

How it gets there: `stta.exe` loads the original executable and replaces its functions one by one with rebuilt code from `stta-re.dll`. Every rebuilt function is checked in the running game. Once everything is replaced, the original executable is no longer needed. Details in `docs/architektur.md`.

This repository contains no game files. You need your own copy of the game (the Nvidia patch from 29 Oct 2001 is the main target).

## Progress

<!-- status:start -->
**Rebuilt: 3906 of 3906 functions (100.00 %), 1360769 of 1360769 bytes (100.00 %). D3D.dll: 3 of 74 exports.** As of 2026-11-30 07:47, history in `progress/verlauf.csv`, details in `docs/fortschritt.md`.

![Progress](docs/fortschritt.svg)
<!-- status:end -->

## Layout

- `src/launcher`: `stta.exe`, starts the game and injects the rebuild.
- `src/re`: `stta-re.dll`, the rebuilt functions (`src/re/game/<subsystem>.cpp`), each marked with its original address.
- `src/d3d`: own `D3D.dll`, forwards to the original renderer until its exports are rebuilt.
- `ghidra/`: scripts that rebuild the Ghidra project reproducibly and import and export symbols.
- `symbols/`: symbol lists (`Name 0xADDRESS f|l`) per game version and module.
- `progress/`: function lists from Ghidra and the progress history, the basis for the numbers above.
- `docs/`: notes per subsystem, every claim with address and evidence (German).
- `tests/`, `tools/`: unit tests, test runner for the game, progress script.

Building and testing: `CLAUDE.md` (German).

## Related

- [stta-community-patch](https://github.com/maluramichael/stta-community-patch): unofficial patch that restores missing menu texts and fixes the mouse and the startup crash. Its findings are the starting point here.

## License

MIT for the code in this repository. Starship Troopers: Terran Ascendancy and its assets belong to their respective owners.
