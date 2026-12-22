# re-stta

<!-- links:start -->
[![Support me on Ko-fi](https://malura.de/assets/badge/kofi.svg)](https://malura.de/go/kofi?ref=re-stta)
[![Check out my page](https://malura.de/assets/badge/malura.svg)](https://malura.de/go/site?ref=re-stta)
[![Join the Discord](https://malura.de/assets/badge/discord.svg)](https://malura.de/go/discord?ref=re-stta)
[![Listed on Decomp Buddy](https://decompbuddy.com/badge.svg)](https://decompbuddy.com/games/starship-troopers-terran-ascendancy-pc-windows)
[![Listed on PlayPorted](https://playported.com/badge.svg)](https://playported.com/ports/3241-starship-troopers-terran-ascendancy/)
<!-- links:end -->

A full reverse engineering of **Starship Troopers: Terran Ascendancy** (Blue Tongue Software / Hasbro Interactive, 2000, English PC version). The goal is a working executable built from our own code that runs the game with the assets of an existing installation, plus a fully named Ghidra project.

The work comes in two stages. The rebuild (`stta.exe` and `stta-re.dll`) loads the original executable and replaces its functions with rebuilt code; it is playable today and ships as a setup. The engine rewrite (`restta`) is a clean engine written from scratch that needs no original code at all; it is still being built.

This repository contains no game files. You need your own copy of the game (the Nvidia patch from 29 Oct 2001 is the main target).

## Status

<!-- engine-status:start -->
**Engine rewrite (`restta`): 150 of 186 game features with a passing test (81 %).** Files 12/12, Front end 11/14, Campaign 6/6, Missions 51/76, World 5/5, Graphics 4/5, Units 9/9, Weapons 7/9, AI 4/5, Sequences 3/3, Retrieval 2/2, HUD 6/8, Controls 4/4, Sound 5/5, Videos 1/2, Display 8/8, Speed mode 6/6, Launcher 2/2, Mods 3/3, Platforms 1/2. As of 2026-12-22 21:08, details in [docs/engine-progress.md](docs/engine-progress.md).

![Engine progress](docs/engine-progress.svg)
<!-- engine-status:end -->

<!-- status:start -->
**Rebuilt: 3940 of 3940 functions (100.00 %), 1364327 of 1364327 bytes (100.00 %). D3D.dll: 3 of 74 exports.** As of 2026-11-30 08:39, history in `progress/verlauf.csv`, details in `docs/fortschritt.md`.

![Progress](docs/fortschritt.svg)
<!-- status:end -->

## Screenshots

The engine rewrite running with the assets of a retail installation. All pictures are taken by `tools/shots.ps1` from the engine's own frame buffer.

<!-- gallery:start -->
| | |
|---|---|
| ![Main menu](docs/images/main-menu.jpg)<br>Main menu | ![Firefight at a bughole in the first campaign mission](docs/images/firefight.jpg)<br>Firefight at a bughole in the first campaign mission |
| ![Training: the camera flies in while the instructor talks](docs/images/training.jpg)<br>Training: the camera flies in while the instructor talks | ![Campaign: the dropship unloads the strike team](docs/images/landing.jpg)<br>Campaign: the dropship unloads the strike team |
| ![Strike team in formation with talking head and objective](docs/images/radio.jpg)<br>Strike team in formation with talking head and objective | ![HUD with the whole strike team selected](docs/images/selection.jpg)<br>HUD with the whole strike team selected |
<!-- gallery:end -->

## Requirements

To play:

- Windows XP SP3 or newer, up to Windows 11. On XP the setup, the launcher and the rebuilt files load; a full game run there is not confirmed yet.
- Your own installation of the game with the Nvidia patch (29 Oct 2001) applied. The setup does not contain or rebuild any game files; it only reads yours.
- On Windows 7 and newer the setup also installs the dgVoodoo2 wrapper, which draws through Direct3D 11. On XP and Vista it is not installed.

To build (not possible on XP itself):

- Windows 10 or 11 with Visual Studio 2022 (desktop C++ with MASM), CMake 3.24 or newer, PowerShell 7, Git and Python 3.
- `pwsh -File tools/build-setup.ps1` builds everything and `restta-setup.exe`. CMake fetches [anvil](https://github.com/maluramichael/anvil). The setup built from `master` installs the own engine; the released 0.3.x setups described here install the hook rebuild.
- `python -I tools/xp_check.py build/src/setup/Release/restta-setup.exe` checks that every program in the setup loads on XP SP3.

## Install

Bugs, questions, ideas: come to the [Discord](https://malura.de/go/discord?ref=re-stta).

This installs the rebuild.

1. Install the game from CD as usual, then install the official Nvidia patch (29 Oct 2001) over it.
2. Download `restta-setup-<version>.exe` from the [releases](https://github.com/maluramichael/re-stta/releases), run it and click Install. It finds the game folder, backs up every file it replaces and adds a launcher with display settings.
3. Start the game from the launcher or the desktop shortcut. Uninstall from the launcher or from "Apps" restores the original files.

The CD is not needed to play. On Windows 7 and newer the setup also installs [dgVoodoo2](http://dege.fw.hu/dgVoodoo2/) by Dege (`DDraw.dll`, `D3DImm.dll` and a ready `dgVoodoo.conf` in the game folder), which the game needs on current Windows. Nothing to configure: the launcher offers window, borderless window and full screen, a UI scale that renders the game at a lower resolution and scales it up so the interface grows with the window, and blurred or black borders. Alt+Enter switches between window and borderless while playing. Wrapper files you already had in the game folder are backed up and come back on uninstall.

The setup removes an installed [STTA Community Patch](https://github.com/maluramichael/stta-community-patch) first, its fixes are part of the rebuild. The Nvidia patch is the base: the setup refuses other game versions and does not contain any game files.

## Troubleshooting

- **"This game version is not supported yet"**: the setup only knows the files of the Nvidia patch (29 Oct 2001). Install that patch over your game (it replaces `StarshipTroopers.exe` and `D3D.dll` completely), then run the setup again. If that does not help, open an [issue](https://github.com/maluramichael/re-stta/issues) and attach `restta-setup.log` from your Temp folder (`%TEMP%`): it lists the checksums the setup found.
- **The game closes right after start**: please attach `stta-re.log` and `stta-d3d.log` from the game folder to an issue. If the game is installed under `C:\Program Files`, Windows keeps them in `%LOCALAPPDATA%\VirtualStore\Program Files (x86)\...` instead.

## Engine rewrite

<!-- engine:start -->
With every function rebuilt, work has moved to a clean engine written from scratch in [`engine/`](engine): modern C++20, OpenGL 2.1 with a Windows XP target, one `restta.exe` that you drop into the game folder. No original code, no hooks, no memory image. The rebuild serves as the reference for behaviour and file formats. Plan and status: [`docs/engine.md`](docs/engine.md) (German).

**Where it stands (after wave 9):** milestone 7 of 9.

- Campaign missions can be won: in test runs that only give a player's commands, a new campaign goes from the first to the fifth campaign mission (11 of 13 random seeds), with saving and loading in between. The last mission of the first chapter is not won yet, chapters two and three have no full playthrough.
- Those runs still use help. Only the first part (menus and the first three campaign missions, [`tests/playthrough/`](tests/playthrough), 13 of 13 random seeds) relies on what a player sees, and its one help is the fixed random seed. The longer run is a debug script that also reads internal game state to wait for events and picks targets by internal ids. No cheats: no teleport, no god mode.
- All 25 missions load and run. Training missions chain into each other, save games work, and the briefings show map, text and platoon.
- The mission scripts of all three chapters are in place; chapters two and three are only tested in unit tests so far.
- Dropships and the retrieval boat fly their scripted sequences.
- Close combat still depends on luck (not every random seed wins), and some things are visibly missing, for example faces in the platoon screens.
- The intro movies are left out: there is no video decoder.

**Building and running** (Windows, Visual Studio 2022, from the repository root):

```sh
cmake -S . -B build -G "Visual Studio 17 2022" -A Win32
cmake --build build --config Release --target restta restta_tests
build/Release/restta_tests.exe          # set RESTTA_DATA to the game folder for the tests that read game files
build/Release/restta.exe --data <game folder>
```

**Speed mode** is for development and changes nothing unless a switch is given: `--mission NAME --seed N` starts a mission directly with fixed random numbers, `--platoon FILE` with a fixed team, `--headless` runs without a visible window or sound, `--speed N` runs the logic faster than real time, `--shot-tick T` saves a picture after logic tick `T`, `--record` and `--replay` save and repeat the input of a mission, and `--script FILE` drives menus and missions with commands (click by widget name, wait for text, read the state). Test runs only use commands a player has.
<!-- engine:end -->

## Layout

How the engine is put together: [`docs/architecture.md`](docs/architecture.md).

- `engine/`: the engine rewrite (`restta`), its tests and tools. Code shared with other game rebuilds comes from [anvil](https://github.com/maluramichael/anvil), fetched by CMake on a fixed tag (`cmake/anvil.cmake`).
- `src/launcher`: `stta.exe`, starts the game and injects the rebuild.
- `src/setup`: `restta-setup.exe`, setup and uninstaller for players (`docs/installer.md`).
- `src/re`: `stta-re.dll`, the rebuilt functions (`src/re/game/<subsystem>.cpp`), each marked with its original address.
- `src/d3d`: own `D3D.dll`, forwards to the original renderer until its exports are rebuilt.
- `ghidra/`: scripts that rebuild the Ghidra project reproducibly and import and export symbols.
- `symbols/`: symbol lists (`Name 0xADDRESS f|l`) per game version and module.
- `progress/`: function lists from Ghidra, the feature list of the engine and the progress histories, the basis for the numbers above.
- `docs/`: notes per subsystem, every claim with address and evidence (German), see the [index](docs/README.md).
- `tests/`, `tools/`: unit tests of the rebuild, test runner for the game, progress and screenshot scripts.

Building and testing the rebuild: `CLAUDE.md` (German).

## Mods

[Federation War](https://github.com/Dottorpelli/federation-war) by Dottorpelli is the first community mod: more soldiers and bugs, extended ranks and medals, a scalable HUD and four device slots, built on the 0.3.1 runtime. Thanks to Dottorpelli for building on this project. What mods can rely on, and what we promise not to break, is listed in [`docs/modding.md`](docs/modding.md).

## Related

- [stta-community-patch](https://github.com/maluramichael/stta-community-patch): unofficial patch that restores missing menu texts and fixes the mouse and the startup crash. Its findings are the starting point here.

## License

[![License: Apache-2.0](https://img.shields.io/badge/license-Apache--2.0-blue.svg)](LICENSE)

The code in this repository is licensed under the [Apache License 2.0](LICENSE), see [NOTICE](NOTICE). Please credit Michael Malura ([malura.de](https://malura.de)) when you use this code. Starship Troopers: Terran Ascendancy and its assets belong to their respective owners.

## More reverse engineering projects

| Project | Game | What it is |
|---|---|---|
| [re-evermore](https://github.com/maluramichael/re-evermore) | Secret of Evermore (SNES) | A new C++ engine that converts your own ROM once and then runs on its own data. |
| [secret-of-evermore-re](https://github.com/maluramichael/secret-of-evermore-re) | Secret of Evermore (SNES) | Reverse-engineering notes, labels and extraction tools. Ships no game data. |
| [re-sacredgold](https://github.com/maluramichael/re-sacredgold) | Sacred Gold (2004) | A from-scratch C++ engine that runs on Windows XP and modern Windows and reads the original game data. |
| [re-gruntz](https://github.com/maluramichael/re-gruntz) | Gruntz (1999) | A from-scratch C++ engine that runs on Windows XP and reads the original game data. |
| [re-silver](https://github.com/maluramichael/re-silver) | Silver (1999) | A from-scratch C++ engine that runs on Windows XP and reads the original game data. |
| [re-nfsu](https://github.com/maluramichael/re-nfsu) | Need for Speed Underground (2003) | A from-scratch C++ engine that runs on Windows XP and reads the original game data. |
| [stta-community-patch](https://github.com/maluramichael/stta-community-patch) | Starship Troopers: Terran Ascendancy (2000) | Unofficial patch that restores missing menu texts, fixes the mouse and the startup crash, and runs on Windows XP. |
| [azeroth-survivors-re](https://github.com/maluramichael/azeroth-survivors-re) | World of Warcraft 1.12.1 | A survivors roguelite on a from-scratch client engine (Rust and Bevy). |
| [dll-proxy-generator](https://github.com/maluramichael/dll-proxy-generator) | any | A tool that creates a proxy DLL between a game and the original DLL. |
