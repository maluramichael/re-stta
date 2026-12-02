# re-stta

<!-- links:start -->
[![Support me on Ko-fi](https://malura.de/assets/badge/kofi.svg)](https://malura.de/go/kofi?ref=re-stta)
[![Check out my page](https://malura.de/assets/badge/malura.svg)](https://malura.de/go/site?ref=re-stta)
<!-- links:end -->

A full reverse engineering of **Starship Troopers: Terran Ascendancy** (Blue Tongue Software / Hasbro Interactive, 2000, English PC version). The goal is a working executable built from our own code that runs the game with the assets of an existing installation, plus a fully named Ghidra project.

How it gets there: `stta.exe` loads the original executable and replaces its functions one by one with rebuilt code from `stta-re.dll`. Every rebuilt function is checked in the running game. Once everything is replaced, the original executable is no longer needed. Details in `docs/architektur.md`.

This repository contains no game files. You need your own copy of the game (the Nvidia patch from 29 Oct 2001 is the main target).

## Install

1. Install the game from CD as usual (1.0, patch 1.1 or the Nvidia patch).
2. Download `restta-setup-<version>.exe` from the [releases](https://github.com/maluramichael/re-stta/releases) and run it. It finds the game folder, brings it to the Nvidia patch, backs up every file it replaces and adds a launcher with display settings.
3. Start the game from the launcher or the desktop shortcut. Uninstall from the launcher or from "Apps" restores the original files.

Needs Windows XP SP3 or newer (on XP the setup, the launcher and the rebuilt files load, a full game run there is not confirmed yet). On Windows 10/11 the game itself needs a DirectDraw wrapper such as dgVoodoo2, the setup does not include one. The setup replaces an installed [STTA Community Patch](https://github.com/maluramichael/stta-community-patch), whose fixes are part of the rebuild.

## Progress

<!-- status:start -->
**Rebuilt: 3940 of 3940 functions (100.00 %), 1364327 of 1364327 bytes (100.00 %). D3D.dll: 3 of 74 exports.** As of 2026-11-30 08:39, history in `progress/verlauf.csv`, details in `docs/fortschritt.md`.

![Progress](docs/fortschritt.svg)
<!-- status:end -->

## Engine rewrite

<!-- engine:start -->
With every function rebuilt, work has moved to a clean engine written from scratch in the [`engine`](https://github.com/maluramichael/re-stta/tree/engine) branch: modern C++, OpenGL 2.1 (runs on Windows XP), one `restta.exe` that you drop into the game folder. No original code, no hooks, no memory image. The rebuild above serves as the reference for behaviour and file formats. Plan and status: [`docs/engine.md`](https://github.com/maluramichael/re-stta/blob/engine/docs/engine.md) (German).

**Status (wave 5, 2 Dec 2026):** milestone 5 of 9. Menus with music work. Launching the first training mission loads the map, and terrain, map objects and a zoomable camera are on screen. Units, HUD and gameplay come next.

| Main menu | First training map | Zoomed in |
|---|---|---|
| ![Main menu](docs/screenshots/engine-welle4-hauptmenue.jpg) | ![Training map](docs/screenshots/engine-welle5-c1m1a-kpminus-50m.jpg) | ![Zoomed in](docs/screenshots/engine-welle5-c1m1a-kpplus-15m.jpg) |

Screenshots taken by `restta.exe --shot` with the assets of a retail installation.
<!-- engine:end -->

## Layout

- `src/launcher`: `stta.exe`, starts the game and injects the rebuild.
- `src/setup`: `restta-setup.exe`, setup and launcher for players (`docs/installer.md`).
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
