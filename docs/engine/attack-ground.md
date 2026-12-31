# The attack order onto the ground in the original (RST-7997)

Read in `StarshipTroopers.exe` of the Nvidia build (base `0x400000`), handler by handler, not played. Entries marked **guess** are not proven. In 1.0 and 1.1 only two spots were compared: the sender of `0x265` and the test of the two commands in front of it are the same there.

## Short answer

- The normal attack command (COM3, key A) cannot be ordered onto empty ground. The click is accepted, the command ends, nobody gets an order.
- The ground can be attacked with two other commands: **Artillery** (key F or the middle mouse button) and **Micro Rocket** (key Y). Only these two show the cursor `attackground` (shape 30).
- Artillery is one shot per soldier at the clicked point, with the weapon in hand: grenade launcher, missile launcher, nuke launcher, and also a flamer in the same selection.

## 1. Which input

| Input | Click on empty ground | Place |
|---|---|---|
| no command | move (`0x266`), never an attack | `rect_click_apply_47f4d0` `0x47f4d0` |
| Attack: COM3, command 5 | cursor `attack_cant`; no order (exception below) | `mode_select_47e220` `0x47e220`, `command_buttons_update_4a98f0` `0x4a98f0` |
| Micro Rocket: Y, command `0x1f` | message `0x265` with the point and flag 1 | `0x4a98f0` |
| Artillery: F or middle button, command `0x20` | message `0x265` with the point and flag 4 | `0x4a98f0` |

All three commands share one path. The click stores the point (`0x47f4d0`, state `0xb`), then `0x4a98f0` looks for the nearest unit within 5 m of it. The search compares side masks (`nearest_by_mask_4ad190` `0x4ad190`), **guess:** so it finds enemies only.

- Living unit found: a normal attack on this unit (`0x264`, for Micro Rocket `0x27c`). So command 5 does attack when the click lands on the ground close to an enemy.
- Nothing found, or a rock, wreck, drum or fungus (`is_33_36_or_39_3b_4a5730` `0x4a5730`): commands `0x1f` and `0x20` send `0x265`. Command 5 is skipped by the test at `0x4aaaab`.

The Artillery button is offered when a selected soldier's active weapon has ContextSensitiveValue 1 in `units/st_db_attr.txt`. These are the types 160, 161 (grenade), 170, 171 (missile) and 172, 173 (nuke). If none of them has ammunition, the button only sends `0x283` with `0x10000000` (`0x4a98f0`).

The big tactical map takes clicks for move, jump, airstrike and waypoints, not for these commands (`big_tactmap_message_4f5a10` `0x4f5a10`).

One other sender exists: the script of C1M2 puts the nuke launcher into a soldier's hand and sends `0x265` with flag `0x14` (`c1m2_message_4b1a30` `0x4b1a30`). Flag `0x10` marks a forced shot, see below.

## 2. What the soldiers do

**Taking the order.** The unit classes pass `0x265` on to `unit_message_427ad0` (`0x427ad0`); the plain trooper first releases his current target (`0x413930`). The order is dropped for a unit in one of the states that take no orders.

- Flag 1 (Micro Rocket): only suits of the types 98 to 101 that carry the rockets, see [micro-rockets.md](micro-rockets.md).
- Otherwise `dispatch_248_entries_42b3f0` (`0x42b3f0`) checks the weapon in hand: flamer (158, 159), grenade, missile or nuke launcher, and it must have ammunition. A soldier with a rifle in hand gets no order and goes on with what he was doing. The other weapon is not drawn for this order.

The order is number 2 in the order list and replaces the current one.

**Carrying it out** (`unit_command_update_424f70` `0x424f70`, case 2). The target is the point, 1 m above the clicked ground.

| Situation | What happens | Place |
|---|---|---|
| farther than RANGE of the weapon (3D) | walk towards the point | `range_flag_update_4235f0` `0x4235f0` |
| in range | turn to the point, ask the weapon to fire (`0x23c`) | `move_to_point_step_424940` `0x424940` |
| no line of sight | walk on towards the point | answer bit 8 |
| closer than the minimum range | stop and face the point, no shot, the order stays; how the soldier then moves was not followed (state 4) | answer bit 2, `move_dir_set_424bf0` `0x424bf0` |
| weapon still reloading | wait, the order stays | answer bit `0x40` |

