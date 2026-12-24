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
- **All 25 missions load and run**, with the mission scripts of all three chapters. Automated runs with a player's inputs win four campaign missions so far, with saving and loading in the original save format.
- **Mods:** replace textures, sounds, texts and table values, or add Lua scripts. The launcher lists them and shows conflicts ([`docs/modding.md`](docs/modding.md)).
- **One code base** for Windows, Linux and macOS, with OpenGL 2.1.
- **Works with the data of the 1.0 CD, patch 1.1 or the Nvidia patch.** This repository contains no game files.

The project started as a function by function rebuild of the original executable (`stta.exe` and `stta-re.dll`). It was what the releases up to 0.3.4 installed and now serves as the reference for the engine. Functions that were kept as assembly listings of the original are no longer in the repository: they run from your own `StarshipTroopers.exe` and `D3D.dll`, and the numbers below count them as not rebuilt.

## Status

<!-- engine-status:start -->
**Engine rewrite (`restta`): 164 of 188 game features with a passing test (87 %).** Files 12/12, Front end 13/14, Campaign 6/6, Missions 56/76, World 5/5, Graphics 5/5, Units 9/9, Weapons 10/11, AI 5/5, Sequences 3/3, Retrieval 2/2, HUD 8/8, Controls 4/4, Sound 5/5, Videos 1/2, Display 8/8, Speed mode 6/6, Launcher 2/2, Mods 3/3, Platforms 1/2. As of 2026-12-24 07:40, details in [docs/engine-progress.md](docs/engine-progress.md).

![Engine progress](docs/engine-progress.svg)
<!-- engine-status:end -->

<!-- status:start -->
**Rebuilt: 3171 of 3940 functions (80.48 %), 593517 of 1364327 bytes (43.50 %). D3D.dll: 3 of 74 exports.** As of 2026-12-24 21:57, history in `progress/verlauf.csv`, details in `docs/fortschritt.md`.

![Progress](docs/fortschritt.svg)
<!-- status:end -->

## Screenshots

The engine on `master`, running with the data of an installed game. `tools/shots.ps1` takes all pictures from the programs' own buffers.

<!-- gallery:start -->
| | |
|---|---|
| ![Squad firefight at a bughole, first campaign mission](docs/images/firefight.jpg)<br>Squad firefight at a bughole, first campaign mission | ![Chapter 2: the dropship flies in over the hydro plant](docs/images/chapter2.jpg)<br>Chapter 2: the dropship flies in over the hydro plant |
| ![Chapter 3: the strike team on the snow](docs/images/chapter3.jpg)<br>Chapter 3: the strike team on the snow | ![Strike team in formation with talking head and objective](docs/images/radio.jpg)<br>Strike team in formation with talking head and objective |
| ![Main menu](docs/images/main-menu.jpg)<br>Main menu | ![The launcher](docs/images/launcher.jpg)<br>The launcher |
<!-- gallery:end -->

## Install

You need your own copy of the game, installed from the CD (version 1.0, patch 1.1 or the Nvidia patch).

