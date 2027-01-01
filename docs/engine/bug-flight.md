# Flying bugs, tanker and brain bug (RST-5861, RST-6177)

Addresses refer to `starshiptroopers.exe` from the `nvidia` build. Code: `engine/ai/hopper_flight.cpp` (flight model), `engine/ai/bug_flight.cpp` (hopper), `engine/ai/bug_ai.cpp` (tanker, brain), `engine/ai/bug_hive.cpp` (chariots, mind control). Tests: `engine/tests/ai/test_bug_flight.cpp`, `engine/tests/ai/test_bug_hive.cpp`.

## How the original decides

Every bug type has three rule lists of 0x20-byte entries: condition (`list_entry_condition_433260`), command (`command_dispatch_435240`), decay per second and priority. The highest priority command runs. List 0 always counts, plus the list of the current mode (`unit_tick_433970`). Condition 6 means "target found" (`target_find_43d090`, radius object+0x88).

## Hopper (type 19, class 0x91, `hopper_message_446f20`)

| Behaviour | Original |
|---|---|
| On foot it sees 15 m; a target runs `check_stop_or_chase_438a90`: above 40 % health (0x55c34c) it takes off, else it chases on foot | rule lists 0x446930 |
| Take-off: "launch" clip, at frame 39 the flying flag 0x400000 is set and the flight controller starts with 10 m/s | `anim_event_callback_446c90`, `entity_init_430d60` |
| In the air with a target: fly at it, 2 m above (0x55c358), search radius RANGE (80 m) | `pick_or_follow_436930`, `pick_target_435180` |
| Without one: 40 m above its hole (0x55c4c4), else climb to 60 m (0x55c550) and glide down on the fixed yaw 0.3 (forward of the original is (-sin, -cos)) | `mode_select_438990` |
| Swoop from more than 15 m height; one claw hit per pass (message 0x21b), the next one after it was 15 m away (0x55c4e4) | `state_blend_430450`, `dist_flags_update_4305a0` |
| At 40 % health or less it falls; ground contact ends the flight (message 0x360) | think 0x213, `bounce_step_42fe10` |
| Lift, thrust, drag, gravity 9.8, top speed 35, turn rates 1.2 rad/s with 4 rad/s²; the velocity turns with the body | `motion_accel_42fac0`, `ease_angles_430030`, `orientation_update_42f860`, `wander_angle_update_430b70` |
| Pull up over low ground and before slopes | `move_probe_rays_42f3a0` |

A pass ends far out: the flight has no turn-back order, a heading offset of up to 1.2 rad and, coasting, a velocity that lags the heading, so the next strike can take many seconds. The target is kept however far it gets (`dc_target_validate_43d6b0` has no range check in flight).

A netted hopper stays in the air inside its bubble and the drop ship takes it from there (seen in a gameplay video of C1M5 at about 11 minutes; the net code was not read for this).

Differences in the engine:

- The flight probes see the terrain only, not objects or walls, and a flyer does not bounce off steep faces: it lands.
- The cosmetic roll (`orientation_update_42f860`) is not ported.
- assumption: the launch clip takes 1.3 s and the thrust flag 4 ends 1 s after the take-off.
- assumption: in the air the sighting that keeps it hunting fades as rule list 2 does (priority 8, 0.5 per second, below -10).
- Movement leaves an airborne hopper alone; weapons only deliver the strike of a pass.

## Tanker (type 25, class 0x97, `entry_97_message_44dd00`)

- Its init sets the sight radius (+0x88) to RANGE of the type: **151 m**, not 15 m like other bugs.
- A target within weapon range gets the flame (`react_436800`, `classify_436780`); otherwise it walks towards the remembered target (action 5); without one it stops.
- Out of its hole it first plays "erupt" (action 6, effect 0x637, sound 0x25c). The engine gives it no orders and no fire for that long. Effect and sound are not built.
- Not built: the ±50° sweep of the flame over 1.25 s (`rotate_set_434880`).

## Brain bug (types 13 BRAIN and 14 HOLLAND, class 0x8c, `brain_message_440190`)

