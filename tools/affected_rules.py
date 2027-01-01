"""Table and settings of tools/affected.py for re-stta. The engine is a copy of re-playbook templates/tools/affected.py;
this file is the project's own. Find the links of RULES by searching the tests for the paths they open.

Besides the cases of restta_tests there are cases of programs of their own (OTHER_CASES): "sim <name>" runs one script
of tools/restta-scripts through tools/simtests.py, "route <section>" one section of tests/playthrough through
tools/autopilot.py, "rebuild re_tests" the tests of the rebuild. A route section enters with the platoon the last run
from the start left after the section before it (kept beside the main work tree); without that platoon, or if that is
red, it plays from the start:
    uv run --no-project python -I tools/affected_rules.py route 04_c1m4 --exe build/Release/restta.exe --data <folder>
"""
from __future__ import annotations

import argparse
import functools
import os
import re
import shutil
import subprocess
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))  # python -I leaves the folder of the script out
from machine import local_path  # noqa: E402
from simtests import SIM_SET  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
EVERYTHING = "*"

SOURCES = r"(engine|src|tests)/.+\.(cpp|h|c)$"  # the C++ read for the include graph
INCLUDE_DIRS = ("engine", "engine/tests", "src/re", "")  # where an include is looked for after the folder of the file
TESTS = r"engine/tests/(.+/)?test_[^/]+\.cpp$"  # the test sources, each with its cases
ESCAPES = {"n": "\n", "r": "\r", "t": "\t"}


def CASE(text: str) -> list[str]:
    """TEST("name") or TEST("part " "part"), also with a line break after "(": the literals joined."""
    names = []
    for literals in re.findall(r'^\s*TEST\(\s*((?:"(?:[^"\\\n]|\\.)*"\s*)+)\)', text, re.M):
        parts = re.findall(r'"((?:[^"\\\n]|\\.)*)"', literals)
        names.append("".join(re.sub(r"\\(.)", lambda e: ESCAPES.get(e[1], e[1]), part) for part in parts))
    return names


# restta_tests has its own runner: no --list, the game folder in RESTTA_DATA, and each argument is a filter, a part of
# the case name (a '/' at the end names a folder instead, so it is cut off). A filter can match more cases than one,
# which only runs more. COMMAND below calls it.
DATA_ENV = "RESTTA_DATA"
STATUS = r"^(?:ok {11}|übersprungen |FEHLER {7})(.+?)(?:  \(.*\))?\r?$"  # main.cpp: "%-12s name  (reason)"


def LIST(program: Path) -> list[str]:
    """The cases of the program, from a run without game data: the sources also hold cases of other systems."""
    done = subprocess.run([str(program), "!no/such/folder/"], cwd=ROOT, capture_output=True, encoding="utf-8",
                          errors="replace", env={**os.environ, **ENV, DATA_ENV: ""}, stdin=subprocess.DEVNULL)
    return sorted(set(re.findall(STATUS, done.stdout, re.M)))


def CASE_FILTER(case: str) -> str:
    return case.rstrip("/")


SKIPPED = r"^übersprungen (.+?)  \("  # main.cpp prints "%-12s name  (reason)"
FAILED = r"^FEHLER {7}(.+?)(?:  \(.*\))?\r?$"
# Cases of these test sources write beside the programs (restta.log, menu-run/, platform-run/): one at a time.
SERIAL = (r"^engine/tests/app/test_(mission_menu_run|platform|launcher_program)\.cpp$",)
# Tests that start a program beside them, and the scripts and routes, which are runs of restta, need all of it.
GAME_MAIN = ("engine/main.cpp",)
STARTS: dict[str, tuple[str, ...]] = {
    r"engine/tests/app/test_(mission_menu_run|platform)\.cpp$": GAME_MAIN,
    r"engine/tests/app/test_launcher_program\.cpp$": ("engine/launcher/main.cpp", *GAME_MAIN),
    r"tools/restta-scripts/|tests/playthrough/": GAME_MAIN,
}
SMOKE: tuple[str, ...] = ()  # every case without game data runs anyway, in one process

