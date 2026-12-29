# Modding: combat values, bugs, research, careers, equipment

Part of [docs/modding.md](../modding.md).

### Combat values

Where a value lives decides how a mod changes it. **Cells** are rows of `units/st_db_attr.txt` and go into `tables/st_db_attr.csv`; the row number is the unit type of the weapon, the ammunition or the projectile (Smart Rifle 190, its clip 7, the mine 82, the mine layer 169).

| Value | Where a mod changes it |
|---|---|
| range of a weapon, blast radius of a projectile or mine | cell `RANGE` |
| damage to health and armour (bullets, grenades, rockets, mines) | cells `HP` and `ARM` of the weapon or projectile, negative numbers |
| damage of one kind against one kind of unit | `[damage.<source type>]` in `combat.ini`; the whole table is `units/ST_WeaponMods.txt` |
| rate of fire, accuracy of a soldier | cells `SPD` (shots per second) and `ACC` |
| ammunition: rounds per magazine, magazines carried | `AMMO` of the clip, `NumClips` and `NumHarnessClips` of the weapon |
| mines: per throw, seconds between throws, throw distance, magazines | `AMMO`, `SPD`, `RANGE` and `NumHarnessClips` of 169 |
| resupply: stock of an ammo dump, price of a magazine | cell `ContextSensitiveValue` of the dump and of the clip |
| air strikes and medevacs of a mission | `tables/support.csv` |
| everything in the next block | `tables/combat.ini` |

**Not moddable:** the aiming cone, fire rules per weapon class (beam, single shot, launcher, claw), which weapon may target what, the stealth and shadow sight factors, the pounce and charge of the bugs, the shield domes, the reach of nerve gas and nova bomb placement, the sniper scope and the turrets.

`tables/combat.ini` holds sections of `key = value`; `;` and `#` start a comment. Every key is optional, the value shown is the game's own.

```ini
[targeting]
retain_seconds = 0.4       ; a new target is kept this long before the nearest wins again
stealth_engage = 7.5       ; metres a soldier on the move fires from in stealth ...
aggressive_engage = 12     ; ... and in aggressive mode, where he also stops to fight
hit_chance_base = 40       ; a shot hits if rand 1..100 <= accuracy + this
in_range_margin = 2        ; he walks up to RANGE minus this

[weapon.170]               ; unit type of one weapon
min_range = 30             ; metres, closer it does not fire
accuracy = 100             ; fixed hit chance in place of the soldier's ACC

[damage.82]                ; unit type of what hits: the weapon for rifles and claws, else the projectile
13 = 1.5                   ; unit type of the target = factor, instead of the one of the damage table

[mines]
line_width = 15            ; metres the mines of one throw are spread over
scatter = 3                ; metres of random spread along the throw
trigger = 0.5              ; share of the mine's RANGE at which a unit sets it off

[abilities]
heal_per_second = 10
repair_per_second = 5
treat_range = 5
cloak_seconds = 30
cloak_recharge = 3         ; seconds of cloak won back per second
sense_range = 200
control_range = 150
shadow_range = 10
medevac_boat_seconds = 15
fallen_seconds = 30        ; how long a fallen soldier waits for the boat
nova_radius = 150

[resupply]
reach = 4.5                ; metres beyond the SIZE of the dump
```

Two mods that set the same section and key are a conflict: the upper mod wins and the launcher lists it. A key that is unknown or out of bounds is left out, with file, line and reason in `restta.log` and in the launcher.

### Bug values

`tables/bugs.ini` has one section per bug type, `[bug.<unit type number>]` (the number `unit.type` returns: 19 hopper, 23 royal warrior, 25 tanker ...). `;` and `#` start a comment. Every key is optional; without it the bug behaves as in the game.

| Key | Meaning | In the game | Bounds |
|---|---|---|---|
| `detection` | metres in which the type notices an enemy. A stealthed soldier still counts half | 15, the brain 30, the tanker its `RANGE` | 0 to 500 |
| `pursuit` | metres it follows a target it has, also one that shot it from outside its sight. Less than `detection` changes nothing for targets in sight | only an attacker is followed, 50 (royal warrior: its `RANGE`) | 0 to 500 |
| `attackers` | the type takes a target that fewer bugs than this are after; when all in sight are full it takes the nearest | no limit | 1 to 1000 |

