# re-stta

<!-- links:start -->
[![Support me on Ko-fi](https://malura.de/assets/badge/kofi.svg)](https://malura.de/go/kofi?ref=re-stta)
[![Check out my page](https://malura.de/assets/badge/malura.svg)](https://malura.de/go/site?ref=re-stta)
[![Join the Discord](https://malura.de/assets/badge/discord.svg)](https://malura.de/go/discord?ref=re-stta)
[![Listed on Decomp Buddy](https://decompbuddy.com/badge.svg)](https://decompbuddy.com/games/starship-troopers-terran-ascendancy-pc-windows)
[![Listed on PlayPorted](https://playported.com/badge.svg)](https://playported.com/ports/3241-starship-troopers-terran-ascendancy/)
<!-- links:end -->

A new engine for **Starship Troopers: Terran Ascendancy** (Blue Tongue Software / Hasbro Interactive, 2000), written from scratch. `restta` reads the data files of your own installation and runs no original code, no wrapper and no memory patches. It is still in development: see [what does not work yet](#what-does-not-work-yet).

- **Your screen, not 640x480:** free resolution and widescreen in missions, window, borderless or full screen with Alt+Enter, a scaled interface, and 4:3 menus with blurred or black borders.
- **All 25 missions load and run**, with the mission scripts of all three chapters. A new campaign can be played through its first missions, with saving and loading in the original save format.
- **Mods:** replace textures, sounds, texts and table values, or add Lua scripts. The launcher lists them and shows conflicts ([`docs/modding.md`](docs/modding.md)).
- **One code base** for Windows, Linux and macOS, with OpenGL 2.1.
- **Works with the data of the 1.0 CD, patch 1.1 or the Nvidia patch.** This repository contains no game files.

The project started as a function by function rebuild of the original executable (`stta.exe` and `stta-re.dll`). That rebuild is finished, is what the current downloads install, and now serves as the reference for the engine.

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

The engine on `master`, running with the data of an installed game. `tools/shots.ps1` takes all pictures from the programs' own buffers.

<!-- gallery:start -->
| | |
|---|---|
| ![Squad firefight at a bughole, first campaign mission](docs/images/firefight.jpg)<br>Squad firefight at a bughole, first campaign mission | ![Chapter 2: the dropship flies in over the hydro plant](docs/images/chapter2.jpg)<br>Chapter 2: the dropship flies in over the hydro plant |
| ![Chapter 3: the strike team on the snow](docs/images/chapter3.jpg)<br>Chapter 3: the strike team on the snow | ![Strike team in formation with talking head and objective](docs/images/radio.jpg)<br>Strike team in formation with talking head and objective |
| ![Main menu](docs/images/main-menu.jpg)<br>Main menu | ![Launcher with the Mods tab](docs/images/launcher.jpg)<br>Launcher with the Mods tab |
<!-- gallery:end -->

## Install

### Play today: release 0.3.4 (hook rebuild)

The downloads do not contain the new engine yet. They install the rebuild, which runs the original game with its functions replaced by rebuilt code.

1. Install the game from CD, then the official Nvidia patch (29 Oct 2001) over it.
2. Download `restta-setup-<version>.exe` from the [releases](https://github.com/maluramichael/re-stta/releases), run it and click Install. It finds the game folder, backs up every file it replaces and adds a launcher with display settings.
3. Start the game from the launcher or the desktop shortcut. Uninstall from the launcher or from "Apps" restores the original files.

Windows XP SP3 to Windows 11 (no full game run on XP is confirmed). The CD is not needed to play. On Windows 7 and newer the setup also installs [dgVoodoo2](http://dege.fw.hu/dgVoodoo2/) by Dege (`DDraw.dll`, `D3DImm.dll` and a ready `dgVoodoo.conf`), which the original renderer needs on current Windows. The launcher offers window, borderless window and full screen, a UI scale and blurred or black borders. The setup removes an installed [STTA Community Patch](https://github.com/maluramichael/stta-community-patch) first, its fixes are part of the rebuild.

### Try the new engine: build it

You need Windows 10 or 11 with Visual Studio 2022 (desktop C++), CMake 3.24 or newer, Git and Python 3. From the repository root:

```sh
cmake -S . -B build -G "Visual Studio 17 2022" -A Win32
cmake --build build --config Release --target restta restta-launcher
build/Release/restta.exe --data <game folder>
```

- `build/Release/restta-launcher.exe` has all settings and the mod list; F10 opens the settings in the game.
- `pwsh -File tools/build-setup.ps1` (PowerShell 7, desktop C++ with MASM) builds `restta-setup.exe`, which installs the engine into an existing installation ([`docs/installer.md`](docs/installer.md), German). It is not released.
- Linux and macOS use SDL2: [`docs/platforms.md`](docs/platforms.md). Automated runs reach a mission on both, nobody has played them with sound yet.
- Windows XP: the programs pass an import check against XP SP3, but the engine has not run on XP hardware.

## What does not work yet

- **Campaign:** with player inputs only, automated runs win the first three campaign missions (C1M2 to C1M4, 13 of 13 random seeds, [`tests/playthrough/`](tests/playthrough)). A debug script that also reads internal game state wins up to C1M6 (11 of 13 seeds). The last mission of chapter one has not been won, and chapters two and three have no full playthrough.
- **Screens:** no pause menu in missions, no options screen in the main menu, no tactical map, no bug and equipment database, no soldier portraits in the menus.
- **Combat:** no particle effects, explosions or ground marks yet. Mines, the sniper scope, the cloak and nova bombs are missing or incomplete, and flying bugs, the tanker and the brain bug do not behave like the original yet.
- **Videos:** the intro movies are skipped, there is no Indeo 5 decoder.
- **Known bug:** parts of the ground stay black during the landing flight of C2M1 and C2M2.

The full feature list with the state of each entry is in [`docs/engine-progress.md`](docs/engine-progress.md).

## Troubleshooting (release 0.3.x)

- **"This game version is not supported yet"**: the released setup only knows the files of the Nvidia patch (29 Oct 2001). Install that patch over your game (it replaces `StarshipTroopers.exe` and `D3D.dll` completely), then run the setup again. If that does not help, open an [issue](https://github.com/maluramichael/re-stta/issues) and attach `restta-setup.log` from your Temp folder (`%TEMP%`): it lists the checksums the setup found.
- **The game closes right after start**: please attach `stta-re.log` and `stta-d3d.log` from the game folder to an issue. If the game is installed under `C:\Program Files`, Windows keeps them in `%LOCALAPPDATA%\VirtualStore\Program Files (x86)\...` instead.

Bugs, questions, ideas: come to the [Discord](https://malura.de/go/discord?ref=re-stta).

## Layout

How the engine is put together: [`docs/architecture.md`](docs/architecture.md), plan and history: [`docs/engine.md`](docs/engine.md) (German).

- `engine/`: the engine (`restta`), its launcher and tests. Code shared with other game rebuilds comes from [anvil](https://github.com/maluramichael/anvil), fetched by CMake on a fixed tag (`cmake/anvil.cmake`).
- `src/setup`: `restta-setup.exe`, setup and uninstaller for players.
- `src/launcher`, `src/re`, `src/d3d`: the rebuild: `stta.exe`, `stta-re.dll` with each function marked by its original address, and an own `D3D.dll`.
- `ghidra/`: scripts that rebuild the Ghidra project reproducibly and import and export symbols.
- `symbols/`: symbol lists (`Name 0xADDRESS f|l`) per game version and module.
- `progress/`: function lists, the feature list of the engine and the progress histories, the basis for the numbers above.
- `docs/`: notes per subsystem, every claim with address and evidence (German), see the [index](docs/README.md).
- `tests/`, `tools/`: unit tests of the rebuild, autopilot routes, test runners, progress and screenshot scripts.

Building and testing the rebuild: `CLAUDE.md` (German).

## Mods for the released rebuild

[Federation War](https://github.com/Dottorpelli/federation-war) by Dottorpelli is the first community mod: more soldiers and bugs, extended ranks and medals, a scalable HUD and four device slots, built on the 0.3.1 runtime. Thanks to Dottorpelli for building on this project. What mods can rely on is listed in [`docs/modding.md`](docs/modding.md). The engine has its own mod system and does not load mods made for the rebuild.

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
