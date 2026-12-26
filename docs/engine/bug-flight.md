# Flying bugs, tanker and brain bug (RST-5861, RST-6177)

Addresses are those of the `nvidia` build. Code: `engine/ai/hopper_flight.cpp` (flight model), `engine/ai/bug_flight.cpp` (hopper), `engine/ai/bug_ai.cpp` (tanker, brain), `engine/ai/bug_hive.cpp` (chariots, mind control). Tests: `engine/tests/ai/test_bug_flight.cpp`, `engine/tests/ai/test_bug_hive.cpp`.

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

- Its rule list has stand, follow a path and strike (`acquire_target_436d80`), no chase and no wandering. It moves only when a mission script sends it somewhere.
- There is no flee rule in the brain's lists. assumption: "flight from danger" in the manual is scripted movement.
- Sight 30 m (`object_init_4410d0`).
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

## Attack of an alerted brain

1. All enemy units are clustered within 20 m. A cluster weighs 2 per unit (times its sight factor and a mass term), times (1 - 20 / distance to the brain): nothing within 20 m counts (`cluster_collect_441540`, `entry_weights_4417d0`).
2. A swarm node appears near the brain towards the best cluster; each think one bug of the nearest hole joins, at most six (`entries_update_441b90`, `nearest_entry_assign_441cc0`).
3. Only with all six places filled and gathered at the node does it move to the best cluster, and they go with it (`entry_update_441bd0`). A new swarm forms when all are dead.

## Mind control (messages 0x21b and 0x277)

- The brain has one victim at a time (+0x308). It picks a mobile infantry trooper (types 122 and 123) it has heard of: the behaviour first, then the weapon 0xad > 0xac > 0xab > 0xaa > 0x9f > 0x9e (`select_group_member_43e2e0`).
- The hit goes to the brain's current target, which its target rules keep only within its sight of 30 m (`dc_target_validate_43d6b0`, `acquire_target_436d80`): a trooper a chariot reported from across the map is out of reach.
- It plays "psyattack"; at the clip's event x = PSI(brain) - 0.04 * sqrt(distance) - PSI(victim) (0x55c580). With x > 0 the victim is held for `ftol(x * 0.5)` seconds (0x55c308), sound 0x298 (`0x44061c`). Brain PSI 60 against trooper PSI 20 gives about 19 s.
- The victim plays "gotopossessed", "possessed", "outofpossessed" (soldier state 0xf, order 0x11). He stands, takes no order and does not fire; he is not turned against his own side (`terran_trooper_message_413930`, `unit_command_update_424f70`, `unit_anim_state_update_4213a0`).
- It ends after its time, when the brain dies, or when a psychic uses control mind on him (`terran_psychic_message_418ed0`, `0x277(-1)`, free of charge).

## Death of the brain

The chariots and the swarm walk to the nearest open hole and vanish in it (`send_23b_32c_to_targets_441fe0`, `follow_target_30_437e80`, message 0x114). Without an open hole they stay.

## Differences and open points

- assumption: a bug is in its hole 3 m from it.
- Not built: all arachnids get message 0x33f(1, 20) when a brain dies (flags 0x2028, state 8 for 20 s); its effect was not read completely.
- Not built: a chariot walking to a bug within 10 m to "communicate" with it (command 0x1a).
- Not built: the mass term of the cluster weight (engine units have no mass).
- assumption: the "stand" rule, which picks the victim (`state_set_1_then_group_436d50`), does not keep one beyond the brain's sight; the priorities of the brain's rules were not read.
- assumption: the brain thinks every 200 ms; an enemy within 20 m of it alerts its zone as a chariot report does.
- assumption: the swarm node stands 10 m from the brain.
- assumption: a free mind control goes before the strike (the original lets the strike's priority decay by 2.5 per second), and it does not strike while "psyattack" plays.
- assumption: soldier behaviour ranks Stealth < Normal < Aggressive < Berserk (struct +0x64).
