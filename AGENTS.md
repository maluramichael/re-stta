# For coding agents

re-stta is an unofficial fan-made engine for Starship Troopers: Terran Ascendancy (PC, English, 2000), together with a complete reverse of the original program. **Goal: a working program from our own code that starts the game with the assets of an existing installation, and a fully named analysis of the original.** People read [CONTRIBUTING.md](CONTRIBUTING.md); this file is what you need on top of it.

The product is our own engine (`engine/`, on `master`, there is no branch `engine`; [docs/engine.md](docs/engine.md)). The reference build (`src/re`, `src/d3d`) is the test oracle. The setup installs the engine since 0.4.0, the releases up to 0.3.4 shipped the reference build.

Way of working and rules for the reference build: [docs/architektur.md](docs/architektur.md). State: [docs/fortschritt.md](docs/fortschritt.md) (reference build), [docs/engine-progress.md](docs/engine-progress.md) (engine). Platforms, the Linux build (WSL) and how to prove a platform: [docs/platforms.md](docs/platforms.md). What the engine still lacks: [docs/release-gaps.md](docs/release-gaps.md).

## Hard limits

- **No code of the original in this repository** (a listing requirement of public catalogues): no assembly listing of a function, no code or table copied from the exe (the few bytes a hook expects at its address only identify it). A function that cannot be written in C++ stays out: without `RE_HOOK` it runs from the player's own exe, and callers reach it by `re::orig`. Small x87 helpers that express one calculation are fine.
- Never check in: game files, programs, DLLs, memory dumps, decompiled code, Ghidra projects or archives (`*.gpr`, `*.rep`, `*.gar`), credentials. Check `git status` before every commit.
- Pictures made from the game's art are only the composed banner, the launcher art (`engine/launcher/art`) and the screenshots, never game files or single textures.
- Game texts only as short quotes. The repository is public: no machine names, local paths or internal addresses.
- Your user may decompile their own copy and you may read the result to understand the behaviour. Then write down in words what it does and write new code from that. Name program and address as the source.
- Read foreign code only, copy nothing. Keep what is proven apart from what is assumed; only proven names go into `symbols/`.
- Do not invent how the original behaves. Look in `docs/`, look at the original, or ask your user. Mark a guess as a guess.
- Do not claim a test, a mission or a screenshot you did not run.
- `tools/check_files.py` refuses game files and decompiler output in pull requests.

## Versions of the original

| Build | Exe base | DLL base | Role |
|---|---|---|---|
| `nvidia` (Nvidia patch, 29.10.2001) | `0x400000` | `0x10000000` | **main base**: all names and notes there first |
| `v1.1` (patch 1.1, 21.11.2000) | `0x400000` | `0x10000000` | comparison |
| `v1.0` (CD, 13.10.2000) | `0x400000` | `0x10000000` | comparison, still has many menu texts as literals |

