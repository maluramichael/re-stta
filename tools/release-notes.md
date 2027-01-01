> [!WARNING]
> **Brand new and barely tested.** We are pushing hard to get this playable, so expect bugs, crashes and things that feel wrong.
>
> **How far can you play?** All 25 missions load, but we only know that eight of them can be won. If you get stuck in one of the others, that is exactly the report we want.
>
> **Testers and helpers wanted.** Do you remember how this game played? Play a mission next to the original and tell us what is off: how the squad moves, speeds, health and damage, the bugs, or the texts and speech in your language. You need your copy of the game, no code. [How to help with testing](https://github.com/maluramichael/re-stta/blob/master/docs/testing.md), or come and say hi on [Discord](https://malura.de/go/discord?ref=re-stta).

re-stta 0.5.0 is a new engine for Starship Troopers: Terran Ascendancy that uses the data from your own copy of the game.

## New since 0.4.1

- **Battlefield HUD.** Selected units show rank, armour or health, ammunition, and shield or psi indicators where applicable. Officers and specialists retain their rank markers. The unit panel also shows how much shield or MISt cloak charge is left. During scripted camera sequences the combat HUD clears and the cinematic bars and speaking portrait stay visible.
- **Cursor.** A hand marks usable objects such as vacant guns, gates and transport stones. In other situations the pointer follows the original command modes, so you can see what a click will do.
- **Tanker deaths.** Tankers burst with flying pieces and blood, using the original models at their original scale.
- **Campaign.** Automated runs with a player's clicks and keys now also win Restore Hope (C1M5) and Desert Swarm (C2M2). The F10 Cheats tab lets you jump to any mission and choose the equipment to start with.
- **Startup and support.** Graphics drivers below OpenGL 2.1 get a message that names the driver, the version found and the requirement. `restta.log` now starts with the engine version, operating system and detected game edition. Regression tests cover installation layouts, game editions, unusual folder names, failed starts, widescreen, long sessions, movie files and packages with only engine files.

## Not there yet

- The campaign beyond Desert Swarm still needs playthroughs. To play the full campaign with the older reference build, use [0.3.4](https://github.com/maluramichael/re-stta/releases/tag/v0.3.4) after uninstalling the new engine. The older reference build requires the Nvidia patch.
- The scout suit's spy camera and the intro films are still missing.

## What you need

Use the CD version 1.0, patch 1.1 or the Nvidia patch. The Windows setup is tested on Windows 11. Linux x86_64 needs glibc 2.28 or newer. Automated runs reach a mission under Linux and macOS. See [Platforms](https://github.com/maluramichael/re-stta/blob/master/docs/platforms.md) for details and macOS build instructions.

## Install

- **Windows.** Run `restta-setup-0.5.0.exe` and select your game folder. You can install over a previous re-stta version. Uninstalling restores the original files and keeps your saves.
- **Linux.** Unpack `re-stta-linux-x86_64.tar.gz`, start `re-stta/restta-launcher`, choose your game folder and press Play. You can also start the engine with `./restta --data <game folder>`.

If startup fails, attach `restta.log` from the game folder or `%APPDATA%\restta\` to your report.
