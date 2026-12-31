> [!WARNING]
> **Brand new and barely tested.** We are pushing hard to get this playable, so expect bugs, crashes and things that feel wrong.
>
> **How far can you play?** All 25 missions load, but we only know that six of them can be won. If you get stuck in one of the others, that is exactly the report we want.
>
> **Testers and helpers wanted.** Do you remember how this game played? Play a mission next to the original and tell us what is off: how the squad moves, speeds, health and damage, the bugs, or the texts and speech in your language. You need your copy of the game, no code. [How to help with testing](https://github.com/maluramichael/re-stta/blob/master/docs/testing.md), or come and say hi on [Discord](https://malura.de/go/discord?ref=re-stta).

All the classics we are rebuilding: [games.devnetik.de](https://games.devnetik.de).

Run `restta-setup-<version>.exe` and pick your Starship Troopers folder (version 1.0, patch 1.1 or the Nvidia patch). Running it over an existing re-stta install updates it. Uninstalling restores your original files, your saves stay.

## 0.4.1

- The launcher has new title art, drawn for this project. The picture before was cut from a screenshot of the game data.
- The repository no longer holds assembly listings copied from the original exe. They belonged to the old hook rebuild, which this setup does not install.
- The last mission of the first chapter (C1M7) is now won by an automated run with a player's inputs: a soldier walking up to a target no longer stops when the weapons turn him, and the spit bugs leave their two zones after the attack, as in the original.
- Soldiers walk through the engineers and the family in C1M5, as in the original.
- Bugs see a soldier in stealth at half range.
- Game folders with names outside your Windows code page work now (Windows 10 version 1903 or newer).

The engine is the one introduced in [0.4.0](https://github.com/maluramichael/re-stta/releases/tag/v0.4.0): it reads the data files of your installation and runs no original code.

**This is an early version of the engine.** The rebuild of 0.3.x played the whole original game, the engine does not yet. If you want to finish the campaign today, stay on [0.3.4](https://github.com/maluramichael/re-stta/releases/tag/v0.3.4) (uninstall 0.4.x first; 0.3.4 needs the Nvidia patch).

## What is still missing

- **Campaign:** automated runs with a player's inputs win C1M2, C1M3, C1M4, C1M6, C1M7 and C2M1, the first mission of the second chapter. C1M5 is only won with a test help, and the later missions have not been played through.
- **Spy camera** of the scout suit (E).
- **Videos:** the intro movies are skipped.
- **Windows XP** to 8.1: the programs load according to an import check, nobody has run them there.

## Platforms

The setup is for Windows.

Linux (x86_64, glibc 2.28 or newer) has a download of its own, `re-stta-linux-x86_64.tar.gz`: unpack it with `tar xzf`, start `re-stta/restta-launcher`, choose the folder of your installed game and press Play (or `./restta --data <game folder>`). It is new and has not been played on a Linux desktop, and sound has not been tried there.

macOS builds from source, see [Platforms](https://github.com/maluramichael/re-stta/blob/master/docs/platforms.md).

Windows 10 and 11 are supported; Windows 11 is tested. Linux automated runs reach a mission under WSL and on Arch Linux, but Linux desktop play and sound have not been tested. macOS automated runs reach a mission; desktop play and sound have not been tested. Use the CD version 1.0, patch 1.1 or Nvidia patch. For problems, open an issue and attach `restta.log` from the game folder or `%APPDATA%\restta\`.

Setup and Linux archive are built by GitHub Actions from the tagged commit and contain only our own code, no game files.