# The normal build of the project, so --run finds what the work before it has built. On macOS and Linux there is no
# re_tests (the rebuild is Win32 only).
WINDOWS_TARGETS = ["restta", "restta-launcher", "restta_tests", "re_tests"]
POSIX_TARGETS = ["restta", "restta-launcher", "restta_tests"]


def build(folder: str, configure: list[str], targets: list[str], *native: str) -> list[list[str]]:
    """The build commands; cmake configures only a folder without a cache, as the old tools/affected.py did."""
    first = [] if (ROOT / folder / "CMakeCache.txt").is_file() else [["cmake", "-S", ".", "-B", folder, *configure]]
    return [*first, ["cmake", "--build", folder, "--config", "Release", "--target", *targets, *native]]


PROGRAM = {"win32": "build/Release/restta_tests.exe", "darwin": "build-mac/restta_tests",
           "linux": "build-linux/restta_tests"}
BUILD = {"win32": build("build", ["-G", "Visual Studio 17 2022", "-A", "Win32"], WINDOWS_TARGETS, "--", "-nologo",
                        "-v:minimal"),
         "darwin": build("build-mac", ["-DCMAKE_BUILD_TYPE=Release"], POSIX_TARGETS),
         "linux": build("build-linux", ["-DCMAKE_BUILD_TYPE=Release"], POSIX_TARGETS)}
# --record, Windows only: a Release build of its own with a linker map, which tells what each case ran. The engine
# puts its programs into <build>/Release itself.
RECORD_DIR = ".local/build-record"
RECORD_PROGRAM = f"{RECORD_DIR}/Release/restta_tests.exe"
RECORD_BUILD = [["cmake", "-S", ".", "-B", RECORD_DIR, "-G", "Visual Studio 17 2022", "-A", "Win32",
                 "-DCMAKE_EXE_LINKER_FLAGS_RELEASE=/INCREMENTAL:NO /MAP /OPT:REF /OPT:NOICF"],
                ["cmake", "--build", RECORD_DIR, "--config", "Release", "--target", *WINDOWS_TARGETS, "--", "-nologo",
                 "-v:minimal"]]
CACHE = {"win32": "build/CMakeCache.txt", "darwin": "build-mac/CMakeCache.txt", "linux": "build-linux/CMakeCache.txt"}
GAME = local_path("RESTTA_DATA", ROOT)  # RESTTA_DATA or .local/paths.env, read only
GAME_FILE = "formations.txt"  # a file that marks the game folder
ENV = {"RESTTA_BACKGROUND": "1"}
CASE_TIMEOUT_S = 7200  # a route section that has to play from the start

# --- Cases of programs of their own ------------------------------------------------------------------------------

SEED = "1"
TRAINING = "training"  # tests/playthrough/training, a route of its own
ENDING = "22_ende"
MENU = "01_menue"
# For a change of the simulation: a determinism comparison, a fight, a march and the specialists.
SMOKE_SIMS = ("determinismus-c1m3-ohne-bild", "gefecht-krieger", "c1m4-sieg", "c1m5-sieg")
DRAWING = ("determinismus-c1m2",)  # the one comparison that also draws frames
REBUILD = "rebuild re_tests"


def sim_scripts(root: Path) -> dict[str, str]:
    """Name -> mission of its header ('' for a campaign script), only the scripts of the full set that
    tools/simtests.py runs: no draft, and a winning script only with --headless in its header."""
    scripts = {}
    for path in sorted((root / "tools" / "restta-scripts").glob("*.txt")):
        if not re.match(SIM_SET, path.name):
            continue
        header = []
        for line in path.read_text(encoding="utf-8", errors="replace").splitlines():
            if line.strip() and not line.lstrip().startswith("#"):
                break
            header.append(line)
        text = "\n".join(header)
        if re.search(r"(?m)^#\s*entwurf:", text) or path.stem.endswith("-sieg") and "--headless" not in text.lower():
            continue
        mission = re.search(r"--mission\s+([A-Za-z0-9_]+)", text)
        scripts[path.stem] = mission.group(1).lower() if mission else ""
    return scripts


