# Effects of the fight (RST-5859)

Hit flashes, gun smoke, explosions, smoke waves, bug blood and its splats, the end of a bug hole with its black smoke and the camera shake. Addresses: `StarshipTroopers.exe` (Nvidia build, base `0x400000`). Code: `engine/game/effects/`, tests `engine/tests/game/test_effects.cpp`.

The engine system is display only: it reads shot pictures and events, has its own random numbers and writes nothing back. A recorded fight gives the same `sim_hash` with and without it.

## Original

- **Sprite table:** `spritedefs_message_4fec30` (class `0x84`) builds 43 definitions at mission start: texture, first frame, step, size, limit, number of frames (`engine/game/effects/sprite_defs.h`).
- **Particles:** `list_d0_add_entry_538f00` adds entries to the list `+0xd0` of the world, `view_nodes_draw_539b50` draws camera facing quads (`quad_draw_539920`, the two sizes are half extents), `sprite_anim_step` `0x536900` advances the sheet. Flag `0x100000` draws additive.
- **Explosion manager** (class `0x82`, message `0x1c13`, `trigger_effects_spawn_490dc0`): one sprite out of the mask (AirExplode, airexplode2 to 6), size, speed, optionally a smoke wave.
- **Smoke wave:** `shockwave_spawn_490fd0`, model `Export/Pows/smokewave.pow`. `effect_grids_draw_491120` scales it by a counter that runs from 0 to 1.25 times the first value of the message (`0x55c384`) at 100 times the second per second (`0x55c318`), 0.4 m under the point (`0x55c34c`), grey from white to black, additive. Rocket: 15 and 0.25, so size 18.75 after 0.75 s.
- **Blood** (`inflict_damage_4a5280`): message `0x1c13` to the gib manager when source and target type share flag `0x2000`, `0x1c14` (hit puff) with `0x1000`. 0 to 3 drops with speeds 6, 6, 5, gravity 9.8, 2 s. The first one leaves a splat at one time in three; a splat fades after 1 s and goes after 3 s. Colour by the type of the bug.
- **Emitters** (class `0x81`, object `0x5b7ee4`, message `0x1c13`, `emitter_mgr_on_message_4fc750`): a template of 29 values becomes an emitter; `emitter_tick_4fcc00` adds particles at its rate (scaled by the detail setting 0.3, 0.6, 1), `particle_update_cb_4fd080` moves them. The destroyed bug hole starts one with flags `0x2f2`: sprite `6` at 25 per second, half size 1.5 ± 0.3, up at 9 ± 0.4 m/s within 0.1 π, life 1.5 s, colour fading with age, wind taking the speed at 1 per second, size times 0.8 per second, drawn with alpha. Nothing releases it: the smoke stays to the end of the mission.
- **Camera shake:** message `0x637` {point, strength, seconds, radius, 50}. After the time the strength drops by 1 per second (`0x47a670`). `0x47be70` adds, for each entry within the radius of the camera, `((0.5 - 1) * strength / radius * distance + strength) * 0.01` and applies it as a random offset of the two look angles.

## Spawn values

| What | Sprite, size, speed | Source |
|---|---|---|
| Light rifle hit | `0x17`, 1 | `0x462c80` |
| Smart rifle hit, smoke | `0x18`, 1; `8` every 0.25 s | `0x468f70` |
| Chain cannon hit, smoke | `0x16`, 1, speed 5; `8` every 0.3 s | `0x45dcf0` |
| Revolver, shotgun hit | `0x16`, 1 (speed 5 and 1) | `0x467470`, `0x468020` |
| Sniper hit | `0x1b`, 1 | `0x46a3d0` |
| Grenade launch, explosion | `0x0c`, 1; `0x22`, 2 | `0x453ec0` |
| Rocket explosion | `0x23`, 9, speed 0.8, smoke wave | `0x456ad0` |
| Destroyed bug hole | `10` (10), `0x21` (10 and 14), shake 0.7 for 1.2 s, radius 70 m, smoke emitter | `0x43b540` |

## Compared with footage

Checked against a longplay of the original: the white burst of a rocket followed by the widening ring of dust, the violet flash of the light rifle at the target, green drops of bug blood and the black smoke column over a destroyed bug hole all look as in the footage. No footage of a grenade explosion was found; its values are the original's.

Draw time of the whole picture in the fight of C1M2 (ticks 4000 to 4865, 1280x720, two runs each): 5.5 and 4.2 ms before, 3.6 and 4.4 ms with the effects. The difference is inside the noise of the machine.

## Assumptions and gaps

- The speeds of the sheets count frames of 1/30 s.
- Hits of projectiles without their own effect and the psychic hit use `0x16`; bombs, the cherrybomber and script explosions use `0x22` with their radius.
- The rocket trail is one smoke puff per tick; the original ties a trail emitter to the rocket (`0x1313`, `0x4a4b10`).
- Smoke emitter: the level's wind is taken as zero, the sprites do not spin (the original turns them at up to ±4 per second), and a loaded game does not bring the smoke of bug holes destroyed earlier back.
- Not built yet (follow-up card): the other users of the emitter (dust, sparks), flames and burning tankers, smoke trails of the air strike, debris and bug parts, the effects the mission scripts send, smoke wave of the air strike.
