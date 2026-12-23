# Tactical map in the mission (RST-5854)

Code: `engine/ui/ingame/tactical_map.*` (map), `engine/ui/ingame/map_marks.*` (script marks and clock), wired in `ui/ingame/hud.cpp` and `app/mission_systems.cpp`. Addresses are of the Nvidia build; names are in `re-stta-ghidra`.

## From the original

| What | Value | Where |
|---|---|---|
| Classes | small map `0xc6`, big map `0xc7` | `entry_c6_message_4f7c90`, `entry_c7_message_4f5a10` |
| Layouts | `hud/small_tactmap.b2d` (frames `tacmap_off`, `tacmap_on`), `hud/big_tactmap.b2d` (`big_map`, `map_boundary`, `pointers`) | string references of both classes |
| Picture | `Interface/FrontEndTacMaps.b2d`, frame `tacmap_<level>` (name case differs between frames); C2M7 switches to `_b` | |
| Views | clock only, big, small; the map key (F10, `TacMapCycle`) goes clock, big, small, clock | messages `0xb13` to `0xb2c` |
| Scale | 1 picture pixel = 5 m, picture centred on the terrain grid: `u = (256 - (points_x - 1)) / 2 + x / 5`, `v = (256 + (points_y - 1)) / 2 - y / 5` | checked against all 25 maps, see Tests |
| Small map | 160x120 window at control `p1`, follows the camera target, drag to pan | |
| Big map | 1.25 screen pixels per picture pixel, 11 from the right edge, 15 from the top | |
| Boundary | three corners and four bars; top bar ends `screen width - 168` (`0x55c928` 208 minus `0x55c4c4` 40), right bar starts at y = 51 | `draw` `0x4f6c80` |
| Dots of the small map | colour by point type | table `0x587080` |
| Radar ping of a mark | phase 0.25 to 2.0 s, size `floor(phase * 4) / 4` | object `+0x530` |
| Camera | `camera.ppm` cone at the camera target, turned by the view direction, drawn over the dots | screenshot of the original |
| Marks of the scripts | type, colour and visibility per level | calls of `list_entry_add_4f9b40`; table `kRows` in `map_marks.cpp` |
| Sniper scope | hides both maps | `command_buttons_update_4a98f0` case 8, `send_b14_via_5b7f00_4f5980`, `send_b14_via_5b7efc_4f7870` |

Neither map moves the camera on a click. A click on the big map orders the selection to that point (move, or attack if Attack is pending).

## Not in the original

- **T** cycles the map as well. The internal menu takes F10 (its default key) before the game sees it; T is free in the original bindings.

## Assumptions

- Shown units: every living, not hidden trooper, structure and bug; bug holes once seen stay on the small map. No line-of-sight rule was found.
- C3M3 mark 4 sits on node `SDoor`.
- Clock colour and blinking are one setting per level.
- The talking head stays above the map (the original has no hide message from it).

## Open

- Waypoint placing on the big map is not built.
- The mouse cursor does not change over the map.
- Marks are not saved; the engine only saves between missions.

## Tests

`restta_tests "tactical map"` (game data for the last two):

- geometry, marks and clock on invented data; HUD tests `ui: ingame HUD tactical map ...` for keys, buttons, click orders and drawn positions at 640x480 and scaled;
- all 25 pictures match the terrain colours at the computed pixels, and do not when mirrored;
- 13 terrain nodes (retrieval zone, door) lie within 13 pixels of the objective icons drawn into the briefing frames.
