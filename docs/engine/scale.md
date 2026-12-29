# How many units the engine can carry, and the core that carries more (RST-6520)

Status: **steps 1 to 3 of the decision are built** ([Steps](#steps)). The sections before them describe the engine as measured before. Mod tables, limits and Lua: [mod-tables.md](mod-tables.md).

## Decision

**Keep `Unit` and `UnitList`. Add one position index per tick, and ask the distance before the model. No ECS, no threads.**

With this, a tick of a fight with 1000 units falls from 124 ms to 21 ms, with the same state hash as today. The time was never in how units are stored. It was in loops that compare every unit with every unit.

| | today | with the decision |
|---|---|---|
| fight, units at a median under 33 ms | about 500 | about 1000, p95 under 33 ms too |
| 2000 units fighting | 486 ms | 54 ms |
| 5000 units fighting | 4323 ms | 195 ms: **not reachable** |

**Honest maximum: 1000 living units** on a desktop CPU of 2020 (one thread). Slower machines get fewer. 5000 would need another simulation (movement and sight computed for groups instead of units), which changes how the game plays; this document does not propose it.

## How it was measured

```
uv run --no-project python -I tools/simbench.py                                   all scenes and sizes
uv run --no-project python -I tools/simbench.py --draw --scenes fight --units 1000   plus the time of a drawn frame
```

`restta_simbench` runs mission C1M2 without a window, seed 1, 60 ticks warm-up and up to 300 measured ticks (fewer where the time budget ends a run; the column `ticks` says it). Units are placed 2 m apart on the widest open area and cannot die. **idle:** bugs only. **march:** soldiers only, walking back and forth. **fight:** one soldier in five, the rest warrior bugs. Release build, 32 bit, AMD Ryzen 9 5950X. Other work ran on the machine: repeated runs differed by up to about 15 %. A tick has 33.3 ms.

## Today

Milliseconds per tick: median / 95th percentile / slowest.

| units | idle | march | fight |
|---|---|---|---|
| 100 | 1.3 / 1.8 / 2.9 | 2.2 / 2.8 / 7.3 | 2.8 / 4.4 / 15 |
| 500 | 10 / 14 / 19 | 17 / 28 / 51 | 30 / 44 / 82 |
| 1000 | 33 / 46 / 55 | 58 / 70 / 96 | 124 / 188 / 249 |
| 2000 | 123 / 166 / 192 | 259 / 343 / 472 | 486 / 576 / 678 |
| 5000 | 753 / 1081 / 1197 | 4337 / 4796 / 4846 | 4323 / 4759 / 4845 |

Time per system in the fight (ms per tick, without what a system's callees count themselves):

| units | sight check | separation | target search | movement | weapons | script | effects | bug AI | paths |
|---|---|---|---|---|---|---|---|---|---|
| 100 | 1.7 | 0.3 | 0.1 | 0.3 | 0.1 | 0.2 | 0.1 | 0.0 | 0.0 |
| 500 | 21 | 4.7 | 1.4 | 2.0 | 0.6 | 0.7 | 0.6 | 0.2 | 0.3 |
| 1000 | 86 | 21 | 6.8 | 4.9 | 1.5 | 1.6 | 1.4 | 0.5 | 0.3 |
| 2000 | 308 | 76 | 26 | 9.5 | 2.7 | 2.6 | 2.1 | 0.9 | 0.3 |
| 5000 | 3200 | 533 | 502 | 32 | 15 | 8.1 | 5.2 | 2.9 | 0.2 |

Projectiles, bug holes, special abilities and HUD stay under 1.5 ms at every size. Animation and events have no row of their own: the simulation only sets animation states, poses are computed when drawing, and events are handled inside the systems above. Lua: no mod was loaded, `script` is the mission's own script.

Memory is not a limit: a `Unit` is 464 bytes and the process grew by at most 12 MB while running 5000 units.

### The three causes

1. **Sight check, 70 % at 1000 units.** Every check walked all units and fetched each one's model mesh (building its path string first) before looking at the distance.
2. **Separation, 17 %.** Every moving body against every other, and again for the waiting place and the way home.
3. **Target search, 6 % at 1000, 12 % at 5000.** Every shooter and every thinking bug against all units.

## Drawing (separate pipeline, only its limits)

Fight scene, hidden window, camera over the middle of the area, one frame in ten ticks (measured before RST-6985, with the camera of [that time](#geometry-on-several-threads-rst-6985)):

| units | ms per frame | draw calls | polygons |
|---|---|---|---|
| 100 | 12 | 524 | 8 500 |
| 500 | 29 | 1 563 | 41 000 |
| 1000 | 72 | 2 732 | 81 000 |
| 2000 | 113 | 3 604 | 128 000 |

After the decision, **drawing is the next limit**: at 1000 units a frame costs more than three simulation ticks. Animation and texture upload were not timed apart. This belongs to the rendering work, not to the core.

## Candidates

Prototypes on the local branch `karte/6520-prototypes`, never merged (patch attached to the card), switched with the environment variable `RESTTA_PROTO`, measured with the same benchmark. Fight scene, median ms per tick. The fight decides: it is the slowest scene.

| candidate | 500 | 1000 | 2000 | 5000 | state hash | verdict |
|---|---|---|---|---|---|---|
| today | 30 | 124 | 486 | 4323 | reference | |
| distance before the model, nothing else | 13 | 40 | 146 | 831 | same | **take, first** |
| 2: positions in a dense array, scanned whole | 13 | 35 | 97 | 401 | same | part of 1 |
| 1: uniform grid (8 m cells) over that array | 13 | 33 | 82 | 280 | same | **take** |
| 1b: bugs without a target think once a second | 14 | 34 | 89 | 287 | differs | drop: no gain |
| 3: EnTT 4.0.0 (MIT) view over position and id | 15 | 43 | 110 | 468 | same | drop |
| 4: grid plus 4 threads for sight checks | 16 | 39 | 108 | 309 | differs | drop |
| 4: 8 threads | 15 | 35 | 84 | 279 | differs | drop |
| 4: 16 threads | 13 | 32 | 84 | 254 | differs | drop |
| **grid, side filter, wide bodies beside the grid** | **8.8** | **21** | **54** | **195** | **same** | **the decision** |

"Same" means: identical state hash after 300 ticks wherever both runs reached 300 ticks (13 of 13 such cells across idle, march and fight for the last row).

**Why no ECS.** An ECS makes iteration over components fast. The slow loops are slow because of what they compare, not how they iterate: a plain array did as well or better than EnTT in every cell. The prototype fills EnTT as a mirror, so it shows the best case for reading and hides the price of the real change, which is rewriting every user of `Unit`. There is nothing left to win that would pay for that.

**Why no threads.** The weapons act one after another and see what the one before did (turning towards a target changes the next sight check). Answering sight checks ahead in parallel changes results once, stays the same for 4, 8 and 16 threads, but gains nothing up to 2000 units, because most answers are never asked for. Doing it properly means splitting every system into a read and a write half, and the ready-made C++20 tools for it (`std::barrier`, `std::jthread`) are not a given on Windows XP and older Apple toolchains (not checked here). Revisit only if 1000 units are not enough.

**Traps the prototypes found**, each a rule for the real change:

- One body with a radius of 20 m made every neighbour query 40 m wide (380 candidates of 1000). Wide bodies go into a short list beside the grid. This alone took separation from 13 ms to 2 ms.
- Without a side filter the march scene gets slower with a grid: a soldier's target search collects all the other soldiers first.
- Tightening both margins (sight 8 to 4 m, movement 3 to 1 m) changed the hash at 1000 units. Margins must come from data (model bounds, longest step of a tick) and be checked with the hash, not guessed.

## After the decision

| units | idle | march | fight |
|---|---|---|---|
| 100 | 0.8 / 1.5 / 9.4 | 1.9 / 3.8 / 13 | 1.5 / 1.9 / 6.2 |
| 500 | 4.4 / 5.9 / 11 | 9.1 / 11 / 15 | 8.8 / 14 / 23 |
| 1000 | 9.7 / 13 / 31 | 20 / 33 / 56 | 21 / 32 / 50 |
| 2000 | 22 / 26 / 43 | 45 / 64 / 108 | 54 / 77 / 100 |
| 5000 | 61 / 77 / 94 | 255 / 306 / 699 | 195 / 235 / 269 |

## Steps

Each step is playable, can be pushed alone and keeps the state hash. Proof for each: `tools/simbench.py` (hash and time), `tools/simtests.py`, the autopilot.

| step | what | files | gain at 1000 fighting | risk |
|---|---|---|---|---|
| 1 | sight check: test the distance to the line against the model's bound before fetching the mesh; keep the mesh pointer per model | `game/weapons.cpp`, `game/units/hit_volume.*` | 124 → 40 ms | a bound that is too small changes hits of sight |
| 2 | `UnitIndex`: positions, radius and side in a grid, built at the start of a system's tick; target search of soldiers and bugs and the sight candidates use it | new `game/units/unit_index.h`, `weapons.cpp`, `ai/bug_ai.cpp` | part of 40 → 21 ms | units spawned during a tick must be added, or they are invisible to searches until the next one |
| 3 | movement: neighbours from the same index, wide bodies beside it | `mission/move.h`, `move.cpp`, `move_contact.cpp` | part of 40 → 21 ms, separation 13 → 2 ms | the margin must cover how far a body moves after the index was built |

About 250 changed lines in 8 files. No new dependency, no save change, no change of unit ids (the index stores them and returns candidates in id order, which is the order the loops use today), plain C++ for 32-bit Windows including XP, Linux and macOS. Without a mod the campaign plays as before.

Step 1 is built (RST-6670): same nine state hashes as before at 100, 500 and 1000 units; fight with 1000 units 66 → 31 to 35 ms median per tick, sight check 46 → 10 ms (same machine, before and after in one session; the tables above are the older measurement).

Step 2 is built (RST-6671, `game/units/unit_index.h`): same twelve state hashes (idle, march, fight at 100 to 2000). Target search with 2000 units marching 24 to 8 ms per tick, at 1000 units 5.7 to 2.5 ms; fight unchanged within the noise of a busy machine. The index lives for the units' turns of one system (weapons, bug AI); outside of it (turrets) sight checks walk the whole list.

Step 3 is built (RST-6672): the neighbour loops of movement ([move_contact.cpp](../../engine/mission/move_contact.cpp)) take their candidates from a `UnitIndex` built at the start of the tick. The search box grows by the longest way a body has moved since then. Same state hash in all 15 cells (idle, march, fight at 100 to 5000; the 5000 cells compared after 100 ticks, `--ticks 100`, because the old code runs into the time budget). Fight with 1000 units, run alternately with the build before it: median 27 to 37 ms before and 16 to 17 ms after, p95 37 to 134 ms before and 20 to 33 ms after, separation 13 to 22 ms before and 2 ms after.

All cells after step 3, milliseconds per tick (median / 95th percentile / slowest), on the same CPU, with other builds loading it fully:

| units | idle | march | fight |
|---|---|---|---|
| 100 | 1.0 / 2.0 / 29 | 1.1 / 1.6 / 1.9 | 1.4 / 1.9 / 5.3 |
| 500 | 5.6 / 9.9 / 27 | 5.2 / 7.8 / 8.2 | 7.7 / 10 / 11 |
| 1000 | 12 / 20 / 101 | 11 / 16 / 20 | 17 / 29 / 52 |
| 2000 | 16 / 23 / 30 | 29 / 41 / 46 | 59 / 92 / 158 |
| 5000 | 47 / 65 / 91 | 129 / 184 / 375 | 356 / 620 / 832 |

## Swarms of 800 bugs

Nest rules of mods (RST-6531, [modding.md](../modding.md#swarms)) raise the bugs of a mission up to 800; the nests wait while 1000 units live. Measured after step 3 on the CPU above (milliseconds, median / 95th percentile / slowest):

| run | tick | frame with drawing |
|---|---|---|
| `tools/simbench.py --draw --scenes idle --units 800`: 800 bugs alone | 5.8 / 8.0 / 8.9 | 21 |
| `tools/simbench.py --draw --scenes fight --units 1000`: 800 bugs, 200 soldiers | 24 / 29 / 80 | 54 |
| C3M4 with [`examples/swarm`](../examples/swarm), 800 bugs from the nests, ticks 3000 to 4500 headless | 7.4 on average | not measured |

The tick fits into 33 ms. The frame of the fight does too since the geometry runs on several threads (below).

### Where the frame of the fight goes (RST-6958)

`tools/simbench.py --draw --scenes fight --units 1000`, 79 000 triangles, temporary zones around the drawing calls (milliseconds per frame, three runs at the same load, tick 19 ms):

| part of the frame | before | after |
|---|---|---|
| units and effects: geometry on the CPU, one thread | 29.5 | 30 |
| handing the batches to OpenGL | 3 | 2 |
| waiting for the card and its driver | 11.5 | 5 |
| terrain and world | 0.2 | 0.2 |
| **frame** | **44** | **37** |

* **Draw calls:** 2804 per frame, about 2250 of them one triangle each (the sorted pass of translucent polygons, far to near, as the original draws them). Neighbours in that order with the same texture now go out in one call (`render::join_fans`): 922 calls, the order of the triangles is unchanged, the pictures of the 31 drawn frames are byte-identical.
* **Geometry:** a sampling profile shows no single hot spot. Each triangle is lit, transformed, clipped, projected and queued on its own (`render/mesh_draw.cpp`, `gl_renderer.cpp`, `draw_queue.cpp`), plus the animation pose per unit.
* **Without effect, therefore not in the code:** link-time optimisation, lighting a face only when a corner needs it, one transform per vertex and node, remembering the last texture of the queue.
* The goal of 33 ms was not reached by this: 36 to 40 ms after, 38 to 58 ms before, both following the load (the 54 ms above belong to a loaded run). What was left was the CPU geometry on one thread.

### Geometry on several threads (RST-6985)

The units are drawn in runs of 16 over the cores (at most 8, `core/parallel.h`): pose, light, transform, clipping and projection go into a buffer per run (`Renderer::prepare_polygon`), then the game thread queues the buffers in the order of the units. The draw queue, OpenGL and the simulation stay on the game thread.

| `-Draw -Scenes fight -Units 1000`, ms per frame | one thread | all threads |
|---|---|---|
| view of the bench today, 57 700 triangles | 25 to 31 | 12 to 19 |
| view of the bench until RST-6985, 79 400 triangles | 34 to 49 | 19 to 22 |

* The frames are byte-identical to those of one thread (31 frames, `--dump`), the sim hash is the same, and one thread costs what it cost before (six alternating pairs).
* By thread count, one run each: 1: 46, 2: 34, 4: 27, 8: 23 ms (a loaded run). What does not scale is queueing and drawing on the game thread.
* The helper threads are started once per frame. No cost showed with 40 and 100 units.
* **The bench camera was wrong until then:** it moved the pose of the mission over the units, but C1M2 is still in its intro flight at that time, with the eye below the target: the picture looked up from under the ground and saw all 1000 units. It now sets the view of the game from furthest out.
* Effects, shots and map objects still run on the game thread.

## What this means for the dependent cards

| card | effect |
|---|---|
| RST-6525, platoon size | **does not wait.** 64 soldiers are far inside what the core does today. |
| RST-6530, bug AI values | **after step 2**: it edits the same target search. Wider detection and "attackers per target" become cheap with the index. |
| RST-6531, swarms up to 800 bugs | **waits for steps 1 to 3.** About 870 living units cost over 100 ms per tick today and about 20 ms after them. A mission cap of 1000 living units (bug holes wait) belongs to this card. |

Not covered by the measurement: Lua mods under load, saves of very large missions, network play (does not exist), machines slower than the one named, and missions other than C1M2 (indoor levels with more walls make sight checks dearer).