def sections(root: Path) -> list[str]:
    return sorted(p.stem for p in (root / "tests" / "playthrough").glob("*.route"))


def route_file(section: str) -> str:
    return "tests/playthrough/training/" if section == TRAINING else f"tests/playthrough/{section}.route"


@functools.cache  # COMMAND asks for every case
def OTHER_CASES(root: Path) -> dict[str, tuple[str, bool]]:
    """{case: (the file it runs, needs game data)}."""
    cases = {f"sim {name}": (f"tools/restta-scripts/{name}.txt", True) for name in sim_scripts(root)}
    cases.update({f"route {s}": (route_file(s), True) for s in [TRAINING, *sections(root)]})
    if sys.platform == "win32":
        cases[REBUILD] = ("tests/tests.cpp", False)
    return cases


def OTHER_COMMAND(case: str, game: str, folder: Path) -> list[str]:
    """The command of a case of OTHER_CASES; `folder` holds the programs of the build."""
    kind, _, name = case.partition(" ")
    exe = str(folder / ("restta.exe" if sys.platform == "win32" else "restta"))
    if kind == "sim":
        return [sys.executable, "-I", "tools/simtests.py", "--exe", exe, "--data", game, "--names", name, "--jobs", "1"]
    if kind == "route":
        return [sys.executable, "-I", "tools/affected_rules.py", "route", name, "--exe", exe, "--data", game]
    return [str(folder / "re_tests.exe")]


def COMMAND(program: Path, game: str, case: str) -> tuple[list[str], dict[str, str]]:
    """Command and variables of one case, "" for all that need no game data; `game` is "" without game data."""
    if case in OTHER_CASES(ROOT):
        return OTHER_COMMAND(case, game, program.parent), {}
    return [str(program), *([CASE_FILTER(case)] if case else [])], {DATA_ENV: game}


# --- RULES -------------------------------------------------------------------------------------------------------

def sims(*names: str) -> tuple[str, ...]:
    return tuple(f"^sim {re.escape(n)}$" for n in names)


def routes(*names: str) -> tuple[str, ...]:
    return tuple(f"^route {re.escape(n)}$" for n in names)


ALL_SIMS = ("^sim ",)
ALL_ROUTES = ("^route ",)


def unit_sources(root: Path, *folders: str) -> tuple[str, ...]:
    """The test sources below engine/tests/<folder>/; no folder: all."""
    tests = root / "engine" / "tests"
    found = [p for folder in folders or ("",) for p in (tests / folder).rglob("test_*.cpp")]
    return tuple(sorted(p.relative_to(root).as_posix() for p in found))


def units(*folders: str):
    """The unit tests of these folders, for a file no compiler sees. For C++ the record or the include graph chooses
    the unit tests (the old table chose whole folders for it)."""
    def chosen(root: Path, match: re.Match) -> tuple[str, ...]:
        return () if re.search(r"\.(cpp|h|c)$", match.string) else unit_sources(root, *folders)
    return chosen


def also(*parts) -> callable:
    """Several parts of a selection: tuples and functions of (root, match)."""
    def chosen(root: Path, match: re.Match) -> tuple[str, ...]:
        return tuple(t for part in parts for t in (part(root, match) if callable(part) else part))
    return chosen


