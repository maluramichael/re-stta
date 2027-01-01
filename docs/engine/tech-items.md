# Tech items and the nova bomb (RST-5860)

What a soldier carries in the two tech slots does its job in the mission. Addresses: `StarshipTroopers.exe` (Nvidia build, base `0x400000`). Code: `engine/game/tech.{h,cpp}`, `nova_bomb.{h,cpp}`, `tech_draw.{h,cpp}`, `MissionSystems::make_tech`. Tests: `engine/tests/game/test_tech.cpp`, `test_nova_bomb.cpp`.

## Original

At mission start the tech items (soldier `+0x90`, `+0x94`) get message `0x240`: each becomes an object in the unit's item list, with its class from the type catalog. The two HUD buttons next to the face (`tech_1`, `tech_2`, ids `0x2c`, `0x2d`, handler `0x4a73d0`) use them. A used slot (bits `0x80`, `0x100` of the soldier's `+0x44`) does nothing.

| Item (type) | Button | Effect |
|---|---|---|
| Combat booster 208, 209 | at once | `0x27a` to the soldier: health plus HP column (25, 50) percent of the maximum, capped (`0x413930`, `0x40b930`, `0x55c370`) |
| Nerve gas 195 | arms the pointer (mode 6), click on an open bug hole | soldier walks up to 15 m and throws; class `0xe3` (`0x463ba0`) |
| Nova bomb 196 | arms the pointer (mode `0x21`), click on the ground | soldier walks up to 2 m and lays it where he stands; class `0xe4` (`0x4642e0`) |
| Targeting system 204, 205, binoculars 206, 207 | nothing | no handler (class 0), no comparison with the type anywhere outside the equipment screen |

Pressing an armed button again cancels (`command_buttons_update_4a98f0`, cases 6 and `0x21`).

**Nerve gas.** The grenade (`Export/Pows/grenade.pow`) starts 2.1 m above the thrower (`0x55c35c`), flies distance / 15 s (`0x55c6d4`) under gravity 10. On landing the hole gets `0x343` and `0x34f` (closed without explosion, `cleanup_spawn_effects_43b540` with 0) and sound `0x2b9` plays. While the hole object exists, every unit within RANGE (5 m) of it runs through `fn_4a5280` each frame with the gas as source (`grid_in_range_4641f0`). The row 195 has ARM +30 and HP +30, where weapons are negative: a unit with armour loses as much health as it has armour, a unit without gains health. The engine uses the same damage path and so does the same.

**Nova bomb.** Model `Export/Pows/novabomb.pow`, 5000 ms fuse, message `0x1c13` asks the mission (C3M7 answers 1: the bomb stays and never goes off), blast within RANGE 150 with sound `0x2b6` and camera shake `0x637` (strength 1 for 3 s, radius 200 m). HP and ARM of row 196 are 0, so it does no damage; the mission script reacts to `0x930`.

**Refill.** The ammunition depot gives a used nerve gas canister back for its price of 300 (`unit_refill_in_range_46d0d0`). Nothing else refills.

## Engine

- The HUD shows the item symbol on `tech_1`/`tech_2` and removes it once used. The command is `CommandKind::Tech`; the gestures give the target with the next click. Route verb: `tech 1|2 [TARGET]` (the same two clicks).
- ABWEICHUNG: targeting system and binoculars add their ACC and RANGE of `st_db_attr.txt` to the soldier's values in the mission and on the value sheet of the equipment screen (`game::tech_bonus`). In the original they have no effect at all.
- ABWEICHUNG: the nova bomb leaves no 4 m obstacle in the navigation mesh.
- Assumption: a hole closed by gas counts for the mission like a destroyed one (`UnitKilled` with `b` = 1, no explosion), but not for the soldier's tally.
- Assumption: sprites of the nova blast and of the gas cloud (the original's particle effects are not implemented).
- The type catalog has no demolition charge and no sensor. Placed equipment is the nova bomb, the Combat Engineer mines and the nerve gas. The spy camera of the scout suit (class `0xf5`) is the only other thing a player sends out; see [spy-cam.md](spy-cam.md).
