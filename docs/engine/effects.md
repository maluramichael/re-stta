# Effects of the fight (RST-5859, RST-6137)

Hit flashes, gun smoke, explosions, smoke and shock waves, bug blood and its splats, flames and burning units, smoke trails, debris, the particle emitters, the end of a bug hole and the camera shake. Addresses: `StarshipTroopers.exe` (Nvidia build, base `0x400000`). Code: `engine/game/effects/`, tests `engine/tests/game/test_effects.cpp`.

The engine system is display only: it reads shot pictures, events and the burning ground, has its own random numbers and writes nothing back. A recorded fight gives the same `sim_hash` with and without it. The burning ground itself belongs to the simulation, see [Burning ground](#burning-ground-rst-6334).

## Original

- **Sprite table:** `spritedefs_message_4fec30` (class `0x84`) builds 43 definitions at mission start: texture, first frame, step, size, limit, number of frames (`engine/game/effects/sprite_defs.h`).
- **Particles:** `list_d0_add_entry_538f00` adds entries to the list `+0xd0` of the world, `view_nodes_draw_539b50` draws camera facing quads (`quad_draw_539920`, the two sizes are half extents), `sprite_anim_step` `0x536900` advances the sheet. Flag `0x100000` draws additive.
- **Explosion manager** (class `0x82`, message `0x1c13`, `trigger_effects_spawn_490dc0`): one sprite out of the mask (AirExplode, airexplode2 to 6), size, speed, optionally a smoke wave.
- **Smoke wave:** `shockwave_spawn_490fd0`, model `Export/Pows/smokewave.pow`. `effect_grids_draw_491120` scales it by a counter that runs from 0 to 1.25 times the first value of the message (`0x55c384`) at 100 times the second per second (`0x55c318`), 0.4 m under the point (`0x55c34c`), grey from white to black, additive. Rocket: 15 and 0.25, so size 18.75 after 0.75 s.
- **Blood** (`inflict_damage_4a5280`): message `0x1c13` to the gib manager when source and target type share flag `0x2000`, `0x1c14` (hit puff) with `0x1000`. 0 to 3 drops with speeds 6, 6, 5, gravity 9.8, 2 s. The first one leaves a splat at one time in three; a splat fades after 1 s and goes after 3 s. Colour by the type of the bug.
- **Emitters** (class `0x81`, object `0x5b7ee4`, message `0x1c13`, `emitter_mgr_on_message_4fc750`): a template of 29 values becomes an emitter; `emitter_tick_4fcc00` adds particles at its rate (scaled by the detail setting 0.3, 0.6, 1), `particle_update_cb_4fd080` moves them. The destroyed bug hole starts one with flags `0x2f2`: sprite `6` at 25 per second, half size 1.5 ± 0.3, up at 9 ± 0.4 m/s within 0.1 π, life 1.5 s, colour fading with age, wind taking the speed at 1 per second, size times 0.8 per second, drawn with alpha. Nothing releases it: the smoke stays to the end of the mission.
- **Explosion manager message:** flags (`0x1` stays in the list, `0x4` extra entries at random, `0x8` colour, `0x10` speed, `0x20` smoke wave, `0x40` shock wave), sprite mask, count, size, repeat interval, lifetime, spread, ring size (times 1.25), ring growth (times 100), position (`0x490dc0`, `0x4907e0`).
- **Smoke trails** (class `0xf2`, message `0x1313`, `0x4a4b10`): a ribbon with `sprites/effects/smoketrail01` to `04` that widens and fades with age.
- **Debris** (class 188, `0x472440`): speed is impulse by mass, gravity 9.8, bounce `(v / |v| + (0, 0, 2)) * |v| * 0.25`, rest at 2 m/s or less.
- **Wind:** the four values at `0x5b82a4` are only read, nothing writes them, so the level wind is always zero.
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
| Rocket explosion | `0x23`, 9, speed 0.8, smoke wave (15 times 1.25) | `0x456ad0` |
| Air strike bomb | one of `0x22`, `0x24`, `0x25`, `0x27`, size 7 to 14, a second one of 10 to 69 percent beside it, shock wave ring 25 at 50 per second, again after 0.5 s | `0x459ea0` |
| Rocket trail | width 0.1 to 0.75, 1 s, fades from half its life, alpha 220 | `0x456ad0` |
| Fighter trails (two) | width 0.075 to 0.4, 4 s, fade from two thirds; 0.325 and 0.65 m beside the fighter, 0.48 m up | `0x470c10` |
| Flame of a flamer or tanker | `0x0f` additive, one per firing tick, 12 m/s to where the flame of the simulation ends, half size 0.5 + d 0.05 (tanker 0.7 + d 0.2), colour divided by the whole metres | `0x48f550`, `0x48fc80` |
| Burning ground | `0x10` on every patch of the simulation, half size its radius | `0x4537c0` |
| Burning unit (weapon and victim share flag `0x800`) | fuel rises by frame time times the victim's `SIZE`, falls by 0.5 per second, rate 36 (fuel times 6 below 6) | `0x42eb90`, `0x42f2b0` |
| Closing bug hole | 7 rocks (`rock01` to `03`, scale 1.4) with force 7000 | `0x4722c0` |
| Dying tanker | exploding body, model of flying pieces, 5 chunks, 50 bursts of blood, see [The death of the tanker](#the-death-of-the-tanker-rst-6332) | `0x44dd00`, `0x44ef90` |
| Destroyed bug hole | `10` (10), `0x21` (10 and 14), shake 0.7 for 1.2 s, radius 70 m, smoke emitter | `0x43b540` |

## Mission scripts

Scripts reach the effects through `ScriptHost::show(ScriptVisual)`. It is not a game event: `sim_hash` counts the events, and an effect must not change it.

| Script | What | Source |
|---|---|---|
| C1M3 | camp fire smoke | `0x4b4910` |
| C1M7 | signal flares for 60 s, shake at the crash (1.5, 2 s, radius 250) | `0x4d29d0` |
| C2M1 | dust at 14 points when the countdown of the base passes 10 s | `0x4caaa0`, `0x4cf8b0` |
| C2M6 | shake at the rumble (1.0, 3 s, radius 500) | `0x4b9fe0` |
| Endgame | dust at 5 points | `0x4ed5b0` |

## Compared with footage

Checked against a longplay of the original: the white burst of a rocket followed by the widening ring of dust, the violet flash of the light rifle at the target, green drops of bug blood and the black smoke column over a destroyed bug hole all look as in the footage. No footage of a grenade explosion was found; its values are the original's.

Draw time of the whole picture in the fight of C1M2 (ticks 4000 to 4865, 1280x720, two runs each): 5.5 and 4.2 ms before, 3.6 and 4.4 ms with the effects. The difference is inside the noise of the machine.

In-game pictures against the engine before RST-6137 (C1M2, same seed): flame stream, burning bug, tanker flame, rocks of a falling bug hole, dying tanker and the shock wave rings of the air strike. For the tanker pictures a tanker was spawned with a temporary local change, since no mission starts with one. A longplay of the original's mission "Black Ice" shows tanker flames, a small flamer jet and a dying tanker. The flames match in colour and brightness (other level and camera, so sizes are not measured). The dying tanker is compared in its own section. No footage of an air strike was found, so it is not compared with the original.

## Burning ground (RST-6334)

**The original** (Nvidia build). Both flamers (types 158, 159) and the tanker (193) set the ground on fire, the gas of the cherrybomber (152) does not:

- **The flame** (`0x48f550`, one per firing tick) flies from the muzzle at 12 m/s for the RANGE of the weapon. That of a flamer leaves up to 3 degrees beside the aim (`0x45f7a0`), that of a tanker flies straight and starts 0 to 2 m ahead.
- **What stops it** (`0x4a5c00`): the ground, a map object or a unit. If the first thing in its way is its own target, the hit is dropped, but the ground behind was already ruled out by the shorter distance. Such a flame flies on over its whole range and leaves nothing.
- **The patch** (`0x48fc80`): one flame in five that was stopped leaves one where it ended, radius 1 to 3 m, for 10 s. Its middle lies one radius above that point.
- **The manager** (type 79, class `0xb3`, `0x4537c0`): one per weapon with ten slots, a patch too many is dropped. It outlives the shooter and goes after 60 s without fire.
- **Who is hit** (`0x453b10`, `0x453d50`, `0x453d90`): every tick, for every patch, each soldier and bug of either side with health left whose position is within the radius of the middle, in 3D. On level ground that is nobody but who stands on the very spot.
- **The damage is zero.** `0x453d90` hands `inflict_damage_4a5280` the distance, the amount comes from the row of the source. Row 79 of `units/st_db_attr.txt` has HP 0 and ARM 0. The message that creates the patch carries half of the HP and ARM of the weapon (`0x55c308`) and the manager stores them, but nothing reads them. It looks like a slip of the original.
- **What a hit still does:** flag `0x800` of the row sets bugs on fire (picture only, `0x42eb90`), message `0x219` alerts a bug and its group (`0x43db70`) and makes a soldier put a special weapon away.
- **Credit:** none. The source is the manager, and `0x453d90` does not send message `0x235`.

**The engine:** `game::BurningGround` (`engine/game/burning_ground.h`), owned by the weapon system, takes its random numbers from the mission and counts in `sim_hash`. The damage goes through `ProjectileSystem::apply_damage` with type 79 as the source: nobody loses health with the files of the game, a mod that gives the row an HP value makes the ground hurt. `EffectSystem` draws the patches.

**Assumptions:** an alerted bug goes for whoever lit the fire, as after any other hit. The third ray test of the original, against a grid of nodes (`0x489650`), has no counterpart. The damage of the flame itself still counts along the line to the target, not along its real way.

## The death of the tanker (RST-6332)

**The original** (Nvidia build). The class function `0x44dd00` calls `tanker_explode_44ef90` once in state 0xb and plays sound 0x25a:

- **Body:** the living model is freed. `tankerexplode.pow` takes its place, rotation and size (SIZE times 0.2, `0x55c32c`), plays its clip `die` once (5.93 s) and holds the last picture. The callback `0x44dca0` at the end of the clip sets the state to 12, dead.
- **Pieces:** `tankergibs.pow` at the same place in the colour of the ground plays `explode` once (2.27 s). The callback `0x44dcd0` then has the model freed.
- **Chunks:** five times `0x44f270` throws a `tankerchunk.pow` of 20 to 79 percent of twice the model from one of the points `g` of the body.
- **Blood:** ten bursts with every chunk, each 0 to 3 drops in any direction with 19 to 20 m/s (`0x42e540`, `0x42e970`). The first drop leaves a splat one time in three.
- **No flash:** `0x449d70` would add the sprite `0x1f` at a point `e`, but `tankerexplode.pdo` has only five `g` and one `w`.

**The engine:** `units::UnitDrawer` swaps the model of the dead unit (`BugAnimTable::model_dead`), `effects/effect_tanker.cpp` makes the rest. Only the picture changes: the hit volumes keep the living model. The chunks start at the position of the tanker, not at the points `g`, and the pieces have the light of the map without the colour of the ground.

**Compared with footage** ([14:45](https://www.youtube.com/watch?v=UuJrVXvkW0I&t=885s), mission "Black Ice"): the dark body that rears up and sinks, the orange pieces around it and their end about 2.3 s after the burst agree. The footage also has a white flash and a flat grey ring in the first half second. Assumption: they belong to the rocket that kills the tanker, since no call of `0x44ef90` makes them.

## Ground edge of the sprites (RST-6833, RST-6873)

**The original** ends large fire sprites (air strike, rocket) in a ruler straight line at the bottom:

- `view_nodes_draw_539b50` hands the particle to `quad_draw_539920` `0x539920`: four corners in view space, centre plus and minus the two half sizes, **all with the depth of the centre**.
- The explosion manager adds its sprites additive (flags `0x180888`, `0x490dc0`). The pass of `D3D.dll` for them tests the depth (`LESSEQUAL`), writes none and has `ZBIAS` 16 ([renderer/verhalten.md](renderer/verhalten.md) 3.5).
- The ground is drawn before, so it cuts the flat quad where the two meet. On level ground that is a straight horizontal line. A ridge in front cuts the same way.
- Footage of the original shows it: [21:13](https://www.youtube.com/watch?v=9sBTR0uEeWE&t=1273s) (C1M3, also a straight slanted side edge) and [36:24](https://www.youtube.com/watch?v=9sBTR0uEeWE&t=2184s) (C1M4, flat bottom on the grass).
- The side edge is partly in the art: some frames of `airexplode4.ppm` and `airexplode6.ppm` are lit up to their right border.
- Sizes and heights were checked again and agree: a bomb bursts 2 to 4 m above its impact with a half size of 7 to 14 (`0x45a5c1` to `0x45a691`, `engine/game/airstrike.cpp`), a bug hole 5 and 8 m above (`0x43b540`), a rocket at its impact point (`0x456ad0`).

**The engine fades the particles out towards the ground** (`engine/game/effects/effect_soft.cpp`), an extra over the original without a switch:

- Additive particles lose brightness, alpha blended ones opacity: 0 where the quad reaches the ground, full from 0.35 of its half height upwards.
- A picture with a corner below that height is drawn as 4 by 4 cells with one ground lookup per vertex, and the cells are cut at the ground, so the colour is 0 exactly on that line. Every other picture is one quad as before.
- Ground is `World::ground_height`: terrain or a map object above it.
- Not faded: splats, shock wave rings, debris, trails, tracers, lamps, mines, psychic glows. Edges against units, bug holes and other models stay, as does a ridge in front.

## Assumptions and gaps

- The speeds of the sheets count frames of 1/30 s.
- Hits of projectiles without their own effect and the psychic hit use `0x16`; the cherrybomber and script explosions use `0x22` with their radius.
- The two widths of a trail message are read as half widths.
- Flames: the second flamer type grows twice as fast in the original; the shot picture does not say which type fired, so every flamer uses the first.
- The flames the engine draws for a flamer start 0 to 2 m ahead of the muzzle, in the original only those of the tanker do (`0x48f550`, bit 4).
- Debris bounces as if the ground were level, and the pieces are drawn in one grey tone.
- The tanker is drawn with the factor 0.2 of the original, but its hit volume keeps the full SIZE (`BugAnimTable::hit_scale`): the smaller one changes the course of C1M6, so it needs a card of its own.
- The other bug classes have a factor on SIZE too when their model is loaded (for example plasma bug 0.1, hopper 1.2, rhino 0.525). The engine only has those of the brain bug and the tanker.
- The plasma bug bursts like the tanker (`0x4496f0`, `plasmaexplode.pow`, 15 pieces, `plasmaxpldngabdmn.pow`), which is not shown.
- A loaded game does not bring the smoke of bug holes destroyed earlier back.
- The fireballs of C2M6 and their shake are not built, nor the emitters of C2M4 and other scripts not listed above.
