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
2. Download `restta-setup-<version>.exe` from the [releases](https://github.com/maluramichael/re-stta/releases), run it and click Install. It finds the game folder, brings it to the Nvidia patch, backs up every file it replaces and adds a launcher with display settings.
3. Start the game from the launcher or the desktop shortcut. Uninstall from the launcher or from "Apps" restores the original files.

The CD is not needed to play. On Windows 7 and newer the setup also installs [dgVoodoo2](http://dege.fw.hu/dgVoodoo2/) by Dege (`DDraw.dll`, `D3DImm.dll` and a ready `dgVoodoo.conf` in the game folder), which the game needs on current Windows. Nothing to configure: the launcher offers window, borderless window and full screen, a UI scale that renders the game at a lower resolution and scales it up so the interface grows with the window, and blurred or black borders. Alt+Enter switches between window and borderless while playing. Wrapper files you already had in the game folder are backed up and come back on uninstall.

Needs Windows XP SP3 or newer (on XP the setup, the launcher and the rebuilt files load, a full game run there is not confirmed yet). The setup replaces an installed [STTA Community Patch](https://github.com/maluramichael/stta-community-patch), whose fixes are part of the rebuild.

## Troubleshooting

- **"This game version is not supported yet"**: the setup knows the files of the English 1.0 CD, patch 1.1 and the Nvidia patch. Other pressings or languages have a different `StarshipTroopers.exe`. Install the official patch 1.1 over the game, it replaces `StarshipTroopers.exe` and `D3D.dll` completely, then run the setup again. If that does not help, open an [issue](https://github.com/maluramichael/re-stta/issues) and attach `restta-setup.log` from your Temp folder (`%TEMP%`): it lists the checksums the setup found.
- **The game closes right after start**: please attach `stta-re.log` and `stta-d3d.log` from the game folder to an issue. If the game is installed under `C:\Program Files`, Windows keeps them in `%LOCALAPPDATA%\VirtualStore\Program Files (x86)\...` instead.
## Progress

<!-- status:start -->
**Rebuilt: 3940 of 3940 functions (100.00 %), 1364327 of 1364327 bytes (100.00 %). D3D.dll: 3 of 74 exports.** As of 2026-11-30 08:39, history in `progress/verlauf.csv`, details in `docs/fortschritt.md`.

![Progress](docs/fortschritt.svg)
<!-- status:end -->

## Engine rewrite

<!-- engine:start -->
With every function rebuilt, work has moved to a clean engine written from scratch in [`engine/`](engine) (developed in the `engine` branch): modern C++, OpenGL 2.1 (runs on Windows XP), one `restta.exe` that you drop into the game folder. No original code, no hooks, no memory image. The rebuild above serves as the reference for behaviour and file formats. Plan and status: [`docs/engine.md`](docs/engine.md) (German).

**Status (wave 8, 4 Dec 2026):** milestone 6 of 9. The first training mission can be played to the end: soldiers follow orders, shoot and kill bugs, the HUD shows the strike team, the selected soldier and the talking heads, and the mission ends with a win. All 25 missions load and run, the training missions chain into each other and save games work. In the first campaign mission the strike team lands, holds formation and destroys most of the bugholes, but still loses its lieutenant in close combat before the last one. The intro movies are left out for now. Next up: close combat, scripted sequences and the remaining campaign missions.

| Training mission with HUD | Campaign mission C1M2 | Campaign mission C1M3 |
|---|---|---|
| ![Training mission](docs/screenshots/engine-welle7-c1m1a-hud.jpg) | ![C1M2](docs/screenshots/engine-welle8-c1m2-wanzenloch.jpg) | ![C1M3](docs/screenshots/engine-welle7-c1m3-trupp.jpg) |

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
