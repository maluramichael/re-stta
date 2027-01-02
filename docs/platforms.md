# Platforms of the engine

State 2026-12-29 (#5471, RST-7159). `restta` is one code base: Win32 (`engine/platform/win32*.cpp`) on Windows, SDL2
(`engine/platform/sdl2.cpp` over `re::sdl::Window` of anvil, `posix*.cpp`) on Linux and macOS, OpenGL 2.1 everywhere.

| Platform | State | Proof |
|---|---|---|
| Windows 11, no `DDraw.dll` needed | proven | `platform: Windows window reaches mission C1M1A`; `restta_platformtest --background` (window, borderless, full screen, Alt+Enter, mouse capture, never takes focus) |
| Linux (Ubuntu 24.04 under WSL, Mesa llvmpipe, Xvfb) | proven, not heard | `platform: Linux window reaches mission C1M1A`, training C1M1A to victory with `tools/restta-scripts/c1m1a-sieg.txt`, `restta_platformtest --background`, a mouse click on Play in the launcher starts the mission |
| Linux (Arch, AMD Radeon with Mesa 26.3, GCC 16.2) | builds, launcher and engine run without a display (`SDL_VIDEODRIVER=offscreen`); not played on a desktop, not heard | `app: the built launcher ...` and `app: Play in the built launcher ...`, training C1M1A rendered on the GPU after Play |
| macOS 26.6 (Apple M5 Max) | proven invisible, not heard, visible window not judged | `platform: macOS window reaches mission C1M1A`, training C1M1A to victory with `tools/restta-scripts/c1m1a-sieg.txt`, `restta_platformtest --background` ([macos.md](macos.md)) |
| Windows XP | open (card RST-3948) | `tools/xp_check.py` only shows that the engine, the launcher and the setup can load under XP SP3; no run on XP hardware |

## Linux: the download

Releases after 0.4.1 carry `re-stta-linux-x86_64.tar.gz`: one folder `re-stta` with `restta`, `restta-launcher`, a README
for players and the licences, no game files. An archive and no AppImage, because the launcher keeps its settings and logs
beside the program.

```sh
tar xzf re-stta-linux-x86_64.tar.gz -C ~/Games
~/Games/re-stta/restta-launcher                    # choose the folder of your installed game, press Play
~/Games/re-stta/restta --data <game folder>        # without the launcher
```

Needed: glibc 2.28 or newer (Debian 10, Ubuntu 20.04, Fedora 29, SteamOS 3 or later), X11 or Wayland, OpenGL 2.1. SDL2
and the C++ library are built into the programs.

```sh
uv run --no-project python -I tools/linux_package.py build                        # needs Docker, output in .local/bin
uv run --no-project python -I tools/linux_package.py try --image debian:12
```

- `build` compiles in AlmaLinux 8 (`tools/linux/Dockerfile`), whose glibc 2.28 is the oldest the programs then start on,
  and runs `restta_tests` there without game data. It stops if a program needs SDL or the C++ library from the system, or
  a newer glibc.
- `try` unpacks the archive on another distribution: the launcher has to draw its window on a virtual screen, the engine
  started without a display and without game data has to end with the message about the missing game folder.
- GitHub does both steps on every push (job `linux` in `.github/workflows/build.yml`) and keeps the archive as an artifact
  of the run. Tried with a virtual screen only: no real desktop, no sound, no folder dialog, no gamepad.

## Linux: build and run

```sh
sudo apt install cmake ninja-build g++ libsdl2-dev libgl-dev xvfb     # Arch: pacman -S cmake ninja gcc sdl2-compat libglvnd
cmake -S . -B build-linux -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build-linux
RESTTA_DATA=<game folder> xvfb-run -a build-linux/restta_tests      # without xvfb-run the window case needs a display
build-linux/restta --data <game folder>
```

- SDL needs a video device even with `--headless`: without a display set `SDL_VIDEODRIVER=offscreen` or use `xvfb-run`.
- Xvfb has no vsync. Scripts count frames in `waitfor`, so set `max_fps=60` under `[Display]` in the settings file of
  a script run, else long walks time out.
- Warnings are errors with MSVC, GCC and Clang on Windows, Linux and macOS (`engine/CMakeLists.txt`, RST-5803), so a newer
  compiler with new warnings stops the build.
- Clang builds also stop at what only MSVC rejects: `cmake/ReWarnings.cmake` and `cmake/lambda_constexpr.py`, both copied
  unchanged from a template shared by our engines. That covers shadowed names, conversions that lose precision or bits, signed
  against unsigned, a lambda that reads a local `constexpr` without a capture, and in the programs and tests variables named
  `near` or `far`, which `windows.h` defines.

## Sanitizers with game data (RST-7950)

The job `sanitizers` in `.github/workflows/platforms.yml` has no game files. Run once with them on 2026-12-31 at 2e77bd4
(Ubuntu 24.04 under WSL, clang 18, the flags and options of the job, Xvfb): no report, nothing to fix.

| Run | Result |
|---|---|
| `restta_tests` in one process, 402 s | 2427 ok, 0 failed, 2 skipped (`RESTTA_ROUTE_DUMP` and `RESTTA_FIGHT_SERIES` not set) |
| each case that needs game data in a process of its own | no report |
| `broken files` with `RESTTA_TEST_BROKEN_ROUNDS=25` | 23 cases ok |
| `tools/simtests.py`, 15 runs | 15 ok, comparisons of the state hash equal |

To repeat it:

- Build as the job does, inside the checkout (`.local/build-san`), and copy checkout and game folder to the Linux file
  system first: reading through `/mnt` is slow.
- Set the variables of the job and `RESTTA_DATA`, start `xvfb-run -a .local/build-san/restta_tests`.
- The mission scripts need `SDL_VIDEODRIVER=offscreen LD_PRELOAD=libEGL_mesa.so.0`. Without the preload SDL unloads the
  Mesa driver at the end, and every run fails with about 2.9 KB that LeakSanitizer finds in `<unknown module>`. With the
  driver kept loaded the report is gone, so it is memory of the driver and not ours.

## Linux: the launcher

The build makes `build-linux/restta-launcher` beside `restta`, the launcher of Windows with the same pages and the same
`restta.ini`. Copy both into the folder of your installed game (the whole folder, `units` and `Export` included) and
start `restta-launcher`: it takes the game data beside itself, and Play starts `restta` with the chosen settings. From
another folder, choose the game folder with Browse (needs `zenity` or `kdialog`) or type it. Upper and lower case of the
game's files does not matter.

Not tried: a visible window on a real Linux desktop (X11 or Wayland), mouse and keyboard by hand there, sound, the
folder dialog. There is no menu entry.

## Same seed, same fight (RST-6051)

- Measured on 2026-12-25 with GCC: Windows (x86) and Linux (x86-64) have the same state in every one of the first
  4000 ticks of the C1M7 fight, and the same state hash at the end of each of the 24 fights of the test suite.
- The float functions are the difference that had to be closed: the MSVC x86 headers define `sinf`, `atan2f`, `powf`
  and the others as the rounded result of the double function, glibc rounds some last bits differently.
  `engine/platform/posix_math.cpp` replaces them (test `math: float functions round like the double ones`).
- macOS uses the same replacements and is built with `-ffp-contract=off`, since arm64 would fuse multiply and add.
  The 13 C1M2 fights below end with the same state hash as on Windows. The other fights have not been compared there.

### C1M2 fight hashes (RST-6315)

Test `app: Gefecht C1M2 am Loch 2 über die Saaten 1 bis 13`, state hash at the end of each seed.
Measured on 2026-12-29 at 556617a on Windows (x86) and macOS (arm64): all 13 hashes are equal on both systems.

| Seed | Windows | macOS |
|---|---|---|
| 1 | `ef1030a1d4059b0e` | `ef1030a1d4059b0e` |
| 2 | `56cfce054fbe68d8` | `56cfce054fbe68d8` |
| 3 | `5f42cf33d0c36baa` | `5f42cf33d0c36baa` |
| 4 | `d29c1d2d69ad8a02` | `d29c1d2d69ad8a02` |
| 5 | `0b61653d5ba6cd80` | `0b61653d5ba6cd80` |
| 6 | `1930af71e946071a` | `1930af71e946071a` |
| 7 | `6f6505150480881e` | `6f6505150480881e` |
| 8 | `d9de4b2c0f17681a` | `d9de4b2c0f17681a` |
| 9 | `b58fad76f61e3a0e` | `b58fad76f61e3a0e` |
| 10 | `97677be2419a8e42` | `97677be2419a8e42` |
| 11 | `ff517adda370a612` | `ff517adda370a612` |
| 12 | `4436cff09bc0cfff` | `4436cff09bc0cfff` |
| 13 | `cde59af8c6f584e4` | `cde59af8c6f584e4` |

## Recording a platform

`progress/engine-results.json` holds the Windows run. A run on another system adds only its `platform: ` cases:

```sh
uv run --no-project python -I tools/engine_progress.py --record --platform linux --results build-linux/test-results.json
```

`macos` works the same way and writes `progress/engine-results-macos.json`.
