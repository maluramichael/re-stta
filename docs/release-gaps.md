# What the engine still lacks

State of the engine `restta` against the list of game features in `progress/features.txt`, in the words of a player. It
feeds the release notes (RST-5473). `tools/engine_progress.py --check` fails when this list and the open features
differ: every open feature has one entry (`- **<name as in features.txt>**`, several names may share one item), and
an entry whose feature is done has to go. Counts and the curve are in [engine-progress.md](engine-progress.md).

## How a mission counts as winnable

A mission counts when the autopilot has won it with a player's inputs only: clicks, drags and keys from the main menu
through briefing, equipment, mission and debriefing, the fixed seed as the only help, no `gap` line in its route
(`tests/playthrough`, [autopilot.md](autopilot.md)). `uv run --no-project python -I tools/autopilot.py --record` writes
the missions of a full run to `progress/engine-wins.json` (mission, seed, commit, route file). A route with a help
(for example a target search the player has no button for) does not count, even when the mission was won. The tests
(`restta_tests`) show that every mission loads and that its script reaches the victory, they cannot show that a
player can win it.

## Missions

Won in the autopilot run with seed 1: C1M2, C1M3, C1M4, C1M5, C1M6, C1M7, C2M1 and C2M2. All other missions are open, none is known
to be unwinnable.

- **C2M3 winnable**: no route. The mission script runs to the victory in a test, nobody has played it through with
  the mouse. Card RST-6280.
- **C2M4 winnable**: same, no route. Card RST-6281.
- **C2M5 winnable**, **C2M6 winnable**, **C2M7 winnable**: same, no route. Card RST-5646.
- **C3M1 winnable**, **C3M2 winnable**, **C3M3 winnable**: same, no route. Card RST-5647.
- **C3M4 winnable**, **C3M5 winnable**, **C3M6 winnable**, **C3M7 winnable**: same, no route. Card RST-5648.
- **ENDGAME winnable (the original has no mission script)**: the final level with the end sequence, the list of names
  and the closing text. It can only be reached after C3M7, and no run gets there yet, so it was never started by
  winning the campaign. Its script and sequence are covered by tests. Card RST-5648 (the full run).
- **C1M1A winnable**, **C1M1B winnable**, **C1M1C winnable**, **C1M1D winnable**: the four training missions. Training
  is optional and not part of the campaign. C1M1A is won by a developer script, no route wins any of them. Card
  RST-6188.

## Mission effects still missing

- `camera_yaw` (C1M1A, `0x4e2440`): The scripted camera change after SS1 and on training restarts has no engine reader.
- `event_icon` (C1M1A, `0x4e82f0`, `0x4948e0`): The world marker at SS1 has no engine renderer.
- `c1m1c_icon` (C1M1C, `0x4ea910`, `0x4948e0`, `0x494b10`): A world marker identifies an eliminated soldier until
  rescue. The engine tracks the rescue but does not draw the marker.
- `c1m2_ambient` (C1M2, Nvidia handler `0x4b1a30`, message 8, state 4): The original shows aircraft flybys, flares
  and aerial explosions. The engine sends the visual signals and plays the explosion sounds. The renderer does not
  consume those signals. Tracked by RST-7969.

## Units

- **Bounce of the power suits**: in the original the command, marauder and scout suits jump to a clicked point, up to
  250 m or 150 m (depends on the suit model) with a full store that refills in 6 or 12 seconds. The button exists here
  and only writes a log line. How the original does it: `docs/engine/oberflaeche/verhalten.md`, section on the stores
  (RST-7937). No card: whether it gets built is not decided.

## Front end and video

- **Intro movies**: the three intro films (publisher logo, studio logo, the Starship Troopers trailer) do not play,
  the game starts in the main menu. They are Indeo 5 films, see the next entry. No card: decided against it, see
  decision 13.26 in `docs/engine/architektur/entscheidungen.md`.
- **Indeo 5 picture decoding**: the picture decoder was removed, because its number tables are public only in a
  library under the LGPL (decision 13.26). The sound of the films and their timing are done, the picture is not. No
  card: a decoder written from the format alone would be needed.

## Platforms

- **Windows XP to 11**: Windows 11, Linux and macOS are proven with a window that reaches a mission. Windows XP is
  only checked on paper (the programs load under XP SP3 in `tools/xp_check.py`), nobody has run the game on an XP
  machine. Card RST-3948.
