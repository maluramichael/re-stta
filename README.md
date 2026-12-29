<div align="center">

<img src="docs/images/banner.jpg" alt="Starship Troopers: Terran Ascendancy, an open-source engine written in C++" width="100%">

# re-stta

<!-- links:start -->
[![Support me on Ko-fi](https://malura.de/assets/badge/kofi.svg)](https://malura.de/go/kofi?ref=re-stta)
[![Check out my page](https://malura.de/assets/badge/malura.svg)](https://malura.de/go/site?ref=re-stta)
[![Join the Discord](https://malura.de/assets/badge/discord.svg)](https://malura.de/go/discord?ref=re-stta)
[![Listed on Decomp Buddy](https://decompbuddy.com/badge.svg)](https://decompbuddy.com/games/starship-troopers-terran-ascendancy-pc-windows)
[![Listed on PlayPorted](https://playported.com/badge.svg)](https://playported.com/ports/3241-starship-troopers-terran-ascendancy/)
<!-- links:end -->
[![License: Apache-2.0](https://img.shields.io/badge/license-Apache--2.0-blue.svg)](LICENSE)

**An open-source engine for Starship Troopers: Terran Ascendancy (2000), written from scratch in C++.**

You lead a strike team against the bugs.<br>
Bring your own copy of the game, the engine does the rest.

**[Download](https://github.com/maluramichael/re-stta/releases/latest)** · [Manual](docs/manual.md) · [Help test](docs/testing.md) · [Build it](docs/building.md) · [Progress](docs/engine-progress.md) · [Discord](https://malura.de/go/discord?ref=re-stta)

</div>

> [!WARNING]
> **Brand new and barely tested.** We are pushing hard to get this playable, so expect bugs, crashes and things that feel wrong.
>
> **How far can you play?** All 25 missions load, but we only know that six of them can be won. If you get stuck in one of the others, that is exactly the report we want.
>
> **We need testers and helpers.** [Play a bit and tell us what breaks](docs/testing.md), or come and say hi on [Discord](https://malura.de/go/discord?ref=re-stta).

## Testers wanted

Do you remember how this game played? Play a mission next to the original and tell us what is off: how the squad moves, speeds, health and damage, the bugs, or the texts and speech in your language. You need your copy of the game, no code. [How to help with testing](docs/testing.md)

## What you get

- **All 25 missions load and run**, with the mission scripts of the three chapters.
- **Your screen, not 640x480:** free resolution and widescreen in missions, window, borderless or full screen with Alt+Enter, a scaled interface.
- **Saves** in the original format.
- **A launcher** with a control for every setting.
- **Mods:** replace textures, sounds, texts and table values, add research to the upgrade screen, or add Lua scripts.
- **One code base** for Windows, Linux and macOS, with OpenGL 2.1.

## Status

<!-- engine-status:start -->
**Engine rewrite (`restta`): 174 of 194 game features with a passing test (90 %).** Files 12/12, Front end 13/14, Campaign 6/6, Missions 59/76, World 5/5, Graphics 5/5, Units 9/9, Weapons 11/11, AI 7/7, Sequences 3/3, Retrieval 2/2, HUD 9/9, Controls 4/4, Sound 5/5, Videos 1/2, Display 8/8, Speed mode 6/6, Launcher 2/2, Mods 6/6, Platforms 1/2. As of 2026-12-28 22:39, details in [docs/engine-progress.md](docs/engine-progress.md).

![Engine progress](docs/engine-progress.svg)
<!-- engine-status:end -->

<!-- status:start -->
**Rebuilt: 3171 of 3940 functions (80.48 %), 593517 of 1364327 bytes (43.50 %). D3D.dll: 3 of 74 exports.** As of 2026-12-24 21:57, history in `progress/verlauf.csv`, details in `docs/fortschritt.md`.

![Progress](docs/fortschritt.svg)
<!-- status:end -->

The first block counts the engine, the second the older rebuild of the original program, which is its reference. The engine numbers count features with a passing test, not how close the game feels to the original. All figures are for `master`, the latest release can be behind: [what it can play](docs/testing.md#what-the-current-release-can-play). The intro films are not shown yet.

## Screenshots

<!-- gallery:start -->
<table>
<tr>
<td width="50%"><img src="docs/images/firefight.jpg" alt="Squad firefight at a bughole, first campaign mission"><br>Squad firefight at a bughole, first campaign mission</td>
<td width="50%"><img src="docs/images/chapter2.jpg" alt="Chapter 2: the dropship flies in over the hydro plant"><br>Chapter 2: the dropship flies in over the hydro plant</td>
</tr>
<tr>
<td width="50%"><img src="docs/images/chapter3.jpg" alt="Chapter 3: the strike team on the snow"><br>Chapter 3: the strike team on the snow</td>
<td width="50%"><img src="docs/images/radio.jpg" alt="Strike team in formation with talking head and objective"><br>Strike team in formation with talking head and objective</td>
</tr>
<tr>
<td width="50%"><img src="docs/images/main-menu.jpg" alt="Main menu"><br>Main menu</td>
<td width="50%"><img src="docs/images/launcher.jpg" alt="The launcher"><br>The launcher</td>
</tr>
</table>
<!-- gallery:end -->

The pictures are from the engine itself and show data of the original game.

## Get started

1. Download `restta-setup-<version>.exe` from the [latest release](https://github.com/maluramichael/re-stta/releases/latest) and run it.
2. Point it to your installed game (CD version 1.0, patch 1.1 or the Nvidia patch) and click Install.
3. Start the launcher from the desktop shortcut and press Play.

The setup backs up the one file it replaces, and uninstalling brings it back. It is developed and tested on Windows 11; Windows XP to 8.1 have not been tried. The file is not signed, so Windows SmartScreen may warn: "More info", then "Run anyway". Everything else is in the [manual](docs/manual.md).

## Documentation

| Document | What is in it |
|---|---|
| [Manual](docs/manual.md) | setup, systems, launcher, saves, trouble |
| [Help test](docs/testing.md), [Contributing](CONTRIBUTING.md) | what to test, how to send a change |
| [Building](docs/building.md) | tools, tests, folders |
| [Architecture](docs/architecture.md), [Modding](docs/modding.md) | how the engine is built, what mods can do |
| [Platforms](docs/platforms.md), [macOS](docs/macos.md) | Linux and Mac |
| [Progress](docs/engine-progress.md), [Gaps](docs/release-gaps.md) | every feature with its state |
| [Index](docs/README.md) | notes on the game and the original program (mostly German) |

## Contributors

Playing a mission and writing down what is off counts as much as code. Everyone who helps gets a place here.

AI tools are welcome, for code, texts and research. The same rules hold as without them: you have run it, you can explain it, and the code is written for this engine, not pasted from a decompiler.

<!-- contributors: one <td> per person, GitHub login and what they did (code, testing, translation, research). Ask first. -->
<table>
<tr>
<td align="center"><a href="https://github.com/maluramichael"><img src="https://github.com/maluramichael.png?size=96" width="72" height="72" alt="maluramichael"><br><sub><b>maluramichael</b></sub></a><br><sub>code</sub></td>
<td align="center"><a href="https://github.com/Dottorpelli"><img src="https://github.com/Dottorpelli.png?size=96" width="72" height="72" alt="Dottorpelli"><br><sub><b>Dottorpelli</b></sub></a><br><sub>research,<br>crash fixes</sub></td>
<td align="center"><a href="docs/testing.md"><b>You?</b></a><br><sub>testing, code,<br>translation</sub></td>
</tr>
</table>

The crash fixes for large numbers of soldiers and bugs follow findings and patches by [Dottorpelli](https://github.com/Dottorpelli/federation-war).

## Legal

This repository contains no code from the original programs and no game files; the banner and the screenshots show artwork of the original game. Starship Troopers: Terran Ascendancy, its data and its trademarks belong to their respective rights holders. This project is not affiliated with or endorsed by them.

Licensed under Apache-2.0, see [LICENSE](LICENSE) and [NOTICE](NOTICE). Please credit Michael Malura ([malura.de](https://malura.de)) when you use this code. Built on [anvil](https://github.com/maluramichael/anvil), Lua and the font Archivo, see [NOTICE](NOTICE).
