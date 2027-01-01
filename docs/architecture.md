# Architecture of the engine `restta`

`restta` is a new engine for Starship Troopers: Terran Ascendancy (PC, 2000), written in C++20 on OpenGL 2.1. It lives in
`engine/`, sits in the folder of an existing installation and plays the game with the files found there. It contains no
code from the original executable or DLLs and installs no hooks. The few tables that exist only in the executable are kept
as `constexpr` data with their source address. Startup can read the original PE header to name the edition in the log.
The hook based reference build in `src/` is a separate program and serves as evidence for behaviour and file formats.

This page is the overview. The binding details (shared headers, ownership, decisions, work plan, corrections to the
specifications) are in [engine/architektur.md](engine/architektur.md) and the subsystem specifications next to it, the
history and the debug interface in [engine.md](engine.md). Both are German. All documents: [index](README.md).

Targets: Windows XP SP3 to 11 (Win32, static runtime), Linux and macOS (SDL2, OpenGL 2.1). Windows 11, Linux and macOS are
proven with a window that reaches a mission; Windows XP is only checked by its import list (`tools/xp_check.py`). See
[platforms.md](platforms.md).

## Layers

Dependencies point downwards only. A module that needs something from a higher one declares an interface and the higher
module implements it (`UnitTypeLookup`, `CameraWorld`, `FrontEndHost`, `MissionHost`, `ui::MovieOutput`).

```
app                          command line, wiring, main loop, game states
  ui                         widgets, menus, HUD, mouse gestures
    mods                     data mods and Lua mods (docs/modding.md)
      mission                one mission: files, movement, scripts, objectives, campaign data
        ai                   bug AI, formations
          nav                navigation mesh, path search
            game             rules: units, weapons, damage, events, flow between game states
              world          terrain, map objects, camera, sequence files
                video, input, game_data, config
                  render, audio
                    gfx      texture registry, model library (no OpenGL)
                      assets image, font, model and animation formats
                        data INI, containers, the CRT parsing rules of the original
                          core    log, files, math, clocks, tasks, random numbers
                            platform   window, input, time, files, audio device
                              common   shared headers of all our engine projects
```

One exception to the order: `render/canvas_renderer` includes the abstract `ui/canvas.h`, so the adapter sits next to the
renderer while `ui` does not know the renderer. `core` and `platform` use each other for the low level parts (files and
time upwards, logging downwards).

## Modules

Folder name equals namespace (`restta::<module>`; `core` types are directly in `restta`).

| Folder under `engine/` | Responsibility | May depend on |
|---|---|---|
| `platform` | time, files, window, GL context, input events, audio device, display modes, entry point | operating system, SDL2 |
| `core` | log, file layer, binary and text readers, math, fixed and frame clocks, task kernel, timers, `Result`, interpolation, debug command registry | `platform` |
| `data` | format neutral readers: INI, POW container, length prefixed blobs, `scan.h` (the only reader for `sscanf` formats) | `core` |
| `assets` | game formats without logic: PPM, B2D layouts, font table, PDO models, key pools, materials, size-checked PNG output (anvil) | `core`, `data` |
| `gfx` | texture registry (name to id), model library, texture id (`gfx/texture_id.h`, also used by `render/types.h`) | `core`, `data`, `assets` |
| `render` | CPU pipeline (view, projection, fog, clipping, light, passes), renderer facade, display scaling; OpenGL in `gl_*.cpp` | `core`, `assets`, `gfx`, `platform` |
| `audio` | WAV and MS ADPCM, sound definitions, 3D placement, mixer, music stream, voice, `SoundSystem` | `core`, `data` |
| `video` | video table, AVI container, movie player (sound and timing only, there is no video decoder) | `core`, `audio` |
| `input` | per tick sampling, cursor mapping, key layout, text editing, key bindings, camera and mission input | `core`, `platform` (types) |
| `game_data` | formats with text: locale, mission texts, `interface.txt`, save games `.plt` | `core`, `data` |
| `config` | game options, `restta.ini`, list of all settings, one time import of the original registry values | `core`, `data`, `platform` |
| `world` | terrain file, height field, map objects, sphere tree, frustum, camera, terrain meshes, sequence files `.sse` | `core`, `data`, `assets`, `gfx`, `render`, `input` (camera pose) |
| `game` | root flow and fades, `game/units` (types, soldiers, runtime unit, drawing), animation, weapons, projectiles, events, campaign rules | `core`, `data`, `assets`, `game_data`, `video`, `world` (queries), `gfx` and `render` (drawing of units and shots) |
| `nav` | path mesh file, navigation mesh, path search | `core`, `data`, `world` |
| `ai` | bug AI, formations | `core`, `data`, `nav`, `game`, `world` |
| `mission` | level table, mission task, mission files, movement, bug holes, commands, sequences, retrieval, controller, mission scripts, autopilot, state hash | `core`, `data`, `input`, `game_data`, `game`, `nav`, `ai`, `world`, `render` |
| `mods` | mod folders, load order, overlay of files, texts and table cells, the Lua API of mods (on `re/lua_host.h` of anvil) | `core`, `game`, `game_data`, `mission` (commands) |
| `ui` | widgets, screens, front end (`ui/frontend`), HUD and gestures (`ui/ingame`), cursor, loading and movie screens | `core`, `assets`, `input`, `render/types.h`, `game_data`, `game`, `mission`, `mods`, `platform`, `video` |
| `app` | command line, startup, main loop, wiring of all services, debug console, speed mode, replay, display control, internal menu (F10, `app/internal_menu.*` on `re/menu.h` from anvil: one row per setting of `config::setting_keys()`, never open in background, script, record or replay runs) | everything |