def mission(*codes: str):
    """Sim scripts and route sections of these missions ('c2m2', 'c1m1a'), and the unit tests of missions."""
    def chosen(root: Path, match: re.Match) -> tuple[str, ...]:
        found = sims(*(name for name, of in sim_scripts(root).items() if of in codes))
        found += routes(*(s for s in sections(root) if s.partition("_")[2] in codes))
        if any(code.startswith("c1m1") for code in codes):
            found += routes(TRAINING)
        return found + units("mission")(root, match)
    return chosen


def one_mission(root: Path, match: re.Match) -> tuple[str, ...]:
    return mission(match[1])(root, match)


def from_section(root: Path, match: re.Match) -> tuple[str, ...]:
    """A changed route: its section and all after it, which start from the platoon it leaves."""
    found = sections(root)
    return routes(*found[found.index(match[1]):]) if match[1] in found else ALL_ROUTES


def unit_folder(root: Path, match: re.Match) -> tuple[str, ...]:
    return units(match[1])(root, match)


all_units = units()


MOD_TESTS = ("engine/tests/mods/test_mods.cpp", "engine/tests/mods/test_mod_limits.cpp",
             "engine/tests/mods/test_mod_panels.cpp", "engine/tests/mods/test_mod_research.cpp")
# Read as text by tests/app/test_mission_fight.cpp (c1m2, c1m7 and every <level>-sieg.txt) and parsed by
# test_showcase.cpp (kampagne-c1-sieg.txt only as a name).
SCRIPT_READERS = ("engine/tests/app/test_mission_fight.cpp",)
SIMULATION = also(units(), sims(*SMOKE_SIMS))

# (pattern at the start of the path, tests, reason); the first match wins. Tests: EVERYTHING, or a tuple of test
# sources and patterns of case names, or a function (root, match) giving one. A C++ source also selects by the record
# or the include graph. The entries of the old table are all here, in its order; new ones say so.
RULES = (
    # new: the tests read these documents (test_mods.cpp, test_mod_limits.cpp, test_mod_panels.cpp,
    # test_mod_research.cpp), the old table took them for documentation
    (r"docs/(examples/|modding\.md$)", MOD_TESTS, "example mods and the interface, read by the mod tests"),
    (r"(docs|progress|symbols|\.github|\.claude)/|.*\.md$|(LICENSE|NOTICE|\.gitignore|\.gitattributes|"
     r"\.git-blame-ignore-revs|\.recomp\.json|\.sauber-basis\.json|\.clang-format|\.clang-tidy)$",
     (), "docs and settings of checks"),
    # new: the template's rules for the build system and the selector (the old table chose everything for them as
    # paths no rule matches)
    (r"(.*/)?CMakeLists\.txt$|cmake/", EVERYTHING, "build system"),
    (r"tools/(affected|affected_rules|machine)\.py$", EVERYTHING, "the selector"),
    (r"engine/mission/scripts/(c\dm\d[a-z]?)(_[a-z_]+)?\.(cpp|h)$", one_mission, "script of one mission"),
    (r"engine/mission/scripts/c1m45_", mission("c1m4", "c1m5"), "script of C1M4 and C1M5"),
    (r"engine/mission/scripts/c2m_", mission(*(f"c2m{n}" for n in range(1, 8))), "helpers of chapter 2"),
    (r"engine/mission/scripts/endgame", also(units("mission"), routes(ENDING)), "script of the ending"),
    (r"engine/mission/scripts/", EVERYTHING, "shared by the mission scripts"),
    (r"tools/restta-scripts/(.+)\.txt$", lambda root, m: (*sims(m[1]), *SCRIPT_READERS), "sim script"),
    (r"tools/simtests\.py$", ALL_SIMS, "runner of the sim scripts"),
    (r"tools/autopilot\.py$", ALL_ROUTES, "runner of the routes"),
    (r"tests/playthrough/training/", routes(TRAINING), "training route"),
    # new: tests/app/test_route_files.cpp reads every section
    (r"tests/playthrough/(.+)\.route$", also(from_section, ("engine/tests/app/test_route_files.cpp",)),
     "route section and those after it"),
    (r"(tools|\.githooks)/|tests/(test_script_marks\.py|script_marks_unread\.txt)$",
     (), "tool, its own tests run in the hook"),
    (r"engine/(core/debug_|app/route|app/debug_)", EVERYTHING, "drives every script and route"),
    (r"engine/app/(settings_model|showcase|recorder|movie_output|screenshot|display_control|internal_menu|key_|"
     r"loading_layer|director_camera|performance)", units("app"), "application outside the simulation"),
    (r"engine/(game|ai|mission|world|nav|core|data|game_data|assets|app|platform)/", SIMULATION, "simulation core"),
    (r"engine/(ui|input)/", also(units("ui", "input", "app"), routes(MENU)), "user interface"),
    (r"engine/(render|gfx)/", also(units("render", "gfx", "ui", "app"), sims(*DRAWING)), "drawing"),
    (r"engine/(audio|video)/", units("audio", "video"), "sound and video"),
    (r"engine/mods/", units("mods"), "mods"),
    (r"engine/config/", units("config", "app"), "settings"),
    (r"(engine/launcher|src/setup)/", units("app"), "launcher and setup"),
    (r"engine/tools/", (), "viewer programs, built by the CI"),
    (r"engine/tests/(\w+)/", unit_folder, "unit tests"),
    (r"engine/tests/", all_units, "frame of the unit tests"),
    (r"(src/(re|d3d|launcher)|tests/crowd)/|tests/tests\.cpp$", (REBUILD,), "rebuild"),
    # new: linked into every program, no test runs on Windows XP (the old table chose everything as an unknown path)
    (r"src/xp/", EVERYTHING, "XP thunks of every program"),
)


