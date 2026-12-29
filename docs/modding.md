# Modding and stable interfaces

Status 28.12.2026 (cards #3806, #3989, #3776, RST-5473, RST-6054, RST-6524, RST-6528). Two things live here: the **mod system of the engine** (`restta.exe`, first section) and what became of the **mods for the older hook runtime** (second half).

## Mods for the engine

Engine mod version: 0.5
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
      tables/support.csv        air strikes and medevacs per mission
      tables/combat.ini         combat values and single damage factors
      tables/bugs.ini           detection, pursuit and attackers per target of bug types
      tables/research.ini       research with cost, prerequisites and effects
      tables/ranks.ini          ranks, XP thresholds, limits per platoon, bonuses
      tables/medals.ini         new medals and bonuses of the awards
      tables/equipment.ini      equipment places, new devices, limits
      tables/limits.ini         platoon size and the bug nests of a mission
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
| `tables/support.csv` | how many air strikes and medevacs a mission gives (0.5) |
| `tables/combat.ini` | combat values the original has in its code, and single damage factors, see [Combat values](#combat-values) (0.5) |
| `tables/bugs.ini` | how bugs of a type notice, chase and share targets, see [Bug values](#bug-values) (0.5) |
| `tables/research.ini` | adds to the upgrades after a mission, see [Research](#research) (0.5) |
| `tables/ranks.ini`, `tables/medals.ini` | ranks, XP thresholds, limits per platoon, medals and their bonuses, see [Careers](#careers) (0.5) |
| `tables/equipment.ini` | equipment places of a soldier, new passive devices, pieces per strike team, see [Equipment](#equipment) (0.5) |
| `tables/limits.ini` | platoon size and level limits, see [Platoon size](#platoon-size); bug nests of a mission, see [Swarms](#swarms) (0.5) |

The table file has a header such as `type,HP,SPD` and one row per unit type number (the first column of `units/st_db_attr.txt`, the number `unit.type` returns). Empty cells change nothing. Strike team soldiers bring their own stats from the platoon, so a cell changes what the mission creates from the table (bugs, structures, objects), not the soldiers already in your platoon. Columns: `Operator`, `RANK`, `Grade`, `Experience`, `NumClips`, `NumHarnessClips`, `ContextSensitiveValue`, `Class`, `ACC`, `MOR`, `ARM`, `HP`, `RANGE`, `PSI`, `SPD`, `STR`, `AMMO`, `MASS`, `FORCE`, `SIZE`, `RU`, `NHR`, `NHL`, `INT`, `GNT`, `ABILITY`, `ARRIVAL`.

`tables/support.csv` has the header `level,air_strikes,medevacs` and one row per level name (`C1M2`, `C2M7` ...) or `*` for all levels; the row of a level wins over `*`. Numbers from 0 to 99, empty cells keep what the game gives. A level where the game gives none offers the support as soon as the number is above 0, to the same soldiers as usual (air strike: the lieutenant, medevac: the medics).

```
level,air_strikes,medevacs
*,,4
C1M2,2,
```

Not replaced: `platoons/` (the player's saves), `*.lua`, `mod.ini` and `readme*`. Two mods can change different lines or cells of the same table; the same file, line or cell twice is a conflict, listed in the launcher and in `restta.log`.

### Combat values, bug values, research, careers, equipment

`tables/st_db_attr.csv`, `combat.ini`, `bugs.ini`, `research.ini`, `ranks.ini`, `medals.ini` and `equipment.ini`: [modding/data](modding/data.md).

### Platoon size

`tables/limits.ini` gives the platoon more places (0.5), in the same format as `combat.ini`. Every key is optional.

```ini
[limits]
platoon = 64               ; soldiers in the platoon, 57 (the game's) to 96
strike_team = 28           ; places in the strike team, specialists included, 21 to 48
specialists = 4            ; of them specialists, 3 to 4
squads = 4                 ; squads of the strike team, 3 to 4

[mission.c3m7]             ; folder of one level under missions/
troopers = 24              ; troopers this level lets deploy
specialists = 4            ; specialists this level lets deploy
```

- **The reserve** is `platoon - strike_team` and has at least 36 places, the strike team keeps at least 18 troopers beside its specialists. A key no mod sets follows from the others: `specialists = 4` alone gives a strike team of 22 and a platoon of 58. A value that does not fit is left out with file, line and reason.
- **Levels keep their own limits.** `[limits]` makes places, a `[mission.<folder>]` section raises what one level lets deploy. It never lowers it. A strike team carried over into a level that allows fewer gives the rest to the reserve (AutoSelect); when the reserve is full, it launches as it is.
- Platoon setup, AutoSelect, the debriefing, recruits and the rank limits count the whole platoon.
- **In the mission** every soldier of the strike team is created and lands. The first 22 take the places of the game's formation `[Launch_V]`, the others stand in further rows behind it, or near the leader where the rows leave the walkable ground.
- **HUD:** the strike team panel gets one more row per six troopers beyond 18 (or for the fourth specialist), built from the game's own panel art; every soldier has a place to click. With `squads = 4` there is a fourth squad and its button: the next six troopers, led by the first of them, plus the fourth specialist in the button's selection. Troopers beyond four squads have places but no squad. The keys 1 to 9 stay the squads you store yourself with Alt.
- **Between missions:** Platoon Setup, the equipment page and the debriefing work on every place. The frames keep the game's three squad rows, three specialist places and 36 reserve places and scroll: two arrows in the right border, or the mouse wheel over the frame (also while you drag a soldier). The specialist places scroll along with the squads. The debriefing counts every deployed soldier.
- **Save game:** soldiers on added places are the unit lines `Unit57` and up, written only when occupied. Without the mod the engine does not use them and writes them back, with their [saved data](#saved-data), so the save gets them back with the mod. The original game skips these lines.

### Swarms

A `[mission.<folder>]` section of `tables/limits.ini` also sets how many bugs the nests of a mission bring (0.5). `[mission.*]` holds for every mission, a key of the mission's own section wins over it. Every key is optional.

| Key | Meaning | In the game | Bounds |
|---|---|---|---|
| `bugs_total` | living bugs of all nests together | 0 to 100 by level | 0 to 800 |
| `nest_passive` | bugs a quiet nest keeps alive | 0, or the nest file | 0 to 120 |
| `nest_alert` | the same for an alarmed nest (an enemy within 25 m) | 1 to 12 by level, or the nest file | 0 to 120 |
| `nest_total` | bugs a nest produces in all, then only workers; -1 without end | 5 to 15 or -1 by level, or the nest file | -1 to 100000 |
| `passive_seconds`, `alert_seconds` | time between two bugs of one nest, 0 none | 20, and 1 to 10 by level | 0 to 600 |
| `wake_radius` | metres around a closed nest in which enemies make it break open | 60 | 0 to 500 |

- The keys win over the level and over the nest files. A mission script that changes a nest later still wins.
- A nest holds 40 bugs in the game. With `nest_passive` or `nest_alert` it holds what they ask for, up to 120.
- While 1000 units live on the map, the nests wait.
- As in the game, a nest far from your soldiers and the camera only sends out workers, and a nest that sleeps until the mission wakes it stays asleep.
- [`examples/swarm`](examples/swarm) brings up to 800 bugs into C3M4. Cost per tick: [scale.md](engine/scale.md#swarms-of-800-bugs).

### Nest files

Each nest reads `missions/<folder>/bh_<name>.txt` of the game folder (`<name>` is the note of its node in the mission's path net). A mod replaces such a file like any other [data file](#data-mods). One value per line, spaces around `=`:

| Line | Meaning |
|---|---|
| `passive = 3 20000` | quiet nest: bugs it keeps alive, then milliseconds between two (0 keeps the level's) |
| `alert = 5 8000`, `special = 0 0` | the same for an alarmed nest and for the mode mission scripts use |
| `bug_type = warrior 75` | share of a type: `warrior`, `hopper`, `royalwarrior`, `spitbug`, `plasma`, `tanker`, `rhino`, `cherrybomber`, `chameleon`, `chariot`, `consorts`, `holland`, `larval`, `brain_level_0`, `psycho_worker`. The first such line replaces the default of 100 % warriors |
| `totalbugs = 10` | bugs the nest produces in all, -1 without end |
| `centrebugs = 2`, `num_workers = 15` | guards at the nest, workers |
| `startmode = 1`, `id = 3` | mode at the start (0 quiet, 1 alarmed, 2 special), the number mission scripts find the nest by |
| `threshold = 1.5` | how much alarm a closed nest needs to break open |
| `activated = false`, `dormant` | the nest produces nothing, does not wake on its own |
| `tanker_hole`, `spawning_point`, `erupted`, `egg_cluster`, `cage`, `hopper_cage`, `training_cage`, `queen`, `wall` | kind of nest; some need a nest with or without objects on the map, `restta.log` says so |

Do not leave blank lines: as in the game, the line after a blank one is not read. `//` starts a comment.

### Lua mods

A mod with `script` and `api` gets its own Lua 5.4 machine per mission (the shared host of [anvil](https://github.com/maluramichael/anvil)). No `io`, `os`, `debug`, `package` or `require`; `math.random` is gone, use `engine.random`, which is seeded from the mission seed. Each call may run 2 million instructions and the machine may use 48 MB. A mod that errors or exceeds a limit is stopped with one line in `restta.log`; the game and the other mods go on. Lua variables of the mission machine live only for one mission. What has to last goes into the save with `store` (below).

Register with `engine.register_handler(name, function)`; an unknown name is an error. Handlers run at the end of a logic tick (30 per second), the bottom mod first.

| Event | Arguments |
|---|---|
| `on_mission_start` | level name, for example `"C1M1A"` |
| `on_tick` | tick number |
| `on_unit_created` | unit id |
| `on_unit_damaged` | unit id, attacker id (0: none), damage |
| `on_unit_killed` | unit id, attacker id, unit type of the victim |
| `on_unit_healed` | unit id of the patient, unit id of the medic, hit points. Once per treatment: when the patient is full or the medic stops, turns to another patient or dies. A treatment still running when the mission ends is not reported (0.5) |
| `on_unit_repaired` | unit id, unit id of the combat engineer, armour points. Same rule as healing (0.5) |
| `on_equipment_used` | unit id, type number of the item it used up: nerve gas, nova bomb, combat booster (0.5). A booster fires only this, not `on_unit_healed` |
| `on_weapon_fired` | unit id, weapon type |
| `on_mission_end` | `"won"`, `"lost"`, `"restart"` or `"aborted"`; soldiers of the strike team that fell, dead units of the computer side (the two numbers since 0.5) |
| `on_key` | key name (`"F6"`, `"A"`, `"Kp1"`, `"Space"` ...). The key still does what it does in the game, so pick a free one |

The `soldier` functions read the platoon record as it was when the mission started: what happens in the mission is added in the debriefing. For units without a record (bugs, civilians) they return `nil`. A mod that uses names marked 0.5 sets `min_engine = 0.5`.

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
| `unit.move(id, x, y)`, `unit.attack(id, target)`, `unit.stop(id)` | give an order as the player would, to own units and to bugs of either side (unscripted only, no flying or leaping bug), return `true` or `false`. A bug's own AI waits until the order is done: arrived, target dead or `stop` (bugs since 0.5) |
| `unit.attack_move(id, x, y)` | like `unit.move`, but a soldier stops for every enemy in reach and walks on when it is gone (0.5) |
| `unit.modify(id, stat, factor, seconds)` | multiply a value of a unit for a while, see below; `false` for a dead or unknown unit (0.5) |
| `unit.modifier(id, stat)` | factor in force now, 1 without one (0.5) |
| `support.airstrikes()`, `support.medevacs()` | how many are left in this mission (0.5) |
| `support.airstrike(x, y [, id])` | call an air strike on the point, by unit `id` or else the first soldier who can; `false` when nobody can or none is left (0.5) |
| `support.medevac(id)` | call the boat for the fallen soldier `id`, by a living medic; `false` without medic, boat or a soldier still waiting (0.5) |
| `soldier.rank(id)`, `soldier.level(id)`, `soldier.experience(id)` | rank 0 to 8 (higher with a career mod), level 1 to 50, experience of a strike team soldier (0.5) |
| `soldier.kills(id)`, `soldier.missions(id)` | kills and missions of the soldier's career (0.5) |
| `soldier.award(id, n)` | value of award slot n (1 to 8), 0: none (0.5) |
| `soldier.equipment(id, slot)` | unit type number of the item in slot 1 or 2 (weapons), 3 or 4 (devices), 5 or 6 (extra devices), 7 or 8 (extra weapons); a device of a mod is the string `<mod folder>:<id>`; `nil` if empty (0.5) |
| `soldier.slot(id)` | platoon slot of a strike team soldier, for `ui.preview` (0.5) |
| `ui.text(x, y, text)`, `ui.bar(x, y, w, h, fraction)` | draw until the next tick, so call them from `on_tick` |
| `ui.width()`, `ui.height()` | size of the picture |
| `engine.log(...)`, `engine.random([m [, n]])`, `engine.api` | log to `restta.log`, mod random number, API version |

`stat` is one of `"accuracy"` (hit chance), `"sight"` (how far the unit looks for targets), `"speed"`, `"damage_dealt"` or `"damage_taken"`. The factor goes from 0 to 10 and the time from 0 to 3600 seconds (30 ticks each). A unit has one factor per stat: a new call replaces the running one, also the one of another mod, so calling it again and again from `on_tick` renews a bonus without stacking it. When the time is over the factor is 1 again. Weapons with a fixed accuracy of their own are not affected by `"accuracy"`.

#### Panels

Both kinds of Lua machine draw with the same functions. Everything lasts one tick, so draw again in every `on_tick` or `on_menu_tick`. Coordinates are pixels of the game picture (640 by 480 in the menus); later calls lie on top. At most 256 draws per tick.

| Function | Result |
|---|---|
| `ui.panel(x, y, w, h)` | a framed dark box. A left click on a panel or button stays with the mod and does not reach the game below (0.5) |
| `ui.image(x, y, w, h, path)` | a picture of the game or of the mod folder, stretched into the box. PPM files only, like the textures of the game: `<mod>/textures/name.ppm` is `"textures/name.ppm"`. A missing file draws nothing (0.5) |
| `ui.button(id, x, y, w, h, label)` | a button; returns `true` in the tick after the player clicked it. `id` names it within the mod (0.5) |
| `ui.tooltip(x, y, w, h, text)` | shows `text` at the mouse pointer while it is over the box (0.5) |
| `ui.preview(x, y, w, h, slot)` | the 3D model of the soldier on platoon slot `slot` with suit and weapons. At most 4; drawn over everything else of the picture (0.5) |
| `ui.scale()` | how many pixels one point of the mission HUD is, 1 in the menus. Read only: the scale is a setting of the player (0.5) |

#### Menus and campaign

The script runs a second time in a menu machine that lives from the start of the front end to the end of the program, with the same limits; a call that takes more than 2 ms twice in a row is reported once in `restta.log`. It has `engine`, `ui` and `campaign`, but no `game`, `unit`, `support` or `soldier`; the mission machine has no `campaign`. Both accept all event names, so one file can handle both: call anything but `engine` only inside handlers. The two machines share no variables. Unattended runs without `--mods` load no mods.

| Event | Arguments |
|---|---|
| `on_screen_open` | screen name: `"main_menu"`, `"new_platoon"`, `"load_save"`, `"overview"`, `"briefing"`, `"debriefing"`, `"research"`, `"platoon"`, `"equipment"`, `"training_select"`, `"options"`, `"movie"` (0.5) |
| `on_screen_close` | screen name (0.5) |
| `on_menu_tick` | screen name, every tick while a menu is shown (0.5) |
| `on_campaign_loaded` | none, once per visit of the menus when a platoon is there (0.5) |
| `on_soldier_shown` | platoon slot of the soldier selected on the platoon or equipment screen (0.5) |
| `on_debriefing` | outcome as in `on_mission_end`, level name, soldiers lost, enemies killed; when the debriefing is shown (0.5) |
| `on_promotion` | platoon slot, old rank, new rank (like the field `"rank"`); once for every soldier the debriefing promotes, right after `on_debriefing`. Until the debriefing is closed, `campaign.soldier` still reads the record from before the mission; closing it may move the soldier to another slot (0.5) |

Platoon slots count from 1: 1 to 36 are the reserve, 37 to 57 the strike team. The functions that change something follow the rules of the screens and return `false` when the rules or the open screen do not allow it.

| Function | Result |
|---|---|
| `campaign.level()`, `campaign.training()` | next level of the platoon (`nil` without platoon); boolean (0.5) |
| `campaign.soldier(slot, field)` | `nil` for an empty slot. Fields: `"name"`, `"rank"`, `"level"`, `"experience"`, `"kills"`, `"missions"`, `"type"`, `"suit"`, `"weapon1"` to `"weapon4"`, `"tech1"` to `"tech4"` (`"type"` and the places are unit type numbers, a device of a mod is the string `<mod folder>:<id>`, `nil` if empty) (0.5) |
| `campaign.award(slot, n)` | value of award slot n (1 to 8), 0: none (0.5) |
| `campaign.selected()` | slot of the selected soldier, `nil` without (0.5) |
| `campaign.points()`, `campaign.researched(row)` | unspent research points; whether a research is bought. `row` counts the rows of the research screen (1 to 14 the game's upgrades, then the mods') or is an id such as `"base_11"` or `"my-mod:hollow_point"` (0.5) |
| `campaign.move(from, to)` | drag a soldier to another slot, on the campaign screens except the debriefing (0.5) |
| `campaign.equip(slot, place, type)` | put an item on: `place` is `"weapon1"` to `"weapon4"`, `"tech1"` to `"tech4"` or `"suit"`, the third and fourth only while a mod opens them; `type` is a unit type number or `<mod folder>:<id>`; only items the equipment screen offers (0.5) |
| `campaign.research(row)` | buy or give back a research (row or id as above), on the research screen after a mission (0.5) |

The HUD scale and the renderer cannot be changed by a mod.

Examples: [`examples/platoon-panel`](examples/platoon-panel) puts a panel with picture, button, tooltip and soldier model on platoon setup and one into the HUD. [`examples/health-bars`](examples/health-bars) draws a health bar over every enemy (F6 switches it). [`examples/leadership`](examples/leadership) gives the soldiers near the highest ranked one a bonus that ends when they walk away. Copy a folder to `mods/` and tick it in the launcher.

### Saved data

The `store` table keeps values in the save game, so they are there in the next mission and after loading (0.5). Every mod sees only its own values, kept under the name of its folder: renaming the folder loses them.

| Function | Result |
|---|---|
| `store.campaign(key)`, `store.set_campaign(key, value)` | a value of the campaign |
| `store.platoon(key)`, `store.set_platoon(key, value)` | a value of the platoon |
| `store.soldier(id, key)`, `store.set_soldier(id, key, value)` | a value of one soldier: in a mission `id` is the unit id, in the menus the platoon slot as in `campaign.soldier` |
| `store.version()`, `store.set_version(n)` | the version of your own data, 0 until you set one: check it after an update of your mod and convert old values |

A value is a text, a number or a boolean; `nil` removes the key. The setters return `false` and change nothing when there is no platoon or no such soldier, the key is longer than 64 bytes, a text is longer than 1024 bytes, or the mod would keep more than 64 KiB (all mods together: 256 KiB; every entry counts its key, its value and 8 bytes).

- What a mission writes is saved after a **won campaign mission**. A lost, restarted or aborted mission and the training leave the save as it was.
- What the menus write is part of the loaded platoon and is saved with it, like the changes made in platoon setup. Before a platoon is loaded, and while the script loads, there is nothing to read or write.
- A soldier keeps the values when the platoon setup or the debriefing moves them to another slot. The values of a fallen soldier go with them; a recruit starts empty.
- The data of a mod that is switched off or missing stays in the save. The original game loads such a save but drops the data when it saves.

```lua
engine.register_handler("on_mission_end", function(outcome)
    if outcome ~= "won" then return end
    store.set_campaign("missions", (store.campaign("missions") or 0) + 1)
end)
```

## Mods for the hook rebuild (re-stta 0.3.x)

Up to 0.3.4 re-stta installed the hook rebuild (`stta.exe`, `stta-re.dll`, `D3D.dll`), and mods could replace the two DLLs. **Since 0.4.0 the setup installs the engine, and that interface is gone** (cards RST-5470, RST-5473). The engine has no DLLs to replace, a mod of the hook runtime does not load in it and the other way round.

- **Federation War** by Dottorpelli, <https://github.com/Dottorpelli/federation-war>, was the first community mod (more soldiers and bugs, extended ranks and medals, HUD scale, four device slots). Its v0.1.14 (public source, read 25.12.2026) builds on re-stta **0.3.2** (its `overlay/apply.py` accepts only commit `4de6dc5`, tag `v0.3.2`) and replaces both DLLs in an installed 0.3.2 folder, next to its own folder `FederationWar/`. Thanks to Dottorpelli for building on this project.
- The 0.3.x releases do not change any more. The downloads of 0.3.3 and 0.3.4 stay on the releases page; 0.3.0 to 0.3.2 have no setup file there (`docs/archiv/setup-inhalt.md`).
- To build such a mod: pin this repository at a release tag, change `src/re/game/` and `src/d3d/game/`, build with the steps in `AGENTS.md` (`cmake`, Win32) and ship the two DLLs plus your own folder. Ship nothing of the game. The sources stay on `master` as reference and test oracle of the engine and may change at any time, so pin a tag.
- **The 0.4.0 setup over a modded folder** removes `stta-re.dll` and puts the game's own `D3D.dll` back, because both are in its manifest (`sttafix-backup/files.txt`). It never deletes a file that is not in the manifest, so `FederationWar/` and the saves stay.