Programs and CMake targets (`engine/CMakeLists.txt`):

- `restta`: the game. `restta_core` holds all logic and formats, `restta_gl` the OpenGL files, `restta_platform` window
  and audio.
- `restta_tests`: one test program, links neither window nor OpenGL.
- `restta_<name>`: one tool per file in `engine/tools/<module>/` (image dumps, platform and renderer checks).
- `restta-launcher`: the launcher of anvil (`re::launcher`, design "Big Box"). `engine/launcher/restta_launcher.cpp`
  only describes this game: one control per entry of `config::setting_keys()` and `app::switch_table()`, the
  settings file, the game folder, mod conflicts and the title picture from the player's data.

## From the original files to picture and sound

1. `files::FileSystem` resolves game paths without regard to case. Own save games are searched first, then the game
   folder. Game files are never changed: the engine writes only save games, `restta.ini`, its log and the screenshots and
   debug output you ask for.
2. Each format has exactly one reader, which returns named structures (`parse_*` on bytes or text, `load_*` through the
   file layer, errors as `Result<T>` plus diagnostics). Text stays cp1252 from the file to the glyph.
3. `gfx` turns images and models into registered textures and model data. `game_data` provides every text the player
   reads; the repository holds line numbers, not game texts.
4. A mission owns its `world::World`, navigation mesh, units, AI, controller, script and random generator. The platoon
   belongs to the root because it outlives front end and mission.
5. Picture: the world and the units emit polygons into `render::SceneSink`, the terrain is built once as
   `render::TerrainBatch`, the UI draws on `ui::Canvas`. `render::Renderer` (CPU pipeline) and `render::TerrainRenderer`
   (static buffers) hand both to the GL files.
6. Sound: the game writes `game::GameEvent`s, `app::MissionAudio` maps them to effects and voice, `audio::SoundSystem`
   sends commands to `audio::Mixer`, which the audio thread of `platform` pulls. The game thread never mixes.

The contracts between the parts of a mission are plain data: `game::EventQueue` (what happened), `mission::Command`
(what a player or script orders) and `game::units::Unit` (the state both sides see).

## Tick and frame

The logic runs at a fixed 30 Hz, the picture as fast as the display (vsync). Per loop pass (`app/loop`,
`app/tick_runner`):

1. Collect system events into `input::InputSampler`.
2. For each due tick (at most five, the rest is dropped): game clock, millisecond timers, input phase, frame timers, then
   the world phases `WorldA` to `WorldE` unless the world is paused.
3. Draw one frame: world, HUD and menus, loading screen, fade, mouse cursor, present.

Anything that moves on screen stores its state per tick in `Interpolated<T>` (`core/interp.h`) and is drawn between the
last two ticks; jumps use `reset`. Logic, hit tests and timers only see tick state.

The large game states are tasks of `core/tasks.h` with the class numbers of the original (root, front end, mission, fade,
transition). Inside a state there are no message numbers, only typed C++ calls.

