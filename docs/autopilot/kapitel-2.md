# Autopilot: chapter 2 (section 20)

Part of [docs/autopilot.md](../autopilot.md).

## 20. C2M1 as a route (RST-5644)

`tests/playthrough/08_c2m1.route` plays C2M1 "Black Ice" with a player's inputs only and ends in the overview before C2M2. Like C1M7 ([section 19](kapitel-1.md)) briefing and debriefing are written by hand, and the mission block between the two marker lines is **recorded** by `tools/record_c2m1.py`, about 21 minutes of game time.

```sh
uv run --no-project python -I tools/record_c2m1.py --exe build/Release/restta.exe --data <game folder>
```

The recording is tied to the seed, the window size and the platoon like the one of C1M7, not to the start tick. `--state <07_c1m7.plt>` enters at the section and records the same run in about 80 seconds. The committed route: `--near 22` (RST-6240, 2026-12-31, recorded on macOS; seven of eight values tried won). The usual ways to lose: a soldier stands behind a wall for good (RST-6220), or Bishop does not get inside.

Measured on 2026-12-24 (Windows, release build, headless), all routes from the program start: **seed 1 wins C2M1** (8 of the team and Bishop aboard), seeds 2 to 8 do not reach the mission (they lose in C1M4 or C1M7).

**The way that wins** (order of the walkthroughs):

- **Equipment:** `AutoSelect` gives the lieutenant the flame thrower and takes two medics. The route then hands out missile launchers and smart rifles in turn (RST-6191): `AutoSelect` alone leaves the launchers to whoever survived C1M7, and the tankers on the way out need rockets.
- **Cherry bombers:** they explode some seconds after they die. The squad shoots them from 22 to 55 m and falls back when one is closer.
- **Ammo dump 1 (377,494):** over the west ice bridge, shoot the bug hole, refill, a medic heals the lieutenant. The HUD offers Heal only when the medic is selected alone.
- **Solar generators:** by way of the node at (148.8,703.4) to (280,838). The lieutenant melts the three snow mounds with a click on each.
- **Middle door and main gate:** refill at ammo dump 1 first (RST-6191), click the middle door (`DoorPoint2`) to open it, send Bishop alone to (205.7,1065), hold at (230,1020) through the countdown until Bishop is back.
- **Way out:** through the east door to the south bridge B2, before the tanker there melts it (253 s after Bishop returns). Moves are given with formation 0 here: without a formation each soldier keeps their offset to the lieutenant, and a target off the nav mesh drives that soldier into a wall for good (RST-6220).
- **Retrieval:** the squad waits outside the zone at (332,128). The lieutenant stands at (312,129) and calls with `command_14`: the zone is ready only with the lieutenant within 40 m, measured in space (the ground just south of the zone lies 45 m lower), and nobody inside. After the boat is down everybody walks in.

The manned turrets at the gates are not used (not built in the engine, RST-6001).

## 21. C2M2 as a route (RST-5645)

`tests/playthrough/09_c2m2.route` plays C2M2 "Desert Swarm" with a player's inputs only and ends in the overview before C2M3. The mission block is recorded by `tools/record_c2m2.py`, about 42 minutes of game time:

```sh
uv run --no-project python -I tools/record_c2m2.py --exe build/Release/restta.exe --data <game folder> --near <metres>
```

`--near` is the distance at which the squad stops to shoot (the committed route: 20); try several when a recording is lost. `--state <08_c2m1.plt>` enters at the section and records the same run. Engineer and medic change places with the platoon that C2M1 leaves behind, so the recorder reads their types.

Measured on 2026-12-25 (Windows, release build, headless), all routes from the program start: **seed 1 wins C2M2**. Recorded again on 2026-12-30 (RST-6250) with the order of depots and holes below: the lieutenant and nine others board (RST-6191: the lieutenant and twelve others; since RST-6240 one soldier only, the best of 15 values tried, `--near 20`). Before that order, the rifles were empty at the last holes and only the lieutenant came home.

**The way that wins:**

- **Equipment:** by hand in the route: troopers alternate missile launcher and smart rifle, the lieutenant takes the command suit 2.
- **Lieutenant:** their death loses the mission and no objective needs them, so they wait alone and aggressive south of the landing zone (110,875). The whole team is stored as squad 1 (`key Alt+1`) and the lieutenant then leaves it for squad 2: a soldier is in one squad only, and a drag box would depend on where the dropship set the team down.
- **Derricks:** REP1, REP2 (with the bug hole at (566,811) on the way), REP4, REP5 (after the hole at (478,280)), ammo at the depot (480,479), REP3 from the north. The squad holds beside the node, the engineer alone walks onto it.
- **Bug holes:** hole by hole with ammo from the depots in between. Their stock is limited: (480,479) alone is empty before the last holes, so the squad fills up at (232,709) before the hole at (169,501). Two air strikes (Ctrl+A) take the far eastern hole (727,220) and one beside the brain bug (781,548). The last hole, (795,651), is taken from the south over (680,700) and (700,850), out of the way of the brain bug: from (800,450) it cost the whole squad.
- **Retrieval:** the lieutenant walks to (390,135), calls with `command_14` from within 40 m and boards with whoever is left.

**Engine fix on the way:** a knocked-down soldier without a weapon (engineer, medic) never got up again (`WeaponSystem::tick_unit`, test "game: a knocked down soldier without a weapon gets up again").