Hashes of all files: `docs/dateien.md` of [stta-community-patch](https://github.com/maluramichael/stta-community-patch). The patches are complete recompiles, addresses differ between the builds almost everywhere.

## Folders

Folders of a machine are never in the repo; `<game folder>` and `<games folder>` in docs and examples stand for them. Build, hook and scripts read `STTA_GAME_DIR` (target of `cmake --install`, `tools/run.py`) and `RESTTA_DATA` (game data for tests and autopilot) from the environment or from the file `.local/paths.env`, which is not checked in (lines `NAME=folder`, read by `tools/machine.py`; a work tree reads the one of the main folder). Without them nothing is installed, autopilot and data tests are skipped with a message.

## The engine

Build and tests: [docs/building.md](docs/building.md). Before a commit: `uv run --no-project python -I tools/check.py` (on a Mac `tools/check.sh`, see [docs/macos.md](docs/macos.md): build, tests, autopilot, what the hook checks there, what needs Windows). Tests that need game data are skipped without it: report the number of skipped cases. Windows, tests and pictures run unseen and silent (`RESTTA_BACKGROUND=1`); a test never opens a visible window.

The pre-push hook runs the cases the pushed files can break, the cheapest 90 s of them (`tools/affected.py`, a copy of re-playbook's; the table is `tools/affected_rules.py`): unit tests by what each case ran (`--record`, once on a clean commit, Windows) or by the include graph, sim scripts (`sim <name>`), route sections (`route <section>`) and `rebuild re_tests` by the same record and by `RULES`, a path no rule names everything. `uv run --no-project python -I tools/affected.py` shows the selection with a reason per case, `--run` builds and runs it (`--explain <case>`, `--full`). A file a test reads as text needs its rule in `RULES`. Scripts and routes wait with `waitfor` or `waitticks N`, never `wait N` (it counts drawn frames outside speed mode), and every script pins `--seed` in its header: `tools/test_scripts.py` (hook and CI) checks both, and each mission of a run logs `Mission end: simhash ...` to compare two runs. Sim scripts and routes run side by side, 3 games at a time (`RESTTA_JOBS`, 1 on a machine that is busy), each with its own folder and log (`--log`).

The full run (`tools/affected.py --full`: all unit tests with game data, the tests of the reference build, every sim script and route) is the condition of a release (`tools/release.py` refuses code without a passed one) and the command for a nightly run; nothing starts it on a schedule yet.

## Building and testing the reference build

```sh
cmake -S . -B build -G "Visual Studio 17 2022" -A Win32   # once
cmake --build build --config Release && build/Release/re_tests.exe
uv run --no-project python -I tools/setup_d3d.py                                  # once: keep the original D3D.dll as D3D_orig.dll
uv run --no-project python -I tools/gen_locale_extra.py   # once: missing menu texts from the exes 1.0/1.1 (docs/locale.md)
uv run --no-project python -I tools/gen_d3d_def.py        # after every change of // EXPORT in src/d3d
cmake --install build --config Release                    # stta.exe, stta-re.dll, own D3D.dll into the install target; a script below .local/ runs afterwards if there is one
<install target>/stta.exe --make-image                    # after every install: stta-image.bin and stta-d3d-image.bin that fit stta-re.dll and D3D.dll
uv run --no-project python -I tools/run.py --name <name> --shots '10,16' --close     # game through stta.exe in the background (never takes focus), screenshots, logs; in the own image if stta-image.bin is there (--hook: original exe)
uv run --no-project python -I tools/run.py --name <name> --focus ...                # only for click tests across a screen change (takes focus)
uv run --no-project python -I tools/run.py --name <name>-orig --off all             # counter-check: all C++ functions off
```

- Setup for players: `build/src/setup/Release/restta-setup.exe` (built along, installs the engine; payload and tests in [docs/installer.md](docs/installer.md)). Test it only on copies of a game folder.
- `stta-re.log` in the game folder says which functions were replaced. Without the mouse fix of the community patch the game cursor is unusable in a window; for screenshots that is enough.
- The reference build starts without the CD (CD check `0x4012b0`); the counter-checks (`--off`, `--original`) need it.
- Public parts: `src/launcher` (stta.exe), `src/re` (stta-re.dll, C++ functions in `src/re/game`), `tests/`, `tools/`. About 80 % of the functions are written in C++, the rest runs from the player's exe.
- Function list and state: `progress/<build>-<module>-functions.csv` (`tools/inventory.py`), [docs/fortschritt.md](docs/fortschritt.md). Notes per subsystem in `docs/`.
- Ghidra 12.1.4 refuses project paths with an element that starts with `.` ("Path element starting with '.' is not permitted").

## Recipe: write one function in C++

1. Choose from `progress/nvidia-StarshipTroopers-functions.csv` (address, bytes, name, callers, called functions). Go subsystem by subsystem, leaves (functions without calls that are not in C++ yet) first: `uv run --no-project python -I tools/progress.py --blaetter 30` lists them, those with the most callers in C++ first.
2. Read it in your own Ghidra project (disassembly, decompile, callers, callees). `ghidra/dump.py <address>` in source comments means that call. Strings in `.data`: disassembly comment or Ghidra.
3. Write it in `src/re/game/<subsystem>.cpp`: `// FUNCTION: STTA 0xADDRESS`, the function with the identical calling convention, `RE_HOOK(0xADDRESS, name, "first 6 to 12 bytes")`. Original helpers as `auto* const name = re::orig<signature>(0x...)`, globals as `T& g_name = re::global<T>(0x...)`, so that `tools/progress.py` finds the names.
4. Check: build, `re_tests`, `tools/run.py` (log says "ersetzt", the game reaches the screen in question), counter-check with `--off <name>`. Pure computation goes into a header and is tested in `tests/tests.cpp`.
5. Finish: `uv run --no-project python -I tools/progress.py` (writes `symbols/...-code.txt`, `docs/fortschritt.md`, history, curve and README status, reports contradictions), add the subsystem notes in `docs/<subsystem>.md`, commit.

## Symbol format

One line per symbol, `Name 0xADDRESS f|l` (f = function, l = location or variable), sorted by address, no comments, no empty lines. Two files per build and module:

- `symbols/<build>-<module>.txt`: proven. Names from the file itself (exports, `entry`, resources, export names demangled by Ghidra) and names given by hand. Imported as `USER_DEFINED`.
- `symbols/<build>-<module>-fid.txt`: library functions (MSVC CRT) that Ghidra's Function ID matched by hash. A strong hint, no proof from the file, hence separate. Imported as `ANALYSIS`.

The lists are a snapshot from the time of the reference build; new names live in the analysis only. `-code.txt` is written by `tools/progress.py` from the code, which reads `-fid.txt` for the CRT share.

## Code quality

Write simple, direct code that reads from top to bottom, and leave every place you work in a little cleaner than you found it. Read these two before larger work, they hold for all our game engines: [50 C++ mistakes and how to avoid them](https://github.com/maluramichael/anvil/blob/master/docs/cpp-rules.md) and [clean code](https://github.com/maluramichael/anvil/blob/master/docs/clean-code.md) (structure, managers, ECS, call chains, comments). What this file says about this project goes first.

The C++ functions (`src/re/game`, `src/d3d`) are the exception: their form follows the original. Do not tidy them up.

- Search before you write: use or extend the helper that exists. The same logic or value in two places becomes one, when both change for the same reason.
- Do not let huge files and functions grow. Put new code into a file of its own and move out the part you work on, by topic.
- Every resource has one owner that frees it. No `new`, `delete` or `malloc`, a raw pointer never owns, every member has a value where it is declared.
- Game files, saves and network data are untrusted: check sizes, counts, offsets and nesting before you allocate, index or loop. Broken data throws an exception that names the file, it never crashes.
- No chains like `a->b()->c()->d()`: pass in what is needed. Name a class after what it does, not `Manager`, `Helper` or `Util`.
- A variable earns its line when it names something new, is used more than once or is expensive. No leftovers in the diff.
- A comment says only what the code cannot: a trap, a reason, the source of a fact, an oddity of the original. Never what the next line does. Comments get old, so read the code itself, and change or delete the comment together with the code.
- A clean-up changes no behaviour and gets its own commit. Anything larger or elsewhere: tell your user and suggest a pull request of its own.
- Changed a lot? Run the tests of the modules you changed and of those that use them, and compare with the state before. A test that passed before and fails now is yours to fix, not to adapt or skip. Try `uv run --no-project python -I tools/sauber.py` too, it lists long files, duplicates and wrong layers. It is a hint: old findings elsewhere can stay.
- Everything others see is in English: code, names, comments, commits, branches, issues, pull requests, reviews, messages to other developers and their agents. What you talk about with your own user is up to you.

## Conventions

- Base branch `master`, straight history without merge commits. The one exception is a contributor's pull request: its commits keep their SHAs, and if `master` moved on, `master` is merged into the pull request's branch. Commit only your own files by path (`git add <paths>`, never `-A` or `.`).
- Shared code: [anvil](https://github.com/maluramichael/anvil), fetched on a fixed tag in `cmake/anvil.cmake`, never on master and never changed inside this project (changes belong to anvil). Raise the tag with `uv run --no-project python -I tools/anvil_bump.py --to <tag> --cmd "uv run --no-project python -I tools/check.py --full"`. Choose the tag on purpose: v0.5.0 is tagged wrong, without the fix of the mouse mapping. After changes of a menu look at F10 with `restta_menushot --internal-menu <tab>`. Against a local checkout: `-DFETCHCONTENT_SOURCE_DIR_ANVIL=<path>`.
- Progress with every push: `tools/progress.py` writes `progress/verlauf.csv`, `docs/fortschritt.svg` and the status block of the README, `tools/engine_progress.py` the engine's. The hook `.githooks/pre-push` refuses a push with a stale state (enable once per clone: `git config core.hooksPath .githooks`). If it reports stale progress: commit the named files, push again.
- Clean code: `uv run --no-project python -I tools/sauber.py` lists findings with their task (layers from `docs/architecture.md`, `src/*/game/` excluded). The pre-push hook calls `--gate`, a ratchet against `.sauber-basis.json`: the numbers may only fall. Renew the baseline with `--update` after reducing, in its own commit. Self-test: `uv run --no-project python -m unittest tools/test_sauber.py`. `RE_CHECK_SKIP=1` skips check.py and the gate, and CI does not make up for the gate.
- Mods: only those of the engine ([docs/modding.md](docs/modding.md), test `mods: Schnittstelle`). The interface of the reference build ended with 0.4.0. Setup and uninstall never delete files that are not in their own manifest (`FederationWar/`).
- Language: README, CONTRIBUTING, this file, `docs/modding.md` and new notes are English, the older notes in `docs/` are German and stay so.
- Notes: index [docs/README.md](docs/README.md) (enter a new file there), one topic per file, at most about 300 lines (else an index file and parts in a folder of the same name), finished logs to `docs/archiv/`. Results per subsystem as Markdown in `docs/`, every claim with address and evidence; in German text real umlauts, no em-dashes anywhere.
- Python only through `uv run --no-project python -I`.
- Releases: `tools/release.py`, text in `tools/release-notes.md`. Only the maintainer releases.
- One topic per pull request. Clean-up of the code you touch belongs to it as its own commit, other clean-up does not ([Code quality](#code-quality)). Fill in the template, with screenshots when something can be seen. Do not open issues or pull requests without your user having read them.