1. Download `restta-setup-<version>.exe` (0.4.0 or newer) from the [releases](https://github.com/maluramichael/re-stta/releases), run it and click Install. It finds the game folder, puts the engine and its launcher next to the game and backs up `StarshipTroopers.exe`, the only file of the game it replaces.
2. Start the game from the desktop shortcut (the launcher) or with `StarshipTroopers.exe`. F10 opens the settings in the game.
3. Uninstall from "Apps" or with `restta-uninstall.exe` in the game folder: the original files come back, your saves stay.

The setup also works as an update of re-stta 0.1 to 0.3 and of the [STTA Community Patch](https://github.com/maluramichael/stta-community-patch): it removes their files and restores the game's own. The CD is not needed to play.

### Requirements

| Platform | What you need | State |
|---|---|---|
| Windows 10 and 11 | the game, a graphics card with OpenGL 2.1. No wrapper such as dgVoodoo | tested on Windows 11 |
| Windows XP SP3 to 8.1 | the same | the programs pass an import check against XP SP3, nobody has run them on XP to 8.1 |
| Linux | build from source (SDL2, OpenGL 2.1), no package yet: [`docs/platforms.md`](docs/platforms.md) | automated runs reach a mission under WSL, not tested on real hardware or with sound |
| macOS | build from source (SDL2): [`docs/macos.md`](docs/macos.md), no package yet | automated runs reach a mission, not played with sound |

### Build it yourself

You need Windows 10 or 11 with Visual Studio 2022 (desktop C++), CMake 3.24 or newer, Git and Python 3. From the repository root:

```sh
cmake -S . -B build -G "Visual Studio 17 2022" -A Win32
cmake --build build --config Release --target restta restta-launcher
build/Release/restta.exe --data <game folder>
```

- `build/Release/restta-launcher.exe` is the launcher of the engine: it finds the game folder, has every setting of `restta.ini`, the mod list and, on its Workshop page, every start switch.
- `pwsh -File tools/build-setup.ps1` (PowerShell 7, desktop C++ with MASM) builds `restta-setup.exe` ([`docs/installer.md`](docs/installer.md), German).

## What does not work yet

The engine cannot yet finish the campaign that the rebuild of 0.3.x plays through. For that, use release [0.3.4](https://github.com/maluramichael/re-stta/releases/tag/v0.3.4) (uninstall 0.4.0 first; 0.3.4 needs the Nvidia patch).

- **Campaign:** automated runs with a player's inputs only win C1M2, C1M3, C1M4 and C1M6. All 25 missions load and their scripts reach victory in tests, but nobody has played the other missions through. The list of open missions is in [`docs/release-gaps.md`](docs/release-gaps.md).
- **Special commands:** the shield dome (Q), the psychic powers, micro rockets (Y), the spy camera (E) and waypoints with patrol do nothing yet. Twin50 and Twin80 gun turrets do not shoot.
- **Behaviour:** the brain bug has no chariot escorts and no mind control, royal warriors do not leap, bugs see stealthed soldiers at full range, and soldiers can get stuck on other units.
- **Picture:** flames, air strike smoke and debris are missing, the compass on the HUD points the wrong way, and soldiers do not leave the dropship one by one.
- **Videos:** the intro movies are skipped, there is no Indeo 5 decoder.
- **Game folders** whose names use characters outside your Windows code page (for example Cyrillic) need Windows 10 version 1903 or newer.

The full feature list with the state of each entry is in [`docs/engine-progress.md`](docs/engine-progress.md).

## Troubleshooting

- **The setup refuses the folder:** it needs `StarshipTroopers.exe`, the `Locale`, `units` and `missions` folders and `Fonts/font.b2d`. Choose the folder the game is installed in.
- **The game closes or shows a black window:** open an [issue](https://github.com/maluramichael/re-stta/issues) and attach `restta.log` from the game folder. If Windows does not allow writing there (an installation under `C:\Program Files`), the log and the saves are in `%APPDATA%\restta\`.

Bugs, questions, ideas: come to the [Discord](https://malura.de/go/discord?ref=re-stta).

## Layout

How the engine is put together: [`docs/architecture.md`](docs/architecture.md), plan and history: [`docs/engine.md`](docs/engine.md) (German).

- `engine/`: the engine (`restta`), its launcher and tests. Code shared with other game rebuilds comes from [anvil](https://github.com/maluramichael/anvil), fetched by CMake on a fixed tag (`cmake/anvil.cmake`).
- `src/setup`: `restta-setup.exe`, setup and uninstaller for players.
- `src/launcher`, `src/re`, `src/d3d`: the rebuild: `stta.exe`, `stta-re.dll` with each rebuilt function marked by its original address, and an own `D3D.dll`.
- `symbols/`: symbol lists (`Name 0xADDRESS f|l`) per game version and module.
- `progress/`: function lists, the feature list of the engine and the progress histories, the basis for the numbers above.
- `docs/`: notes per subsystem, every claim with address and evidence (German), see the [index](docs/README.md).
- `tests/`, `tools/`: unit tests of the rebuild, autopilot routes, test runners, progress and screenshot scripts.

Building and testing the rebuild: `CLAUDE.md` (German).

## Mods

The engine has its own mod system: replace data files, single texts and table values, or add Lua scripts ([`docs/modding.md`](docs/modding.md)).

[Federation War](https://github.com/Dottorpelli/federation-war) by Dottorpelli is the first community mod: more soldiers and bugs, extended ranks and medals, a scalable HUD and four device slots. It is built for the hook rebuild of re-stta 0.3.2 and does not run in the engine. Thanks to Dottorpelli for building on this project. The downloads of 0.3.3 and 0.3.4, the last rebuild releases, stay on the releases page.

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
