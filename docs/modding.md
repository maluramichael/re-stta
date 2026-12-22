# Modding and stable interfaces

Status 13.12.2026 (cards #3806, #3989). This page lists what existing mods rely on, so we do not break it by accident. It describes only what is verified in this repository and in the public source of the mod.

## What exists today

- **Federation War** by Dottorpelli, <https://github.com/Dottorpelli/federation-war>: the first community mod (more soldiers and bugs, extended ranks and medals, HUD scale, four device slots). It targets the **hook runtime of re-stta 0.3.1** (`stta.exe`, `stta-re.dll`, `D3D.dll`), not the engine rewrite (`restta.exe`). Thanks to Dottorpelli for building on this project and for documenting the mod's own files so well.
- Since 22.12.2026 the setup built from `master` installs the engine instead of the hook rebuild and takes a mod's two DLLs out of the folder (card RST-5470). No release ships that yet; the release notes and a note to the mod author come with the release.
- The engine rewrite (`engine/`) has no mod interface yet. The shared Lua host of anvil (`anvil::lua`) is not linked into it. Everything below is about the 0.3.1 runtime.

## How Federation War works (read from its public source, 09.12.2026, updated for v0.1.11)

1. Its build fetches **this repository at commit `86b09fb` (tag `v0.3.1`)**, checks that exact commit and a clean tree, applies a guarded overlay of text replacements (`overlay/apply*.py`) to `src/re/game/*.cpp`, `src/d3d/game/*.cpp` and the tests, and builds `stta-re.dll` and `D3D.dll` from that.
2. Its updater copies **both DLLs together** into an existing 0.3.1 installation (with backup) and adds its own folder `FederationWar/` (INI files and artwork).
3. Since v0.1.11 (Operation Clear Horizon) the package also carries an x64 Direct3D 11 renderer under `FederationWar/Renderer/` (`FW-Renderer.exe`, `nvngx_dlss.dll`, its licence and notice), on by default on x64 Windows, and the standalone **FW Updater 3.2.0** installs it together with the two DLLs in one transaction. Settings live in `FederationWar/visuals.ini`. All of it stays inside the mod's folder.
4. It never ships the game, `StarshipTroopers.exe`, `D3D_orig.dll`, `stta-d3d-image.bin`, a launcher or data archives. It needs them from the installed re-stta.

Consequence: changes to our source after `v0.3.1` cannot break the mod's build, because the overlay is pinned to that commit. What can break it is anything that changes **how an installed 0.3.1 folder works with a replaced pair of DLLs**, and the files it checks or leaves alone. That is the stable interface below.

## Stable interface (do not change without a reason)

Anything in this list may only change in a backward compatible way. A real break needs a decision, an entry in the release notes and a note to the mod author (draft to the project owner, who sends it).

### Files in the game folder

| File | Role | Who relies on it |
|---|---|---|
| `stta.exe` | starts the game and loads the rebuild | the updater launches it ("LAUNCH STTA"), players start through it |
| `stta-re.dll`, `D3D.dll` | the rebuild and the own renderer wrapper, **always replaced as a matched pair** | the mod's updater (policy: "Replace together, after backup") |
| `StarshipTroopers.exe` | the exe the original game starts from; required for a valid installation | the updater's installation check |
| `StarshipTroopers.orig.exe` | the retail exe that `stta.exe --make-image` reads | `stta.exe` |
| `D3D_orig.dll` | the original renderer; the source for `stta-d3d-image.bin` | the updater requires `D3D_orig.dll` or `stta-d3d-image.bin` |
| `stta-image.bin`, `stta-d3d-image.bin` | generated images, never shipped by a mod | the updater treats both as protected |
| `units/st_db_attr.txt`, `missions/` | game data of the installation | the updater's installation check |
| `launcher.ini`, `restta.ini`, `*.plt`, saves, `sessione/`, `portraits/`, `sttafix-backup/` | the player's settings and state | the updater never touches them |
| `stta-re.log`, `stta-d3d.log`, `btlog.log` | logs the mod's installation guide tells players to attach to a report | players and the mod author |

The folder `FederationWar/` belongs to the mod. Neither the setup nor the uninstaller may delete or rewrite it (the uninstaller only removes files listed in `sttafix-backup\files.txt`).

### Exports and start path

- `stta.exe` calls `re_make_image` and `re_image_start` in `stta-re.dll` and `d3d_make_image` in `D3D.dll` by name (`src/launcher/launcher.cpp`). It starts the image when `stta-image.bin` exists and falls back to the hook start otherwise (`src/launcher/mode.h`).
- `stta-re.dll` calls `restta_view` and `restta_letterbox` in `D3D.dll` (`src/re/game/input.cpp`).
- Signatures stay as they are (`int __cdecl (const char*, const char*)`, `int __cdecl ()`, `int __cdecl (RECT*)`). New exports are fine, removing or renaming one is a break.
- `stta.exe --make-image` has to keep working with a DLL pair of an older revision in the folder: it only asks the installed DLLs through the exports above and writes the two image files.

### Settings

- Registry `HKCU\Software\re-stta` (`DisplayMode`, `UiScale`, `WindowWidth`, `WindowHeight`, `Borders`, `MouseCapture`, `Full Screen`) and the game's own `HKCU\Software\BTS\SPPD\...` preferences keep their names and meaning.
- Environment switches of the runtime (`STTA_RE_OFF`, `STTA_RE_POISON`, `STTA_RE_BACKGROUND`, `STTA_RE_TRACE`, `STTA_IMAGE`) keep working as documented in `docs/architektur.md`.

## Rules for changes

1. Before changing a name, path, export or file role above: search this page and `tests/test_mod_interface.py` first. The test fails when a name goes away.
2. Prefer adding over changing. If a file or setting has to move, read the old place as a fallback for at least one release.
3. A break goes into the release notes and the README changelog and is announced to the mod author before the release. Nothing is sent to anyone without the project owner's approval.
4. A new installer or launcher update replaces `stta-re.dll` and `D3D.dll`, and with them a mod's DLLs. That is expected (the mod is rebuilt against the new commit by its author), but the setup must not delete `FederationWar/` or any file it does not list in its own manifest.

## Build a mod today

The supported way is the one Federation War uses: fork or pin this repository at a release commit, change `src/re/game/` and `src/d3d/game/`, build with the steps in `CLAUDE.md` (`cmake`, Win32), and ship the two DLLs plus your own folder. Ship nothing of the game, and keep your files out of the list above. Test with `re_tests` (no game data needed) and a run in a copy of an installation (`tools/run.ps1`).

There is no data-driven mod loader yet. A Lua based one for the engine is prepared in the shared code (`re/lua_host.h` of anvil) and will be documented here once the engine uses it.
