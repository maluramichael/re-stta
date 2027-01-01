# Building

How to build re-stta, an unofficial fan-made engine for Starship Troopers: Terran Ascendancy, from source.

## Requirements

Windows 10 or 11, Visual Studio 2022 (desktop C++), CMake 3.24 or newer, git, [uv](https://docs.astral.sh/uv/). The tests with game data need your own installation of the game. For Linux see [platforms.md](platforms.md), for macOS [macos.md](macos.md).

## Build

From the repository root:

```sh
cmake -S . -B build -G "Visual Studio 17 2022" -A Win32
cmake --build build --config Release --target restta restta-launcher
build/Release/restta.exe --data <game folder>
```

- `build/Release/restta-launcher.exe` is the launcher of the engine.
- `uv run --no-project python -I tools/build_setup.py` (desktop C++ with MASM) builds `restta-setup.exe`, see [installer.md](installer.md) (German).
- Code shared with our other fan engines comes from [anvil](https://github.com/maluramichael/anvil), fetched by CMake on a fixed tag (`cmake/anvil.cmake`).

## Compile cache

MSVC builds compile through [ccache](https://ccache.dev) (`cmake/ReCache.cmake`): a second work tree or a new build folder only compiles what was not compiled before, its build takes about a tenth of the time. CMake downloads a fixed ccache release once, checks its SHA-256 and keeps it in `.local/tools` of the main work tree. The cache is ccache's own folder of your user (`%LOCALAPPDATA%\ccache`, or `CCACHE_DIR`). `-DRE_CCACHE=OFF` builds without it, `CCACHE_DISABLE=1` skips it for one build. ccache turns paths into relative ones, so `__FILE__` is relative: tests find files of the repository through `test::repo_dir()`.

## Tests and checks

```sh
cmake --build build --config Release --target restta_tests
build/Release/restta_tests.exe          # arguments filter by name, tests/<folder>/ by test folder
```

`restta_teleporttest --data <game folder> --work <empty folder>` (Windows, unseen) jumps with the teleporter of the F10 menu from the main menu and from inside missions with real window messages; `--all` loads every mission once. `RESTTA_MENU_TEST=1` opens the F10 menu in background and script runs.

The cases that need game data are skipped without it. Point `RESTTA_DATA` to your installation, or write a line `RESTTA_DATA=<folder>` into `.local/paths.env` (ignored by git).

`uv run --no-project python -I tools/check.py` checks format, lint and the tests under AddressSanitizer, with `--full` also for memory leaks. `tools/autopilot.py` plays missions with the inputs of a player ([autopilot.md](autopilot.md)). `check.py` builds Linux in WSL too when platform code changed (`engine/platform`, CMake files), else `--only linux` asks for it.

On GitHub, `build.yml` runs format and lint, the AddressSanitizer tests and the release build with the setup and the Linux download ([platforms.md](platforms.md#linux-the-download)) as parallel jobs, `platforms.yml` builds Linux and runs the tests without game data there, once plain and once under clang's address, leak and undefined behaviour checks (divisions by zero that are meant: `engine/tests/ubsan.ignore`). The leak check runs every night and before a release. A branch `ci/<name>` runs both workflows, to try a change to the builds.

Enable the hook once per clone: `git config core.hooksPath .githooks`. It keeps the progress figures and the gallery in step with the code.

## Screenshots of the README

`uv run --no-project --with pillow python -I tools/shots.py` takes the pictures listed in `docs/images/shots.txt` from the programs' own buffers and writes the gallery.

## Layout

| Folder | What is in it |
|---|---|
| `engine/` | the engine (`restta`), its launcher and tests |
| `src/setup` | `restta-setup.exe`, setup and uninstaller for players |
| `src/launcher`, `src/re`, `src/d3d` | the reference build, our version of the original program: `stta.exe`, `stta-re.dll` with each implemented function marked by its original address, and an own `D3D.dll` |
| `tests/` | unit tests of the reference build |
| `tools/` | autopilot, checks, progress and screenshot scripts |
| `symbols/` | symbol lists (`Name 0xADDRESS f\|l`) per game version and module |
| `progress/` | function lists, the feature list of the engine and the progress histories |
| `docs/` | notes per subsystem, each claim with address and evidence, mostly German: [index](README.md) |

How the engine is put together: [architecture.md](architecture.md), plan and history: [engine.md](engine.md) (German).

## The reference build

The project started as a function by function version of the original executable in C++. It was what the releases up to 0.3.4 installed and is now the reference and test oracle of the engine. Functions that are not implemented in C++ run from your own `StarshipTroopers.exe` and `D3D.dll`. How to build and test it: [AGENTS.md](../AGENTS.md#building-and-testing-the-reference-build).
