# Mod tables, limits and Lua outside missions (concept, RST-6520)

Status: **proposal**; of the tables `tables/combat.ini` (RST-6529) `tables/research.ini` (RST-6524), `ranks.ini` and `medals.ini` (RST-6522), `tables/equipment.ini` (RST-6523) and `tables/limits.ini` for the platoon size (RST-6839) exist, see [docs/modding.md](../modding.md). `equipment.ini` as built differs from the proposal below: `[slots]` opens up to four weapon and four device places, `[limits]` and `limit` cap the pieces in the strike team; `slot = weapon`, `leader_only`, `requires`, `squad_radius` and `@line<n>` names are not built. It fixes the formats and rules for the cards of epic RST-6519 (6521 to 6526, 6529 to 6531). The interface that exists today is [docs/modding.md](../modding.md); everything below only adds to it, the Lua API stays version 1. Without a mod the campaign behaves and saves as today. The unit limits behind the bounds are measured in [scale.md](scale.md).

## Format

One INI file per topic under `tables/`, read like `mod.ini` (sections, `key = value`, UTF-8). Reasons: the engine already reads INI, a person can write it by hand, and a key is the natural unit for merging and for conflicts.

| File | Sections | Card |
|---|---|---|
| `tables/ranks.ini` | `[rank.<n>]` | 6522 |
| `tables/medals.ini` | `[medal.<id>]` | 6522 |
| `tables/equipment.ini` | `[device.<id>]` | 6523 |
| `tables/research.ini` | `[research.<id>]` | 6524 |
| `tables/bugs.ini` | `[bug.<unit type number>]`, implemented, see [modding.md](../modding/data.md#bug-values) | 6530 |
| `tables/limits.ini` | `[limits]`, `[mission.<folder>]` | 6525, 6531 |

Rules that hold for all five:

- **Key by key.** A mod writes only what it changes. A missing key keeps the value below it (base game or a mod lower in `load_order.txt`).
- **Ids** are lower case `a-z0-9_`. The base game's entries have fixed ids, so a mod can override them. A mod's new entry is stored in the save as `<mod folder>:<id>`, so two mods never share an entry by accident and a save keeps the entry while its mod is switched off (6521).
- **Conflict:** two active mods set the same file, section and key. The top line of `load_order.txt` wins. It is reported exactly like today's conflicts: one line in `restta.log` and on the launcher's Mods tab, `tables/ranks.ini [rank.9] xp: <winner> over <loser>`.
- **Errors:** an unknown key, an unknown id in a reference or a value outside its bounds rejects **that key**, with file, line and reason in `restta.log` and the launcher. A broken file never stops the game.
- Texts are not in the tables: `name` and `text` hold plain strings, or `@line<n>` for a line of the mod's `text/<lang>.txt`.

### ranks.ini

```ini
[rank.9]                 ; 0..8 are the base ranks, higher numbers extend the list without gaps
name = Major
icon = textures/rank_major.ppm
xp = 24000               ; strictly increasing
per_platoon = 1          ; soldiers of this rank allowed in a platoon
acc = 10                 ; percent: str acc range hp spd psi arm
armour_points = 18       ; flat
```

`[level.<n>]` with `xp` (n 1 to 50) sets the threshold of a Grade the same way.

Bounds: at most 32 ranks, `xp` up to 2,000,000,000, percent -90 to 500.

### medals.ini

```ini
[medal.reaper]
name = Arachnid Reaper
icon = textures/medal_reaper.ppm
needs = kills 500        ; up to 4 of: kills, sorties, wins, xp, theatre_wins; all must hold
hp = 15
acc = 10
```

The eight base awards have the ids `award1` to `award8` and only accept bonus keys: how the original awards them stays as it is. At most 64 medals.

### equipment.ini

```ini
[device.comm]
name = Command link
icon = textures/dev_comm.ppm
slot = tech              ; weapon or tech: which of the four places it takes
ranks = 4-8              ; who may carry it
leader_only = 1
requires = comm_research ; research id, optional
range = 10               ; passive effect in percent, same keys as ranks
squad_radius = 15        ; 0 (default) only the carrier, else soldiers of the squad within that many metres
```

A mod device is **passive**: it changes stats, it has no own action. Active behaviour is Lua on a base weapon or device. At most 32 devices; the four places per soldier stay (the save format and the screens have four).

### research.ini

```ini
[research.comm_research]
name = Command link
cost = 3                 ; upgrade points, the game's own currency (save key UP=)
requires = base_11       ; comma separated, no cycles
unlocks = type:195       ; type:<unit type number> or device:<id> (own mod, or <mod folder>:<id>)
191.HP = -12             ; attribute cells in force in missions once researched
```

The 14 base upgrades have the ids `base_<n>` with their cost and unlock as compiled today. At most 64 entries. As built: [docs/modding.md](../modding/data.md#research). Bought entries of mods are stored as the mod's platoon value `research.<id>`.

### limits.ini

Platoon size and level limits are built (RST-6839), see [docs/modding.md](../modding.md#platoon-size): `[limits]` with `platoon`, `strike_team`, `specialists`, `squads` and `[mission.<folder>]` with `troopers`, `specialists`. Parser `engine/mods/mod_limits.cpp`, rules `engine/game/platoon_rules.h`, slots `engine/game_data/platoon_layout.h`: each added slot keeps its role whatever a mod asks for (57 fourth specialist, 58..84 troopers, 85..123 reserve). Landing, HUD and the screens between missions are built too (RST-6840 to 6842).

The bug nests of a mission are built (RST-6531), see [docs/modding.md](../modding.md#swarms): `[mission.<folder>]` or `[mission.*]` with `bugs_total`, `nest_passive`, `nest_alert`, `nest_total`, `passive_seconds`, `alert_seconds`, `wake_radius`. Rules `engine/game/swarm_rules.h`, applied in `engine/mission/bughole_create.cpp`.

## Which limits become run-time values

| Value | Today | Where | Upper bound with mods | Why this bound |
|---|---|---|---|---|
| platoon slots | 57 | `platoon_file.h` `kPlatoonUnitSlots`, 9 files | 96 | screen lists, save size |
| strike team | 21 | defined four times (debriefing, mission units, campaign screen, C1M5) | 48 | drop ship walk out, HUD |
| squad groups | 3 | `hud_table.h` | 4 | HUD space |
| reserve | 36 | `debriefing.h` | platoon minus 21, at least 36 | follows the platoon |
| unit types on a soldier | 4 places | `soldier.h` | 4, not raised | save format and screens |
| children of a bug hole | 40 | `bugholes.h` | 120 | |
| bugs of a mission | per level table | `bugholes` | 800 | tick budget, see scale.md |
| living units | unlimited | | 1000 (soft: holes wait) | tick budget, see scale.md |

Order for every limit: one named constant in one header first, then read from the merged limits, then the screens. A save written with a raised limit and loaded without the mod keeps the extra soldiers aside and writes them back (6521); it never drops them.

**Fixed, not moddable:** tick rate (30), weapon slots per type, the 214 unit types of the attribute table (cells stay moddable), everything compiled that no card asks for (mission XP, recruit rules, weapon class rules).

## Conflicts in the launcher

Nothing new to learn: the same list on the Mods tab as for files, texts and cells, with the table key as the "what". Added: a mod with a rejected key gets the warning sign it gets today for a skipped mod, with the first reason in the tooltip.

## Lua outside missions

Today one Lua machine per mod lives for one mission. Added:

- A second kind of machine, **one per mod and session** (from the start of the front end to quit), for the menu and campaign events: `on_campaign_loaded`, `on_screen_open(name)`, `on_screen_close(name)`, `on_menu_tick(name)` (to draw), `on_soldier_shown(slot)`, `on_debriefing(outcome, level, lost, kills)`. It reads campaign data and draws panels, pictures, buttons, tooltips and the soldier model. Built in RST-6526, names in [modding.md](../modding.md).
- The mission machine stays as it is. The two share nothing but the mod save data (6521): mission results reach the menu through the save.
- Same sandbox, same limits (2 million instructions per call, 48 MB). A menu call that runs longer than 2 ms twice in a row is reported once in `restta.log`.
- Campaign state changes only through named functions that check the tables' bounds (for example `campaign.award(soldier, "reaper")`), never by writing fields.

## Replay, record, sweep, autopilot

| Run | Mods |
|---|---|
| `--sweep`, `-showcase`, `--record`, `--replay` | none unless `--mods DIR` is given (as today) |
| `--script`, `-autopilot-*`, `--mission` | load `mods/` next to the exe (as today) |
| a recording made with `--mods` | the recording stores folder, version and table hash of each mod; a replay with another set stops with the difference |

Menu machines do not run in unattended runs. Changing the two last points is part of the card that needs it (6521).

## Example mod folder (on paper)

A mod with a longer career, one new device and a bigger platoon:

```
mods/federation-career/
  mod.ini                  [mod] name, version, min_engine = 0.5, script = main.lua, api = 1
  main.lua                 menu panel: career record of the shown soldier
  tables/
    ranks.ini              [rank.0..14]: XP ladder, percent bonuses, per_platoon caps
    medals.ini             [medal.reaper], [medal.veteran]: needs + bonus
    equipment.ini          [device.comm]
    research.ini           [research.comm_research]
    limits.ini             [limits] platoon = 64, strike_team = 36, squads = 4
  textures/                rank, medal and device icons
  text/eng.txt             names
```

What the engine does with it: reads the five tables over the base values, lists any overlap with other mods, offers the research on the upgrade screen, shows the device in the loadout once researched, opens a fourth squad, and writes the new ranks, medals and the extra soldiers into the mod's part of the save. Without the mod, the same save loads with nine ranks and 57 soldiers, and switching it on again restores the rest.

Not covered by tables or Lua, and therefore not promised to Federation War: new formation templates beyond what 6525 builds for four squads, destructible objects the level does not define, renderer and HUD scale changes (the engine has its own settings for those).