## Rules

- Only `engine/platform` includes `windows.h` or SDL (exceptions: the launcher, which is its own program on Windows, Linux and macOS, and
  tests under `#ifdef _WIN32`). `platform` creates the GL context; every other OpenGL call of the game is in
  `engine/render/gl_*.cpp`.
- No game rules below `game`.
- Logic depends only on ticks, input and the seed. Never on the frame rate, the wall clock or whether sound is on. There
  is one `MsvcRand` per mission, passed to whoever needs it.
- No globals except the log and the debug registry. Services get references to exactly what they need.
- No exceptions and no `std::filesystem` in engine code. Every build is free of warnings (`/WX`).
- Rules, numbers, order of execution and file formats follow the original. Crashes and missing checks are fixed and marked
  `// ABWEICHUNG:` (deviation); quirks reproduced on purpose are marked `// ORIGINAL:` and have a test. Every claim about
  the original carries an address or a file; guesses are called guesses.
- No game files and no game texts in the repository.

## Debug interface and speed mode

`--script FILE` and `--debug-dir DIR` (live channel, client `tools/restta_dbg.py`) drive the engine without touching
mouse or keyboard of the desktop: `click`, `drag`, `key`, `ui`, `texts`, `state`, `shot`, `waitfor` and commands that
modules register through `core/debug_commands.h`. Scripts for play-throughs are in `tools/restta-scripts/`.

For fast iteration, all behind switches, so a normal start behaves the same without them:

| Need | Switch or file |
|---|---|
| start in a mission with fixed random numbers and team | `--mission NAME --seed N --platoon FILE` |
| fast forward, no visible window | `--speed N`, `--headless` (`app/speed.h`) |
| picture after a tick, end after N ticks | `--shot-tick T`, `--ticks N` |
| record the input of a mission and replay it | `--record FILE`, `--replay FILE` (`app/replay.h`) |
| compare two runs | debug command `simhash` (`mission/sim_hash.h`) |
| give orders like a player from a script | `select`, `order` (`mission/autopilot.h`) |
| run all levels once | `--sweep` |

Developer commands that change the state (`teleport`, `god`) exist only with `--dev` and are never part of an acceptance
run. `RESTTA_BACKGROUND` (set by `--background` and `--headless`) keeps every window behind all others and away from the
focus, for test runs on a machine in use.

## Shared code

The headers shared by all our engine projects (integer scaling, background mode, memory limit for tests, menu)
come from [anvil](https://github.com/maluramichael/anvil), fetched by CMake on a fixed tag (`cmake/anvil.cmake`).
Raise the tag with `uv run --no-project python -I tools/anvil_bump.py --to <tag>`; changes belong into anvil.

## Build and test

```sh
cmake -S . -B build -G "Visual Studio 17 2022" -A Win32
cmake --build build --config Release --target restta restta_tests
build/Release/restta_tests.exe
```

Tests that need game files read the folder named by `RESTTA_DATA` and are skipped without it. The test program has a
hard memory limit. `tools/check.py` checks format, lint and a sanitizer run, `tools/check_names.py` duplicate type
names, `tools/xp_check.py` that the programs load on Windows XP.

## Where things are

| I want to | Look at |
|---|---|
| add a command line switch | `engine/app/command_line.h`, `engine/app/switch_table.cpp` |
| add a setting (ini and launcher) | `engine/config/setting_keys.cpp`, `engine/config/settings.cpp` |
| add a test | `engine/tests/<module>/test_<topic>.cpp`, `TEST("<module>: ...")`, then configure again |
| add a debug command | `engine/core/debug_commands.h` |
| change what happens in a mission | `engine/mission/scripts/`, `engine/mission/script.h`, `engine/mission/controller.*` |
| connect the systems of a mission | `engine/app/mission_systems.*`, `engine/app/mission_scene.*` |
| add an event or an order | `engine/game/events.h`, `engine/mission/commands.h` |
| add a table that only the original executable has | `engine/<module>/<topic>_table.*` with source address, data test through `engine/tests/exe_image.h` |
| change scaling or window modes | `engine/render/display.*`, `engine/app/display_control.*`, `engine/platform/` |
| find why something deviates from the original | [engine/architektur.md](engine/architektur.md) sections 13 and 16, `// ABWEICHUNG:` in the code |