# --- One route section -------------------------------------------------------------------------------------------

def main_tree() -> Path:
    common = subprocess.run(["git", "rev-parse", "--path-format=absolute", "--git-common-dir"], cwd=ROOT,
                            capture_output=True, text=True, check=True).stdout.strip()
    return Path(common).parent


def autopilot(exe: str, data: str, script: str, out: Path, *options: str) -> int:
    return subprocess.run([sys.executable, "-I", str(ROOT / "tools" / "autopilot.py"), "--exe", exe, "--data", data,
                           "--seeds", SEED, "--jobs", "1", "--script", str(ROOT / script), "--out", str(out), *options],
                          cwd=ROOT, stdin=subprocess.DEVNULL).returncode


def copy_states(source: Path, target: Path) -> None:
    target.mkdir(parents=True, exist_ok=True)
    for file in source.glob("*.plt"):
        shutil.copy2(file, target / file.name)


def run_route(section: str, exe: str, data: str) -> int:
    """One section. A run from the start leaves the platoon after every section, kept beside the main work tree for
    all work trees; a later section enters with the one before it. That can be older than the code, so a red run is
    repeated from the start."""
    out = ROOT / "work" / "affected-routes" / section
    if section == TRAINING:
        return autopilot(exe, data, route_file(TRAINING), out)
    found = sections(ROOT)
    kept, fresh = main_tree() / ".local" / "route-states", out / f"saat-{SEED}" / "autopilot" / f"seed-{SEED}"
    before = found[found.index(section) - 1] if found.index(section) else ""
    if before and (kept / f"{before}.plt").is_file():
        copy_states(kept, fresh)
        if autopilot(exe, data, "tests/playthrough", out, "--from", section, "--to", section) == 0:
            return 0
        print(f"affected_rules: {section} red when entered with the kept platoon: again from the start", flush=True)
    code = autopilot(exe, data, "tests/playthrough", out, "--to", section)
    if code == 0:
        copy_states(fresh, kept)
    return code


if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("kind", choices=["route"])
    p.add_argument("section")
    p.add_argument("--exe", required=True)
    p.add_argument("--data", required=True)
    o = p.parse_args()
    sys.exit(run_route(o.section, o.exe, o.data))