- Its normal rules pick a nearby target, follow a scripted path or stand and try mind control (`brain_rule_lists_init_43fe40`). They have no chase or wander rule.
- There is no flee rule in the brain's lists. assumption: "flight from danger" in the manual is scripted movement.
- The search radius at object `+0x88` starts at 30 m (`object_init_4410d0`). The ordinary candidate check uses type-table RANGE times the target's sight factor (`within_range_43d730`). These are separate from the mind-control rules below.
- On its first target it sends message 0x344 (wake) to every bughole whose id equals `brain_bughole_group` of its data file (`send_344_if_match_43e170`).
- `psi_level`: the init stores `rand() % 6` in +0x54 and adds 5 × level to the energy (+0x1fc). The attack subtracts the PSI column of its weapon, 0 for weapon 182 in `st_db_attr`, so the level has no visible effect (conclusion from the values).

## Chariots of the brain (type 16, class 0x8e, `chariot_message_443c90`)

A chariot has 30 HP, sight 15 m and no weapon: it never damages anyone.

| Behaviour | Original |
|---|---|
| A brain starts with ten chariots at its position; they patrol a zone of 20 m around it, which moves with it | `dispatch_113_loop_441280`, `patrol_zone_node_create_43eb90` (radius 20, ten members) |
| While fewer than ten are left, one per think of the brain comes out of the nearest open bug hole | `dispatch_113_337_441e60` |
| On a sighting it runs to the brain (radii + 3 m, 0x55c340), turns, "communicate", and the zone is alerted | rule lists `0x443890`, `follow_target_fc_438810` |
| Without a brain (the placed chariots of C1M6) it wanders and does not chase | same function, `target_pick_loop_437a00` |
| Every 10 s one of them walks to a random bug hole | `random_entry_dispatch_441450` |
| The brain and the bugs that serve it report every enemy they see; the brain remembers 25 for 15 s (0x55c4e4) | `send_362_to_targets_43e230`, `slots_expire_434a80` |

Command `0x1a` is a separate, visible exchange between units. When its communication flag is set, condition `0x11` selects the nearest eligible neighbour within 10 m horizontally, excluding the chariot itself and skipping the command if that neighbour was its last partner (`0x433260`, `nearest_entity_43d2b0`). The rule starts at priority 8 or 2 depending on the mode, decays by 1 per second, and yields to the priority-10 run to the brain in mode 1 (`0x443890`).

The chariot walks towards the moving neighbour, stops at their combined collision radii plus 2.5 m (`0x437af0`, `0x55c514`), turns to face it and plays `communicate` (`0x4441d7`, clip name at index 5 of `0x564bf4`). When the animation releases the command, it remembers the partner and drops the task. `0x43ea10` can then exchange target information with the neighbour through `0x315` if this was the initiating unit. The neighbour's shared handler offers its candidate in return and can schedule a reply (`0x431da0`, case `0x315`). The player can see the approach, stop and animation. The target information is internal.

## Attack of an alerted brain

1. Eligible enemy units join the nearest cluster whose running centre is less than 20 m away, or start a new one (`cluster_collect_441540`, `position_cluster_add_441660`). A sight factor below 0.2 (message `0x250`, cutoff at `0x55c32c`) excludes a unit. Each member adds `2 × (1 + 0.001 × MASS) × sight factor` to the cluster sum (`0x441660`, mass scale at `0x55c2f0`). The centre is the unweighted mean of member positions. `0x4417d0` multiplies each sum by `1 − 20 / distance from brain to centre` and chooses the greatest positive score. The player can see a different group get the swarm, while the scores remain internal.
2. A swarm node appears near the brain towards the best cluster; each think one bug of the nearest hole joins, at most six (`entries_update_441b90`, `nearest_entry_assign_441cc0`).
3. Only with all six places filled and gathered at the node does it move to the best cluster, and they go with it (`entry_update_441bd0`). A new swarm forms when all are dead.

`MASS` is the float at unit object `+0x9c`. The type number selects a row in the table loaded from `units/st_db_attr.txt` (`0x495990`). Column 19 is `MASS` at row `+0x5c`. At creation `0x497626` calls `0x497390` to copy the block from row `+0x0c` into object `+0x4c`, which puts `MASS` at `+0x9c`. The engine already uses this term through `game::units::presence_weight`.

## Target priorities and mind control (messages 0x21b and 0x277)

