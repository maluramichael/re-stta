# Modding and stable interfaces

Status 22.12.2026 (cards #3806, #3989, #3776). Two things live here: the **mod system of the engine** (`restta.exe`, first section) and what **existing mods of the older hook runtime** rely on, so we do not break it by accident (second half). The second half describes only what is verified in this repository and in the public source of the mod.

## Mods for the engine

Engine mod version: 0.4
Lua API version: 1

A mod can replace game data (data mod) and run Lua code that reacts to a mission (logic mod). Both come in one folder under `mods/` next to `restta.exe`. The launcher lists them on its **Mods** tab: tick, order, description, conflicts. The engine never changes the game folder. Names on this page are only added to. A change that breaks a mod gets a new Lua API version and a note in the release notes; the test `mods: Schnittstelle` fails when a name disappears from this page.

```
<game folder>/
  restta.exe
  mods/
    load_order.txt
    my-mod/
      mod.ini
      main.lua                  Lua entry, only with "script"
      textures/..., sound/...   files that replace game files of the same path
      text/eng.txt              single texts
      tables/st_db_attr.csv     single table cells
```

### load_order.txt

One folder name per line, the **top line wins**. `# <folder>` is a mod that is switched off, `##` starts a comment. The launcher writes the file. Without it, or without an active line, the game runs without mods.

`--nomods` starts without mods, `--mods DIR` uses another folder. Unattended runs (`--sweep`, `-showcase`, `--record`, `--replay`) load no mods unless `--mods` is given.

### mod.ini

```ini
[mod]
name = My mod
version = 1.0
author = Me
description = One sentence for the list in the launcher
min_engine = 0.4
script = main.lua
api = 1
```

All keys are optional. A `min_engine` or `api` newer than this engine skips the whole mod; the launcher shows why.

### Data mods

| In the mod folder | Replaces |
|---|---|
| any other path, for example `textures/BUG.PPM` or `missions/c1m1a/...` | the whole game file of the same path (case does not matter); a path the game does not have is found when something asks for it by name |
| `text/<lang>.txt` with `line<n>=Text` (`eng`, `ger`, `fre`, `spa`; cp1252) | single lines of `locale/localedata.<lang>` |
| `tables/st_db_attr.csv` | single cells of `units/st_db_attr.txt` |

The table file has a header such as `type,HP,SPD` and one row per unit type number (the first column of `units/st_db_attr.txt`, the number `unit.type` returns). Empty cells change nothing. Strike team soldiers bring their own stats from the platoon, so a cell changes what the mission creates from the table (bugs, structures, objects), not the soldiers already in your platoon. Columns: `Operator`, `RANK`, `Grade`, `Experience`, `NumClips`, `NumHarnessClips`, `ContextSensitiveValue`, `Class`, `ACC`, `MOR`, `ARM`, `HP`, `RANGE`, `PSI`, `SPD`, `STR`, `AMMO`, `MASS`, `FORCE`, `SIZE`, `RU`, `NHR`, `NHL`, `INT`, `GNT`, `ABILITY`, `ARRIVAL`.

Not replaced: `platoons/` (the player's saves), `*.lua`, `mod.ini` and `readme*`. Two mods can change different lines or cells of the same table; the same file, line or cell twice is a conflict, listed in the launcher and in `restta.log`.

### Lua mods

A mod with `script` and `api` gets its own Lua 5.4 machine per mission (the shared host of [anvil](https://github.com/maluramichael/anvil)). No `io`, `os`, `debug`, `package` or `require`; `math.random` is gone, use `engine.random`, which is seeded from the mission seed. Each call may run 2 million instructions and the machine may use 48 MB. A mod that errors or exceeds a limit is stopped with one line in `restta.log`; the game and the other mods go on. Lua variables live only for one mission.

Register with `engine.register_handler(name, function)`; an unknown name is an error. Handlers run at the end of a logic tick (30 per second), the bottom mod first.

| Event | Arguments |
|---|---|
| `on_mission_start` | level name, for example `"C1M1A"` |
| `on_tick` | tick number |
| `on_unit_created` | unit id |
| `on_unit_damaged` | unit id, attacker id (0: none), damage |
| `on_unit_killed` | unit id, attacker id, unit type of the victim |
| `on_weapon_fired` | unit id, weapon type |
| `on_mission_end` | `"won"`, `"lost"`, `"restart"` or `"aborted"` |
| `on_key` | key name (`"F6"`, `"A"`, `"Kp1"`, `"Space"` ...). The key still does what it does in the game, so pick a free one |

Unit ids start at 1. A function given an id that does not exist returns `nil` (or `false` for orders).

| Function | Result |
|---|---|
| `game.level()`, `game.tick()` | level name, current tick |
| `unit.count()`, `unit.id(i)` | number of units, id of the i-th (1 based) |
| `unit.type(id)`, `unit.kind(id)`, `unit.side(id)` | type number; `"soldier"`, `"bug"`, `"vehicle"`, `"structure"`, `"object"`; `"human"`, `"computer"` |
| `unit.alive(id)`, `unit.strike_team(id)`, `unit.selected(id)` | booleans |
| `unit.health(id)`, `unit.max_health(id)` | hit points |
| `unit.x(id)`, `unit.y(id)`, `unit.z(id)` | position in metres, z up |
| `unit.screen_x(id)`, `unit.screen_y(id)` | pixel above the unit, `nil` off screen |
| `unit.heal(id, points)`, `unit.hurt(id, points)` | change health, return the points applied; hurt leaves at least 1 and skips invulnerable units |
| `unit.move(id, x, y)`, `unit.attack(id, target)`, `unit.stop(id)` | give an order as the player would (own, unscripted units only), return `true` or `false` |
| `ui.text(x, y, text)`, `ui.bar(x, y, w, h, fraction)` | draw until the next tick, so call them from `on_tick` |
| `ui.width()`, `ui.height()` | size of the picture |
| `engine.log(...)`, `engine.random([m [, n]])`, `engine.api` | log to `restta.log`, mod random number, API version |

Example: [`examples/health-bars`](examples/health-bars) draws a health bar over every enemy (F6 switches it). Copy the folder to `mods/` and tick it in the launcher.

## What exists today

- **Federation War** by Dottorpelli, <https://github.com/Dottorpelli/federation-war>: the first community mod (more soldiers and bugs, extended ranks and medals, HUD scale, four device slots). It targets the **hook runtime of re-stta 0.3.1** (`stta.exe`, `stta-re.dll`, `D3D.dll`), not the engine rewrite (`restta.exe`). Thanks to Dottorpelli for building on this project and for documenting the mod's own files so well.
- Since 22.12.2026 the setup built from `master` installs the engine instead of the hook rebuild and takes a mod's two DLLs out of the folder (card RST-5470). No release ships that yet; the release notes and a note to the mod author come with the release.
- The engine rewrite (`engine/`) has its own mod system, described next. A mod of the hook runtime does not load in the engine and the other way round.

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

## Build a mod for the hook runtime (0.3.x)

The supported way is the one Federation War uses: fork or pin this repository at a release commit, change `src/re/game/` and `src/d3d/game/`, build with the steps in `CLAUDE.md` (`cmake`, Win32), and ship the two DLLs plus your own folder. Ship nothing of the game, and keep your files out of the list above. Test with `re_tests` (no game data needed) and a run in a copy of an installation (`tools/run.ps1`).
