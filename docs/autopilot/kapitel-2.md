# Autopilot: chapter 2 (section 20)

Part of [docs/autopilot.md](../autopilot.md).

## 20. C2M1 as a route (RST-5644)

`tests/playthrough/08_c2m1.route` plays C2M1 "Black Ice" with a player's inputs only and ends in the overview before C2M2. Like C1M7 ([section 19](kapitel-1.md)) briefing and debriefing are written by hand, and the mission block between the two marker lines is **recorded** by `tools/record_c2m1.py`, about 21 minutes of game time.

```sh
uv run --no-project python -I tools/record_c2m1.py --exe build/Release/restta.exe --data <game folder>
```

The recording is tied to the start tick and the window size like the one of C1M7. `--state <07_c1m7.plt>` enters at the section to try things, such a run is not written.

Measured on 2026-12-24 (Windows, release build, headless), all routes from the program start: **seed 1 wins C2M1** (8 of the team and Bishop aboard), seeds 2 to 8 do not reach the mission (they lose in C1M4 or C1M7).

**The way that wins** (order of the walkthroughs):

- **Equipment:** `AutoSelect`. It gives the lieutenant the flame thrower, five soldiers a missile launcher and takes two medics.
- **Cherry bombers:** they explode some seconds after they die. The squad shoots them from 22 to 55 m and falls back when one is closer.
- **Ammo dump 1 (377,494):** over the west ice bridge, shoot the bug hole, refill, a medic heals the lieutenant. The HUD offers Heal only when the medic is selected alone.
- **Solar generators:** by way of the node at (148.8,703.4) to (280,838). The lieutenant melts the three snow mounds with a click on each.
- **Middle door and main gate:** click the middle door (`DoorPoint2`) to open it, send Bishop alone to (205.7,1065), hold at (230,1020) through the countdown until Bishop is back.
- **Way out:** through the east door to the south bridge B2, before the tanker there melts it (253 s after Bishop returns). Moves are given with formation 0 here: without a formation each soldier keeps their offset to the lieutenant, and a target off the nav mesh drives that soldier into a wall for good (RST-6220).
- **Retrieval:** the squad waits outside the zone at (332,128). The lieutenant stands at (312,129) and calls with `command_14`: the zone is ready only with the lieutenant within 40 m, measured in space (the ground just south of the zone lies 45 m lower), and nobody inside. After the boat is down everybody walks in.

The manned turrets at the gates are not used (not built in the engine, RST-6001).