While walking he fires at enemies only with a weapon that fires by itself. Grenade, missile and nuke launchers do not (`first_entry_type_in_set_42cfa0` `0x42cfa0`), a flamer does (`dispatch_by_mode64_429e90` `0x429e90`).

| Weapon | RANGE | Minimum range | Place of the minimum |
|---|---|---|---|
| Flamer 158, 159 | 20, 30 m | 1.5 m | `0x45f7a0` |
| Grenade 160, 161 | 80 m | 10 m | `0x4601e0` |
| Missile 170, 171 | 150 m | 30 m | `0x46c360` |
| Nuke 172, 173 | 150 m | 50 m | `0x46c360` |

RANGE comes from `units/st_db_attr.txt`.

## 3. Where the shot goes, what ends the order

- The projectile gets the point itself, no target unit and no search for one.
- Grenade (`0x453ec0`, message `0x23c`): an arc that comes down on the point; flight time = distance / SPD.
- Missile (`0x456ad0`) and nuke (`0x4577f0`): steer to the point and explode within 2 m of it, or earlier on terrain or an object in the way.
- The flamer burns towards the point (`0x45f7a0`).
- **One shot per order.** After the shot flag 2 is set in the unit (`+0x28`) and the next tick removes the order. It also ends when the weapon is empty and there is no other one to change to (`0x424940`), or when a new order replaces it. There is no "fire until stopped".
- Forced shot (flag `0x10`, script only): message `0x23d` instead of `0x23c`. The missile and nuke launcher then ignore range, minimum range, reload time and line of sight. Out of range the order ends without a shot (`0x424f70`, `0x46c360`).

**Guess:** the grenade launcher ignores the angle to the point (`0x4601e0` clears that bit), so its first shot can leave before the soldier has finished turning. In that case the order is not marked as done and a second shot could follow after the reload. This was read in the code, not observed.

## 4. Clicks while the attack mode is on

- **Left click on empty ground:** see 1. It ends the mode in every case. There is no fallback to a move; only the next click moves.
- **Left click on an own unit:** ends the mode, no order (`0x47f4d0`, state 2 without an enemy under the pointer).
- **Right click:** no order, and the mode stays on. The right button only turns the camera (`input_state_select_47e910` `0x47e910`, `input_flags_dispatch_47ec40` `0x47ec40`).
- **Esc** cancels the mode ("Cancel command", `st_user_input_47ca70` `0x47ca70`, `state_reset_47ca20` `0x47ca20`).

## In the engine (RST-7998)

Code: `engine/game/weapons_artillery.cpp` (order, shot, offer of the button), `engine/game/ground_target.{h,cpp}` (enemy beside the point), `engine/mission/move_orders.cpp` (walk into range), `engine/mission/commands.h` (attack button), `engine/ui/ingame/gestures.cpp` (middle button). Tests: `engine/tests/game/test_weapons_artillery.cpp`, `engine/tests/mission/test_move_attack.cpp`, script `tools/restta-scripts/gefecht-boden.txt`. Debug and scripts: `order artillery TARGET|X,Y`, in a route `artillery X,Y`.

- **Artillery** is `OrderKind::Artillery` with a point. The soldier walks until the point 1 m above the ground is nearer than the root of RANGE² - 1, fires once and is free again. Without a line of sight he walks on, closer than the minimum range or while the weapon reloads he stands and waits.
- Beside an enemy (5 m) Artillery is a normal attack on him. Scenery there leaves it at the point.
- **The attack command onto bare ground gives no order.** Nothing is built for it, because the original has none. Within 5 m of an enemy it attacks him.
- Who takes the order onto a point: grenade, missile and nuke launcher and flamers, each with ammunition. The attack beside an enemy goes to the launchers only (flag 4, `0x42b3f0`; flag 8 for points, `0x428b66`).
- A launcher put away after a hit counts as the one in hand and is drawn again (`0x42b3f0`, `0x4259d7`).

**Different from the original:**

- With the launcher empty the order ends. The original first goes on to the next weapon with ammunition.
- A flamer burns for one tick and does not halt before it.
- The soldier turns at once, as for every other shot in the engine.
- The second shot of a grenade launcher that fires before it has finished turning (a guess above) is not built.
- With all launchers of the selection empty the button is locked. The original answers a click there with a voice line.
- The forced shot (flag `0x10`) of the script of C1M2 is not part of the order.
