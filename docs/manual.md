# Manual

re-stta is an unofficial fan-made engine for Starship Troopers: Terran Ascendancy. It brings no game files, you play with your own copy of the game.

## Install

You need your own copy of the game, installed from the CD (version 1.0, patch 1.1 or the Nvidia patch).

1. Download `restta-setup-<version>.exe` from the [latest release](https://github.com/maluramichael/re-stta/releases/latest) and run it. The setup is not signed, so Windows SmartScreen may warn: "More info", then "Run anyway".
2. Click Install. It finds the game folder, or you choose it. The engine and its launcher are put next to the game, and `StarshipTroopers.exe`, the only file of the game that is replaced, is backed up.
3. Start the game with the desktop shortcut (the launcher) or with `StarshipTroopers.exe`.

Uninstall from "Apps" or with `restta-uninstall.exe` in the game folder: the original files come back, your saves stay.

The setup also works as an update of re-stta 0.1 to 0.3 and of the [STTA Community Patch](https://github.com/maluramichael/stta-community-patch): it removes their files and restores the game's own. The CD is not needed to play. Details of the setup: [installer.md](installer.md) (German).

## Systems

| Platform | What you need | State |
|---|---|---|
| Windows 10 and 11 | the game, a graphics card with OpenGL 2.1. No wrapper such as dgVoodoo | tested on Windows 11 |
| Windows XP SP3 to 8.1 | the same | the programs pass an import check against XP SP3, nobody has run them on XP to 8.1 |
| Linux | build game and launcher from source (SDL2, OpenGL 2.1), no package yet: [platforms.md](platforms.md) | automated runs reach a mission under WSL and on Arch Linux with an AMD GPU without a display; not played on a desktop, sound not tried |
| macOS | build from source (SDL2), no package yet: [macos.md](macos.md) | automated runs reach a mission, not played with sound |

## Launcher

![The launcher of re-stta](images/launcher.jpg)

`restta-launcher` (`restta-launcher.exe` on Windows) finds the game folder and has a control for the settings of `restta.ini` and the list of mods. "Cheats" on the Game page is for testing: it adds a teleporter into every mission to the menu in the game. The setting names in `restta.ini` are the same as in our other games (`window`, `skip_intro`, `music_volume` from 0 to 100 and so on); a file written by release 0.4.1 or earlier keeps its values, the old names are read and replaced when the game starts. Start switches for developers have no page. Given on the command line of the launcher (for example `restta-launcher --mission C1M5`), they reach the game when you press Play.

## Playing

Mouse and keyboard work as in the original. F10 opens the settings in the game (the key can be changed; with "Cheats" switched on in the launcher it also jumps into any mission, see [testing.md](testing.md#how-it-works)), Alt+Enter switches between window and full screen. Missions use your screen's resolution and widescreen if you like, the menus stay 4:3 with blurred or black borders. The engine reads the interface texts of your copy in English, German, French or Spanish (setting "Language" on the Game page of the launcher).

Saves use the original format. They are written to the game folder, or to `%APPDATA%\restta\` if Windows does not allow writing there (an installation under `C:\Program Files`).

## What is not there yet

- Not every mission has been won by a player's inputs: [release-gaps.md](release-gaps.md) lists the open ones. All 25 load and their scripts reach victory in tests.
- The intro films are skipped, there is no Indeo 5 picture decoder.
- Folders whose names use characters outside your Windows code page (for example Cyrillic) need Windows 10 version 1903 or newer.

The release can be behind `master`, see [testing.md](testing.md#what-the-current-release-can-play). To play the campaign through there is the older reference build, which runs on top of the original program, release [0.3.4](https://github.com/maluramichael/re-stta/releases/tag/v0.3.4): uninstall a newer release first, 0.3.4 needs the Nvidia patch.

## Trouble

- **The setup refuses the folder:** it needs `StarshipTroopers.exe`, the folders `Locale`, `units` and `missions` and `Fonts/font.b2d`. Choose the folder the game is installed in.
- **The game closes or shows a black window:** open an [issue](https://github.com/maluramichael/re-stta/issues) and attach `restta.log` from the game folder or from `%APPDATA%\restta\`.

Bugs, questions, ideas: the [Discord](https://malura.de/go/discord?ref=re-stta) is open too.

## Mods

The engine replaces data files, single texts and table values, and runs Lua scripts: [modding.md](modding.md).

[Federation War](https://github.com/Dottorpelli/federation-war) by Dottorpelli is the first community mod: more soldiers and bugs, extended ranks and medals, a scalable HUD and four device slots. It is built for the older reference build of re-stta 0.3.2 and does not run in the engine. Thanks to Dottorpelli for building on this project.

## Related

[stta-community-patch](https://github.com/maluramichael/stta-community-patch): unofficial patch for the original program that restores missing menu texts and fixes the mouse and the startup crash. Its findings are the starting point of this project.
