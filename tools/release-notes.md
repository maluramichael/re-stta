Run `restta-setup-<version>.exe` and pick your Starship Troopers folder (version 1.0, patch 1.1 or the Nvidia patch). Running it over an existing re-stta install updates it. Uninstalling restores your original files, your saves stay.

## 0.4.0: a new engine

re-stta now installs its own engine, `restta`, written from scratch. It reads the data files of your installation and runs no original code.

- No dgVoodoo and no other wrapper: the engine draws with OpenGL 2.1.
- Free resolution and widescreen in missions, window, borderless or full screen with Alt+Enter, a scaled interface and 4:3 menus with blurred or black borders.
- A new launcher with every setting, a mod list and data and Lua mods. F10 opens the settings in the game.
- Works with the game data of 1.0, 1.1 and the Nvidia patch. You no longer have to install the Nvidia patch first.
- Saves use the original format. Saves of earlier re-stta versions are kept.

**This is an early version of the engine.** The rebuild of 0.3.x played the whole original game, the engine does not yet. If you want to finish the campaign today, stay on [0.3.4](https://github.com/maluramichael/re-stta/releases/tag/v0.3.4). To go back from 0.4.0, uninstall it and run the 0.3.4 setup (it needs the Nvidia patch).

## What is still missing

- **Campaign:** automated runs with a player's inputs win C1M2, C1M3, C1M4 and C1M6. All 25 missions load and their scripts reach victory in tests, but the others have not been played through.
- **Special commands:** shield dome (Q), psychic powers, micro rockets (Y), spy camera (E), waypoints and patrol. Twin50 and Twin80 gun turrets do not shoot.
- **Behaviour:** no chariot escorts or mind control of the brain bug, royal warriors do not leap, bugs see stealthed soldiers at full range, soldiers can get stuck on other units.
- **Picture:** flames, air strike smoke and debris, soldiers leaving the dropship one by one. The HUD compass points the wrong way.
- **Videos:** the intro movies are skipped.
- **Windows XP** to 8.1: the programs load according to an import check, nobody has run them there.
- Game folders whose names use characters outside your Windows code page need Windows 10 version 1903 or newer.

## Mods made for 0.3.x

This release breaks the mod interface of the rebuild. `stta-re.dll` and `D3D.dll` are gone and cannot be replaced, so mods built on them, such as Federation War, do not work with 0.4.0: installing it over such a mod removes its two DLLs. Stay on the re-stta version your mod asks for. The downloads of 0.3.3 and 0.3.4 stay on the releases page. The engine has its [own mod system](https://github.com/maluramichael/re-stta/blob/master/docs/modding.md).

## Platforms

The setup is for Windows. Linux and macOS build from source, see the [README](https://github.com/maluramichael/re-stta#requirements).

The setup is built by GitHub Actions from the tagged commit and contains only our own code, no game files.
