# Micro rockets of the Marauder suits (RST-6002)

Code: `engine/game/micro_rockets.{h,cpp}` (rules and flight), `micro_rockets_draw.{h,cpp}` (trail), wiring in `engine/app/mission_systems_tech.cpp` (`make_rockets`). Tests: `engine/tests/game/test_micro_rockets.cpp`. Debug: `order microrockets TARGET|X,Y` (like Y and a click), `salvos` (rockets in flight, exploded, salvos left).

## Original (Nvidia build), read in the handlers

| What | Value | Place |
|---|---|---|
| Who | Marauder suits of the types 98 to 101; types 102 and 103 carry the weapon but are not offered the command | `slot_flags_collect_4acf70` `0x4acf70`, `suit_marauder_message_410cf0` `0x410cf0` |
| Supply | row 197: NumClips 2, NumHarnessClips 2; one salvo takes one pack (ammo 12) | `mode_value_42e260` `0x42e260`, `entry_consume_dispatch_113_42e050` `0x42e050` |
| Refill | ammo dump, a pass of its own for the four types; price of a pack is ContextSensitiveValue of row 12 (2000) | `unit_refill_in_range_46d0d0` `0x46d0d0` |
| HUD | yellow number on the button: the most packs a selected unit holds | `hud_draw_cb_4a90f0` `0x4a90f0` |
| Click | on a unit: `0x27c` with the unit; on the ground: the nearest unit within 5 m (scenery such as rocks does not count), else `0x265` with the point | `command_buttons_update_4a98f0` `0x4a98f0` |
| Order | an attack with flag `0x200`: walk to within the RANGE of row 170 (150 m), turn, one salvo, order done; no line of sight test, no other fire | `unit_command_update_424f70` `0x424f70` |
| Salvo | 10 rockets from two launchers (98, 99, locators "rR" and "rL"), 6 from one (100, 101, locator "r") | `turn_to_target_send_23b_424590` `0x424590`, `id_in_set_41f960`, `id_in_set_41f9b0` |
| Flight | cubic Bezier curve per rocket to the target point; 70 m/s of the straight distance (`0x55c604`); the last step jumps to 1.05 | `microrocket_message_454b10` `0x454b10` |
| Control points | first: 1 to 20 % of the way; second: 20 to 99 % of the way plus an offset of up to 3.3 m sideways and 6.6 m, scaled by -0.6 to -1.39 (so it bends downwards) | `spawn_effect_1313_4554e0` `0x4554e0` |
| Hit | a ray from the last to the new position: terrain or map object explodes that rocket there, the others explode together at the target | `ray_blocked_to_point_4559b0` `0x4559b0` |
| Damage | once per rocket, row 197 (ARM -10, HP -12, RANGE 10) on every unit with type flag `0x400000`, own troops too. The distance handed to the damage function is its square root | `grid_cb_send_235_repeat_455860` `0x455860`, `inflict_damage_4a5280` `0x4a5280` |
| Sound | launch `0x2e3`; explosions `0x2e4` to `0x2e6` | `0x454b10` |

## Engine

- `OrderKind::MicroRockets` walks the soldier to within 150 m (`MovementSystem`), holds the weapon (`WeaponSystem`) and fires in `MicroRocketSystem`.
- Damage goes through `ProjectileSystem::apply_damage` with row 197, so weapon mods and armour count as for other hits.
- The ammo dump refills through `WeaponSystem::set_extra_supply`, together with the mines.

**Launch points:** the rest positions of the locators in the animation models, `rR` and `rL` of `tmar1manims.pdo` 3.04 m up, `r` of `tmar2manims.pdo` 2.47 m up (read from the model data).

**Different from the original:** the launch points do not move with the animation, the soldier turns at once, the trail is a fading strip instead of particle effect `0x1313`, the explosion is the blast picture of the projectiles.

**Assumed:** units in the flight path do not set a rocket off (the original tests against its world tree, which is taken to hold the map only). With no pack left the button is locked and has no number, as for the mines; the original answers a click there with a voice line.
