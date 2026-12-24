# Flying bugs, tanker and brain bug (RST-5861)

Addresses are those of the `nvidia` build. Code: `engine/ai/hopper_flight.cpp` (flight model), `engine/ai/bug_flight.cpp` (hopper), `engine/ai/bug_ai.cpp` (tanker, brain). Tests: `engine/tests/ai/test_bug_flight.cpp`.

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
- Not built: the ten escort chariots (`dispatch_113_loop_441280`) and mind control (message 0x277). Follow-up cards.
