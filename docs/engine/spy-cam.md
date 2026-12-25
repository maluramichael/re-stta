# Spy cam of the scout suit (RST-6014)

Code: `engine/game/spycam.{h,cpp}` (rules), `engine/ui/ingame/spycam_view.{h,cpp}` (picture), `engine/app/mission_systems_spycam.cpp` (wiring). Test: `engine/tests/game/test_spycam.cpp`.

"spy cam" (key E) sends a flying camera out of a scout suit. The player looks through it and flies it; the soldier stays where he is.

## Read in the original (Nvidia build)

| What | Value | Where |
|---|---|---|
| Offer | types 104 to 107 (scout suits of level 0 and 1; 108 and 109 get bit 5 instead) | `slot_flags_collect_4acf70` |
| Button | selects only that unit, message `0x256` (toggles), input state `+0x50` = 0x10, command `+0x68` = 0x1e | `command_buttons_update_4a98f0` `0x4a98f0`, case 14 |
| Camera | object of type 202, class `0xf5`, 10 m above the soldier, heading of the body | `suit_scout_message_41b920`, `scout_cam_message_41e420` `0x41e420` |
| Speed, battery | SPD 50 and HP 150 of type 202 (`units/st_db_attr.txt`) | entity `+0x90` and `+0x84` |
| Drain per second, button held / not | suit types 104, 105: 7.5 / 1; 106, 107: 15 / 2; 108, 109: 30 / 4 | `scout_cam_message_41e420`, message 1 |
| Keys | left button flies forward, right button back, left wins; the mouse turns with 0.002 rad per count | `state_input_messages_47dfe0`, `0x55c3d8` |
| End | Space or Esc, empty battery, death or knockdown of the soldier | `st_user_input_47ca70`, `0x41e420`, `0x41b920` |
| Wall | a ray along the way (also flattened) stops the step | `ray_or_ground_check_41ebe0` |
| Area | map minus the border of the level (record `+0xa0`: 100 m, C3M1 1 m, C3M7 0), ceiling 100 m (C3M1: 40 m), 5 m above the ground | `clamp_to_bounds_ground_41ed80` |
| View | vertical field of view 89 degrees, the HUD of the game is off (the engine keeps the compass, as in the sniper scope), no cursor | `scout_cam_message_41e420`, message 1 |
| Picture | battery bar (red to green), two rings for heading and pitch, corner brackets, cross, "Snooper" and four lines | `snooper_hud_draw_41eed0` |
| Sound | effect `0x19e` as a loop at the camera | `scout_cam_message_41e420` |

The original has no limit on uses: every camera starts with a full battery.

## Deviations

- The pitch stops at 89 degrees; the original turns the camera over.
- The camera flies per logic tick, the original per frame.
- **Assumption:** the arms of the cross are 0.05 of the screen height long.
- The original loads a grenade model for the camera object. Nobody else sees it, so the engine draws none.
- The border of the map is kept in `spy_cam_border` by level name, not in the level table.

## Autopilot

- `order spycam` (again: take it back).
- Debug command `spycam` (state), `spycam fly forward|back|stop [TICKS]`, `spycam turn DX,DY [TICKS]`.
- Route verbs: `spycam` (key E), `fly forward|back|stop [TICKS]`, `pan DX,DY [TICKS]`.