```ini
[bug.23]           ; royal warrior
detection = 30     ; twice as far
pursuit = 100
attackers = 6
```

`attackers` counts the bugs of all types and is a preference for bugs that look for a target on the ground; a bug that was just shot, or whose group was, goes for the attacker anyway. Two mods that set the same section and key are a conflict: the upper mod wins and the launcher lists it.

### Research

The upgrade screen after a mission sells the game's 14 upgrades for upgrade points. `tables/research.ini` adds entries of your own and can change the price and the prerequisites of the game's. One section per entry, `;` and `#` start a comment:

```ini
[research.hollow_point]
name = Hollow point rounds   ; or @line<n>, a line of your text/<lang>.txt
cost = 10                    ; upgrade points, a new entry needs it
requires = base_11           ; comma separated, all of them have to be researched first
191.HP = -12                 ; cells of units/st_db_attr.txt, in force in missions once researched
191.ARM = -12

[research.gas_training]
name = Nerve gas training
cost = 15
unlocks = type:195           ; the equipment screen offers this type only once researched

[research.field_radio]
name = Field radio
cost = 8
unlocks = device:comm        ; a device of your equipment.ini, or <mod folder>:<id> of another mod
```

- **Ids** are 1 to 32 characters of `a-z0-9_`. The game's upgrades are `base_1` to `base_14` in the order of the screen; a section for one of them takes `name`, `cost`, `requires`, `unlocks` and cells, and the upgrade itself stays as it is. Your own entries are known as `<mod folder>:<id>`; in your own `requires` the folder may be left out.
- **Effects:** `<type>.<column>` is one cell of the attribute table with the column names of `tables/st_db_attr.csv`. It applies to what a mission creates from the table (weapons, ammunition, projectiles, bugs, structures), not to the own stats of the soldiers in your platoon. When an entry and one it requires set the same cell, the later one in the chain wins. `unlocks` takes `type:<unit type number>` of the game's weapons and devices and `device:<id>` of a [mod device](#equipment), comma separated; a type a level demands is offered anyway, and soldiers keep what they already carry. A device that no mod that is switched on defines is refused.
- **Screen:** the 14 rows of the original are the first page; the mods' entries follow on further pages, listed behind what they need. Turn pages with the pager below the rows, the mouse wheel or PageUp and PageDown. A gray row waits for another research: the tooltip names it.
- **Rules** are those of the game's upgrades: buy and give back on this screen, as long as nothing else that is researched needs the entry. At most 64 entries, the 14 included.
- **Save:** what is bought stays in the save game next to the mod's [saved data](#saved-data) (`store.platoon("research.<id>")` reads `true`). With the mod switched off it stays there and returns with the mod; the original game drops it when it saves.
- A reference to an unknown entry, a circle of prerequisites, an unknown key or a value out of bounds drops that key, with file, line and reason in `restta.log` and in the launcher. Two mods that change the same key of a `base_` entry are a conflict: the upper mod wins.

[`examples/research-tree`](../examples/research-tree) adds two Smart Rifle upgrades and a nerve gas research.

### Careers

`tables/ranks.ini` changes the nine ranks of the game and adds more, `tables/medals.ini` adds medals (0.5). Both merge key by key like `combat.ini`. A complete mod: [`examples/career`](../examples/career).

```ini
[rank.9]                 ; 0 to 8 are the ranks of the game, 9 to 31 are new
name = Major             ; UTF-8, or @line<n> for a line of text/<lang>.txt
short = Maj              ; the short name in the list of platoon setup
icon = textures/rank_major.ppm
xp = 24000               ; more than the rank below
per_platoon = 1          ; soldiers of this rank in a platoon, 0 to 96
acc = 10                 ; percent: str acc range hp spd psi arm, -90 to 500
armour_points = 18       ; flat

[medal.reaper]           ; in medals.ini; the id has a-z, 0-9 and _
name = Arachnid Reaper
icon = textures/medal_reaper.ppm
needs = kills 500        ; up to 4 of kills, sorties, wins, xp, theatre_wins, comma separated; all must hold
theatre = c1m2, c1m3     ; the levels that count for theatre_wins
hp = 15
```

