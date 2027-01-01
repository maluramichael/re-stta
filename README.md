<div align="center">

<img src="docs/images/banner.jpg" alt="Starship Troopers: Terran Ascendancy, unofficial fan-made engine written in C++" width="100%">

# re-stta

<!-- links:start -->
[![Support me on Ko-fi](https://malura.de/assets/badge/kofi.svg)](https://malura.de/go/kofi?ref=re-stta)
[![Check out my page](https://malura.de/assets/badge/malura.svg)](https://malura.de/go/site?ref=re-stta)
[![Join the Discord](https://malura.de/assets/badge/discord.svg)](https://malura.de/go/discord?ref=re-stta)
[![Listed on Decomp Buddy](https://decompbuddy.com/badge.svg)](https://decompbuddy.com/games/starship-troopers-terran-ascendancy-pc-windows)
[![Listed on PlayPorted](https://playported.com/badge.svg)](https://playported.com/ports/3241-starship-troopers-terran-ascendancy/)
<!-- links:end -->
[![License: Apache-2.0](https://img.shields.io/badge/license-Apache--2.0-blue.svg)](LICENSE)

**An unofficial fan-made engine for Starship Troopers: Terran Ascendancy (2000), open source and written from scratch in C++.**

Built by fans of the game, with no connection to the original developers or publishers.

You lead a strike team against the bugs.<br>
Bring your own copy of the game, the engine does the rest.

**[Download](https://github.com/maluramichael/re-stta/releases/latest)** · [Manual](docs/manual.md) · [Help test](docs/testing.md) · [Build it](docs/building.md) · [Progress](docs/engine-progress.md) · [Discord](https://malura.de/go/discord?ref=re-stta) · [Roadmap](https://github.com/maluramichael/re-games) · [All our games](https://games.devnetik.de)

</div>

> [!NOTE]
> **This is an unofficial fan project.** It is not affiliated with or endorsed by the original developers or publishers. All game names and trademarks belong to their owners.
>
> The engine is new C++ code, written from scratch. This repository contains no game files: the engine reads your own copy of the game.

> [!WARNING]
> **Brand new and barely tested.** We are pushing hard to get this playable, so expect bugs, crashes and things that feel wrong.
>
> **How far can you play?** All 25 missions load, but we only know that eight of them can be won. If you get stuck in one of the others, that is exactly the report we want.
>
> **Testers and helpers wanted.** Do you remember how this game played? Play a mission next to the original and tell us what is off: how the squad moves, speeds, health and damage, the bugs, or the texts and speech in your language. You need your copy of the game, no code. [How to help with testing](docs/testing.md), or come and say hi on [Discord](https://malura.de/go/discord?ref=re-stta).

## What you get

- **All 25 missions load and run**, with the mission scripts of the three chapters.
- **Your screen, not 640x480:** free resolution and widescreen in missions, window, borderless or full screen with Alt+Enter, a scaled interface.
- **Frame rate on screen:** Ctrl+F11 shows frames per second and frame time, off by default, also a setting in the launcher and the F10 menu.
- **Saves** in the original format.
- **A launcher** with a control for every setting.
- **Mods:** replace textures, sounds, texts and table values, add research to the upgrade screen, or add Lua scripts.
- **One code base** for Windows, Linux and macOS, with OpenGL 2.1.

## Status

<!-- engine-status:start -->
**174 of 195 known features tested.** As of 28 Dec 2026, details in [docs/engine-progress.md](docs/engine-progress.md).

<p align="center">
<picture>
<source media="(prefers-color-scheme: dark)" srcset="docs/engine-progress-dark.svg">
<img src="docs/engine-progress.svg" alt="174 of 195 known features tested" width="100%">
</picture>
</p>
<!-- engine-status:end -->

<!-- status:start -->
**Rebuilt: 3171 of 3940 functions (80.48 %), 593517 of 1364327 bytes (43.50 %). D3D.dll: 3 of 74 exports.** As of 2026-12-24 21:57, history in `progress/verlauf.csv`, details in `docs/fortschritt.md`.

![Progress](docs/fortschritt.svg)
<!-- status:end -->

The drop on 24 December is on purpose: we removed assembly copied from the original program from the repository.

Take these numbers with a grain of salt. "Known" is our own list of what the game can do, and we have surely missed things. "Tested" means an automated test passes, not that it feels like the original. Found something that is not on the list? Tell us.

The second block counts our older reference build, which replaces the original program function by function. The engine is checked against it. All figures are for `master`, the latest release can be behind: [what it can play](docs/testing.md#what-the-current-release-can-play).

Still missing: automated winning runs for the training missions, the second chapter from its third mission on and the whole third chapter and the final level ([every gap](docs/release-gaps.md)), the three intro films, and a run on a real Windows XP machine.

## Your ideas wanted

This is our own engine, so we can build whatever we want. Tell us what you would love to see, on [Discord](https://malura.de/go/discord?ref=re-stta) or as an [issue](https://github.com/maluramichael/re-stta/issues/new/choose). No idea is too weird.

The goal: as close to the original as we can get, with cool extras you can switch on if you like, and everything open to extend. What we are aiming for:

- **Mods**: change and extend the game without touching the engine.
- **Modern systems**: today's screens, controls and hardware.
- **Quality of life**: the small things you always missed back then.
- **Runs everywhere**: from Windows XP up to current Windows, plus Linux and macOS.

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

64-bit Windows 10 and 11 are supported. Linux releases include a [download](docs/platforms.md#linux-the-download); automated runs have reached a mission under WSL and on Arch Linux, but desktop play and sound have not been tested. macOS builds from source; see the [platform guide](docs/macos.md). Automated runs have reached a mission there, but desktop play and sound have not been tested.

The setup backs up the one file it replaces, and uninstalling brings it back. Windows 11 is the Windows version tested; Windows XP to 8.1 have not been tried. The file is not signed, so Windows SmartScreen may warn: "More info", then "Run anyway". Use the CD version 1.0, patch 1.1 or Nvidia patch. To report a problem, [open an issue](https://github.com/maluramichael/re-stta/issues) and attach `restta.log` from the game folder, or `%APPDATA%\restta\` when the game folder is not writable. Everything else is in the [manual](docs/manual.md).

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

## More games

Starship Troopers: Terran Ascendancy is one of the classics we write fan engines for. You can find all of them on [games.devnetik.de](https://games.devnetik.de). The [roadmap](https://github.com/maluramichael/re-games) shows what works in which game and what is planned. If you want to play the original program on a current Windows today, there is our [community patch](https://github.com/maluramichael/stta-community-patch).

## Legal

This repository contains no code from the original programs and no game files; the banner and the screenshots show artwork of the original game. Starship Troopers: Terran Ascendancy, its data and its trademarks belong to their respective rights holders. This project is not affiliated with or endorsed by them.

Licensed under Apache-2.0, see [LICENSE](LICENSE) and [NOTICE](NOTICE). Please credit Michael Malura ([malura.de](https://malura.de)) when you use this code. Built on [anvil](https://github.com/maluramichael/anvil), Lua and the font Archivo, see [NOTICE](NOTICE).