- The normal rule list (`0x43fe40`, list 1) gives a sighting and strike (`0x10`, condition 6) priority **6**, a scripted path (`0x29`, condition `0x18`) **−5**, and the unconditional stand and pick from reports (`0x0f`) **−10**. List 2 is empty. The strike loses 2.5 priority per second without a fresh sighting. Sightings refresh it to 6 (`0x433260`, `0x4391a0`, `0x439370`). `0x439320` selects the greatest active score at or above −10, with the later list entry winning ties.
- The shared list 0 also supplies commands with priorities 21 (`0x23`, explicit target `+0xe4`), 11 (`0x00` and `0x01`), 10 (`0x25`), and 0 (`0x1d`, retreat to a hole). See `0x43fe40` and `0x435240`. These are separate from the three normal rules.
- The strike (`0x436d80`, action `0x15` at `0x440985`) searches nearby enemy candidates with the range check in `0x43e5d0`. Of the candidates reporting up to two existing attackers via `0x229`, it prefers the fewest, then the closest (`0x435a30`, message reply in `0x427ad0`).
- The stand rule (`0x436d50`) can pick a reported MI trooper (types 122 and 123, excluding already possessed state `0x0f`) from the 25 slots at `+0x234`. `0x43e2e0` compares the raw behaviour field `+0x64` first. The ordinary modes rank Berserk > Aggressive > Normal > Stealth (`0x255` and the training checks at `0x4e88e0`). For a tie it prefers the first weapon in the trooper's list in the order `0xad > 0xac > 0xab > 0xaa > 0x9f > 0x9e`, then takes the first remaining slot. `0x43e590` puts that ID in `+0xdc` and requests mind-control action `0x16`.
- **A reported trooper can be possessed beyond the brain's own sight.** Neither the report selection nor action `0x16` at `0x440a56` checks range. The animation event at `0x440115` sends `0x21b(2)` for mind control. The handler at `0x440593` takes `+0xe4` if set, otherwise `+0xdc`. It resolves the ID and applies the PSI calculation without calling `0x43d6b0`. The player can see which trooper freezes and when. A fresh local strike can take priority over a reported victim, even when mind control is free.

- The brain holds one victim at a time (`+0x308`). For a resolved target, the `psyattack` event computes `x = PSI(brain) − 0.04 × sqrt(distance) − PSI(victim)` (`0x44066d`, scale `0x55c580`). If `x > 0`, it sends `0x277` for `ftol(x × 0.5)` seconds and plays sound `0x298` (`0x4406af`, duration scale `0x55c308`). Brain PSI 60 against trooper PSI 20 gives about 19 s at ordinary encounter distances.
- The victim plays `gotopossessed`, `possessed` and `outofpossessed` (soldier state `0x0f`, order `0x11`). He stands still, ignores orders and holds fire (`terran_trooper_message_413930`, `unit_command_update_424f70`, `unit_anim_state_update_4213a0`).
- It ends after its time, when the brain dies, or when a psychic uses control mind on him (`terran_psychic_message_418ed0`, `0x277(-1)`, free of charge).

## Death of the brain

When the brain enters its death animation (`0x440c76`), `0x441fe0` orders its chariots and swarm to the nearest open hole if one exists. On arrival they vanish into it (`follow_target_30_437e80`, message `0x114`). The same death routine sends `0x33f(1, 20)` at `0x44218d` even without an open hole. It walks the brain's side list from `0x123` and selects objects with a message handler, the Arachnid bit `0x20000` and none of `0x4088` at object `+0x18`. The C3M4 script also sends `0x33f(1, 30)` to its victorious consort (`0x4df2f0`, send at `0x4df33e`).

The common bug receiver (`0x432f43` in `0x431da0`) clears the current target, requests action 8 with standing as the next action, and starts the supplied timer in `+0x140`. The shared tick at `0x433bb6` suspends normal AI and stops movement until the timer sends `0x260(0, 0)`, which clears the hold. A direct `0x33f` with its first argument clear also releases it. The player can see affected bugs stop and play their action-8 animation. For example, a chariot plays `communicate` and uses sound `0x29c` for this message (`0x4441d7`), then its normal AI resumes after the pause. The 20 seconds apply to the AI pause, independent of the clip length.

## Differences and open points

- assumption: a bug is in its hole 3 m from it.
- The engine still lacks the timed Arachnid pause on brain death and the chariot's exchange with a nearby unit.
- The engine checks its own sight both when selecting a reported victim and when applying possession. It also tries free mind control before the strike (`engine/ai/bug_hive.cpp`). The original priorities and reach are described above.
- assumption: the brain thinks every 200 ms; an enemy within 20 m of it alerts its zone as a chariot report does.
- assumption: the swarm node stands 10 m from the brain.
- assumption: the engine needs to block a strike while `psyattack` plays.