- **Grades:** `[level.<n>]` with `xp`, n from 1 to 50, moves the XP at which a soldier reaches a Grade (equipment asks for Grades, and each new one gives 2 HP). The XP must grow from Grade to Grade. A rank without own `xp` follows its first Grade (ranks 1 to 8: Grades 7, 10, 15, 20, 27, 33, 39, 45).
- **XP of the game's ranks 0 to 8:** 0, 800, 1800, 3500, 6000, 9500, 12500, 15500, 47000. A new rank 9 therefore needs rank 8 to be lowered too.
- **New ranks** need `xp`, without gaps in the numbers. `per_platoon` is not limited if left out. The game allows **no** soldier of rank 7 and 8, so a longer ladder sets `per_platoon` for them.
- **Promotion** is in the debriefing as before: the highest rank the XP reaches that has a free place. The values of `units/st_promote.txt` are added up to rank 8, new ranks give their bonus only.
- **Bonuses** of the current rank (not the ones below) and of all medals add up and apply to the soldier's effective values, in the mission and on the platoon sheet. Suits and squad roles see a rank above 8 as 8.
- **Medals** go to surviving soldiers of the strike team after a won mission. `sorties` and `wins` are both the soldier's count of missions, the game counts only won ones. A medal without `needs` is only given by a script (`store.set_soldier(id, "medal.<id>", true)`, read the same way).
- The awards of the game are `[medal.award1]` to `[medal.award8]` (the order of `soldier.award`) and take bonus keys only.
- **Save game:** ranks 0 to 8 are stored as before. A higher rank and new medals are [saved data](#saved-data) of the soldier, so the save loads without the mod with nine ranks and the eight awards, and gets the rest back with it.
- At most 32 ranks and 64 medals. A picture is drawn in the size of the game's rank or medal icon; a medal without `icon` shows only its name in the debriefing.

### Equipment

`tables/equipment.ini` has the same format as `combat.ini`. Every key is optional.

```ini
[slots]
weapons = 3                ; weapon places of a soldier, 2 (the game's) to 4
devices = 4                ; device places of a soldier, 2 (the game's) to 4

[limits]
206 = 2                    ; unit type number = pieces the strike team may carry, 0..99

[device.comm]              ; a new device; id a-z, 0-9, _
name = Command link        ; default: the id; UTF-8, or @line<n> for a line of text/<lang>.txt
icon = textures/comm.ppm   ; required, the picture on the equipment screen and in the HUD
ranks = 4-8                ; who may carry it: one rank or a range, 0..8 (higher ranks of mods count as 8)
limit = 2                  ; pieces the strike team may carry
leader_only = 1            ; 1: only a squad leader, default 0
squad_radius = 15          ; metres, 0 to 100: the squad mates within get acc and range too, default 0
acc = 10                   ; effect on the carrier in percent, -90..500: str acc range hp spd psi arm
hp = 5
```

A new device is **passive**: it changes the stats of the soldier who carries it, as long as the mod is on. It has no button function; anything active is Lua on a device of the game. The percentages of several devices add up. At most 32 new devices over all mods.

- **Squads** are the strike team slots in sixes: 37 to 42, 43 to 48, 49 to 54, and with `squads = 4` ([platoon size](#platoon-size)) 59 to 64. The first of each (37, 43, 49, 59) is the squad leader. Slots 55 to 58, the specialists' places, are in no squad.
- **`leader_only`:** the equipment screen offers the device to a squad leader only. Moved to another slot, the soldier keeps it without effect.
- **`squad_radius`:** acc and range also reach the living soldiers of the carrier's squad within that many metres, in the mission and as long as they stay close. str, hp, spd, psi and arm are fixed when the soldier appears and stay with the carrier. A device a soldier gets twice, carried or shared, counts once.

The extra places show on the equipment screen between the two inventory groups and, in a mission, at the bottom of the unit panel once the soldier carries something there. AutoSelect fills only the game's own places; the launch check counts all of them.

The save keeps the four places of the original as before. A new device and the extra places go into the engine's own section of the `.plt` as `<mod folder>:<id>`, so a save keeps them while the mod is off and the hook rebuild ignores them.
