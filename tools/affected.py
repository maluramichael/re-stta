# /// script
# requires-python = ">=3.11"
# dependencies = []
# ///
"""Runs only what the changed files can break (RST-6695). The map is RULES below: the first rule that matches a file
says which unit test folders, sim scripts and autopilot sections it selects, a file no rule matches selects everything.

  uv run --no-project python -I tools/affected.py              show what the changes since origin/master select
  uv run --no-project python -I tools/affected.py --run        run it (--base REF: compare with another commit)
  uv run --no-project python -I tools/affected.py --full       run everything: before a release and at night
  uv run --no-project python -I tools/affected.py --released   exit 1 unless --full passed for this code (release.py)
  ... --pre-push                                               the hook: ref lines of git on stdin, then run

Running needs the game folder (RESTTA_DATA or .local/paths.env). Without it nothing runs and the exit code is 0,
except for --full.
Sim scripts and routes run at the same time, RESTTA_JOBS games at most (default 3, tools/simtests.py).
"""

from __future__ import annotations

import argparse
import hashlib
import os
import re
import shutil
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from dataclasses import dataclass
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))  # python -I leaves the folder out
from autopilot import default_jobs  # noqa: E402
from machine import local_path  # noqa: E402
from simtests import SIM_SET  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
ALL = "*"
SEED = "1"

# For a change of the simulation: a determinism comparison, a fight, a march and the specialists.
SMOKE = ("determinismus-c1m3-ohne-bild", "gefecht-krieger", "c1m4-sieg", "c1m5-sieg")
# The one comparison that also draws frames.
DRAWING = ("determinismus-c1m2",)
TRAINING = "training"  # tests/playthrough/training, a route of its own
ENDING = "22_ende"
MENU = "01_menue"


@dataclass(frozen=True)
class Selection:
    units: frozenset[str] = frozenset()  # folders below engine/tests
    sims: frozenset[str] = frozenset()  # names below tools/restta-scripts
    routes: frozenset[str] = frozenset()  # sections below tests/playthrough, and TRAINING
    rebuild: bool = False  # re_tests of the rebuild

    def __or__(self, other: Selection) -> Selection:
        def union(a: frozenset[str], b: frozenset[str]) -> frozenset[str]:
            return frozenset((ALL,)) if ALL in a | b else a | b

        return Selection(union(self.units, other.units), union(self.sims, other.sims),
                         union(self.routes, other.routes), self.rebuild or other.rebuild)

    def __bool__(self) -> bool:
        return bool(self.units or self.sims or self.routes or self.rebuild)

    def describe(self) -> str:
        def names(values: frozenset[str]) -> str:
            return "all" if ALL in values else ", ".join(sorted(values))

        parts = [f"{title} {names(values)}" for title, values in
                 (("unit tests", self.units), ("sim scripts", self.sims), ("routes", self.routes)) if values]
        if self.rebuild:
            parts.append("tests of the rebuild")
        return "; ".join(parts) or "nothing"


NOTHING = Selection()
EVERYTHING = Selection(frozenset((ALL,)), frozenset((ALL,)), frozenset((ALL,)), rebuild=True)


def units(*folders: str) -> Selection:
    return Selection(units=frozenset(folders))


def sim_scripts(root: Path) -> dict[str, str]:
    """Name -> mission of its header ('' for a campaign script), only scripts of the full set that are no draft."""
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
        if re.search(r"(?m)^#\s*entwurf:", text):
            continue
        mission = re.search(r"--mission\s+([A-Za-z0-9_]+)", text)
        scripts[path.stem] = mission.group(1).lower() if mission else ""
    return scripts


def sections(root: Path) -> list[str]:
    return sorted(p.stem for p in (root / "tests" / "playthrough").glob("*.route"))


def mission(root: Path, *codes: str) -> Selection:
    """Sim scripts and route sections of these missions ('c2m2', 'c1m1a')."""
    sims = [name for name, of in sim_scripts(root).items() if of in codes]
    routes = [s for s in sections(root) if s.partition("_")[2] in codes]
    if any(code.startswith("c1m1") for code in codes):
        routes.append(TRAINING)
    return Selection(frozenset(("mission",)), frozenset(sims), frozenset(routes))


def one_script(root: Path, name: str) -> Selection:
    return Selection(sims=frozenset((name,))) if name in sim_scripts(root) else NOTHING


def from_section(root: Path, name: str) -> Selection:
    """A changed route: its section and all after it, which start from the platoon it leaves."""
    all_sections = sections(root)
    if name not in all_sections:
        return Selection(routes=frozenset((ALL,)))
    return Selection(routes=frozenset(all_sections[all_sections.index(name):]))


SIMULATION = Selection(frozenset((ALL,)), frozenset(SMOKE))

# (pattern, selection or function of (root, match), reason). Patterns match the start of the path.
RULES = (
    (r"(docs|progress|symbols|\.github|\.claude)/|.*\.md$|(LICENSE|NOTICE|\.gitignore|\.gitattributes|"
     r"\.git-blame-ignore-revs|\.recomp\.json|\.sauber-basis\.json|\.clang-format|\.clang-tidy)$",
     NOTHING, "docs and settings of checks"),
    (r"engine/mission/scripts/(c\dm\d[a-z]?)(_[a-z_]+)?\.(cpp|h)$",
     lambda root, m: mission(root, m[1]), "script of one mission"),
    (r"engine/mission/scripts/c1m45_", lambda root, m: mission(root, "c1m4", "c1m5"), "script of C1M4 and C1M5"),
    (r"engine/mission/scripts/c2m_", lambda root, m: mission(root, *(f"c2m{n}" for n in range(1, 8))),
     "helpers of chapter 2"),
    (r"engine/mission/scripts/endgame", Selection(units=frozenset(("mission",)), routes=frozenset((ENDING,))),
     "script of the ending"),
    (r"engine/mission/scripts/", EVERYTHING, "shared by the mission scripts"),
    (r"tools/restta-scripts/(.+)\.txt$", lambda root, m: one_script(root, m[1]), "sim script"),
    (r"tools/simtests\.py$", Selection(sims=frozenset((ALL,))), "runner of the sim scripts"),
    (r"tools/autopilot\.py$", Selection(routes=frozenset((ALL,))), "runner of the routes"),
    (r"tests/playthrough/training/", Selection(routes=frozenset((TRAINING,))), "training route"),
    (r"tests/playthrough/(.+)\.route$", lambda root, m: from_section(root, m[1]), "route section and those after it"),
    (r"(tools|\.githooks)/|tests/(test_script_marks\.py|script_marks_unread\.txt)$",
     NOTHING, "tool, its own tests run in the hook"),
    (r"engine/(core/debug_|app/route|app/debug_)", EVERYTHING, "drives every script and route"),
    (r"engine/app/(settings_model|showcase|recorder|movie_output|screenshot|display_control|internal_menu|key_|"
     r"loading_layer|director_camera|performance)", units("app"), "application outside the simulation"),
    (r"engine/(game|ai|mission|world|nav|core|data|game_data|assets|app|platform)/", SIMULATION, "simulation core"),
    (r"engine/(ui|input)/", Selection(units=frozenset(("ui", "input", "app")), routes=frozenset((MENU,))),
     "user interface"),
    (r"engine/(render|gfx)/", Selection(units=frozenset(("render", "gfx", "ui", "app")), sims=frozenset(DRAWING)),
     "drawing"),
    (r"engine/(audio|video)/", units("audio", "video"), "sound and video"),
    (r"engine/mods/", units("mods"), "mods"),
    (r"engine/config/", units("config", "app"), "settings"),
    (r"(engine/launcher|src/setup)/", units("app"), "launcher and setup"),
    (r"engine/tools/", NOTHING, "viewer programs, built by the CI"),
    (r"engine/tests/(\w+)/", lambda root, m: units(m[1]), "unit tests"),
    (r"engine/tests/", units(ALL), "frame of the unit tests"),
    (r"(src/(re|d3d|launcher)|tests/crowd)/|tests/tests\.cpp$", Selection(rebuild=True), "rebuild"),
)


def select_file(path: str, root: Path = ROOT) -> tuple[Selection, str]:
    for pattern, result, reason in RULES:
        match = re.match(pattern, path)
        if match:
            return (result(root, match) if callable(result) else result), reason
    return EVERYTHING, "no rule matches"


def select(paths: list[str], root: Path = ROOT) -> tuple[Selection, list[str]]:
    """The union over all files and one line per rule that matched, with its files."""
    total = NOTHING
    matched: dict[tuple[str, str], list[str]] = {}
    for path in paths:
        selection, reason = select_file(path, root)
        total |= selection
        matched.setdefault((reason, selection.describe()), []).append(path)
    lines = [f"{reason}: {files[0]}{f' and {len(files) - 1} more' if len(files) > 1 else ''} -> {what}"
             for (reason, what), files in matched.items()]
    return total, lines


def git(*args: str) -> str:
    done = subprocess.run(["git", "-c", "core.quotepath=off", *args], cwd=ROOT, capture_output=True, text=True,
                          encoding="utf-8", check=True)
    return done.stdout.strip()


def merge_base(*refs: str) -> str | None:
    try:
        return git("merge-base", *refs)
    except subprocess.CalledProcessError:
        return None


def dirty_files() -> list[str]:
    """The build takes the working tree: what is not committed counts too."""
    return git("diff", "--name-only", "--no-renames", "HEAD").splitlines() + git(
        "ls-files", "--others", "--exclude-standard").splitlines()


def changed_since(base: str, head: str) -> list[str]:
    return git("diff", "--name-only", "--no-renames", base, head).splitlines()


def pushed_files(ref_lines: list[str]) -> list[str] | None:
    """Files of the pushed commits, from the lines 'local_ref local_sha remote_ref remote_sha' of pre-push.
    None: no commit to compare with, so everything."""
    files: set[str] = set()
    pushes = False
    for line in ref_lines:
        fields = line.split()
        if len(fields) != 4 or set(fields[1]) == {"0"}:  # nothing, or a deleted branch
            continue
        base = merge_base(fields[3], fields[1]) if set(fields[3]) != {"0"} else None
        base = base or merge_base("origin/master", fields[1])
        if not base:
            return None
        pushes = True
        files.update(changed_since(base, fields[1]))
    return sorted(files | set(dirty_files())) if pushes else []


def local_files(base: str) -> list[str] | None:
    found = next((m for ref in ([base] if base else ["origin/master", "@{push}"]) if (m := merge_base("HEAD", ref))),
                 None)
    return sorted(set(changed_since(found, "HEAD")) | set(dirty_files())) if found else None


def code_key() -> str:
    """Hash over every committed file that selects something: a commit of docs keeps it."""
    lines = git("ls-tree", "-r", "--full-tree", "HEAD").splitlines()
    code = [line for line in lines if select_file(line.partition("\t")[2])[0]]
    return hashlib.sha1("\n".join(code).encode()).hexdigest()


def main_tree() -> Path:
    return Path(git("rev-parse", "--path-format=absolute", "--git-common-dir")).parent


def full_stamp() -> Path:
    return main_tree() / ".local" / "full-passed.txt"


def read(path: Path) -> str:
    return path.read_text(encoding="utf-8").strip() if path.is_file() else ""


def write(path: Path, text: str) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(text + "\n", encoding="utf-8")


def game_data() -> str:
    data = local_path("RESTTA_DATA", ROOT)
    return data if data and (Path(data) / "missions").is_dir() else ""


class Failed(Exception):
    pass


def run(command: list[str], what: str, env: dict[str, str] | None = None, timeout: int = 3600) -> None:
    print(f"affected: {what}", flush=True)
    try:
        code = subprocess.run(command, cwd=ROOT, env=env, timeout=timeout, check=False,
                              stdin=subprocess.DEVNULL).returncode
    except subprocess.TimeoutExpired:
        raise Failed(f"{what}: stopped after {timeout} s") from None
    if code:
        raise Failed(f"{what}: exit {code}")


def build(selection: Selection) -> None:
    targets = ["restta"] if selection.sims or selection.routes else []
    if selection.units:
        targets = ["restta", "restta-launcher", "restta_tests"]  # some tests start the programs beside them
    if selection.rebuild:
        targets.append("re_tests")
    if not (ROOT / "build" / "CMakeCache.txt").is_file():
        run(["cmake", "-S", ".", "-B", "build", "-G", "Visual Studio 17 2022", "-A", "Win32"], "cmake")
    # cmake/ReCache.cmake compiles the files side by side.
    run(["cmake", "--build", "build", "--config", "Release", "--target", *targets], "build " + ", ".join(targets))


def test_environment(data: str) -> dict[str, str]:
    return {**os.environ, "RESTTA_DATA": str(Path(data).resolve()), "RESTTA_BACKGROUND": "1"}


# All unit tests take about 5 minutes in one process, half of it in tests/app/ (missions, the built programs). Two
# processes, each with its own temp folder, end when the longer half ends. Only tests/app/ uses fixed paths beside the
# programs (restta.log, menu-run/), so it stays in one process.
UNIT_SHARDS = (["tests/app/"], ["!tests/app/"])


def run_unit_shards(program: str, env: dict[str, str]) -> None:
    failed = []

    def shard(filters: list[str]) -> None:
        temp = ROOT / ".local" / "unit-temp" / ("rest" if filters[0].startswith("!") else "app")
        temp.mkdir(parents=True, exist_ok=True)
        try:
            run([program, *filters], "unit tests " + " ".join(filters),
                {**env, "TEMP": str(temp), "TMP": str(temp), "TMPDIR": str(temp)}, 1800)
        except Failed as error:
            failed.append(str(error))

    with ThreadPoolExecutor(len(UNIT_SHARDS)) as pool:
        list(pool.map(shard, UNIT_SHARDS))
    if failed:
        raise Failed("; ".join(failed))


def run_units(selection: Selection, data: str) -> None:
    program = str(ROOT / "build" / "Release" / "restta_tests.exe")
    env = test_environment(data)
    if ALL in selection.units:
        run_unit_shards(program, env)
    elif selection.units:
        filters = [f"tests/{folder}/" for folder in sorted(selection.units)]
        run([program, *filters], "unit tests " + " ".join(filters), env, 1800)
    if selection.rebuild:
        run([str(ROOT / "build" / "Release" / "re_tests.exe")], "tests of the rebuild", env, 1800)


def run_sims(selection: Selection, data: str, jobs: int) -> None:
    if not selection.sims:
        return
    names = [] if ALL in selection.sims else ["--names", ",".join(sorted(selection.sims))]
    run([sys.executable, "-I", "tools/simtests.py", "--data", data, "--jobs", str(jobs), *names],
        "sim scripts " + (", ".join(sorted(selection.sims)) if names else "(all)"), timeout=7200)


def ranges(chosen: frozenset[str], all_sections: list[str]) -> list[tuple[int, int]]:
    """Neighbouring chosen sections as (first, last) index: one autopilot run each."""
    found: list[tuple[int, int]] = []
    for i, name in enumerate(all_sections):
        if name not in chosen:
            continue
        if found and found[-1][1] == i - 1:
            found[-1] = (found[-1][0], i)
        else:
            found.append((i, i))
    return found


def autopilot(data: str, what: str, *options: str, script: str = "tests/playthrough", out: str = "autopilot") -> None:
    exe = str(ROOT / "build" / "Release" / "restta.exe")
    run([sys.executable, "-I", str(ROOT / "tools" / "autopilot.py"), "--exe", exe, "--data", data, "--seeds", SEED,
         "--script", str(ROOT / script), "--out", str(ROOT / "work" / out), *options], what, timeout=7200)


# A run from the start leaves the platoon after every section; a later run enters with the one before its first
# section. They are kept beside the main work tree, so that all work trees have them. They can be older than the code,
# so a red partial run is repeated from the start.
def states() -> tuple[Path, Path]:
    return (main_tree() / ".local" / "route-states",
            ROOT / "work" / "autopilot" / f"saat-{SEED}" / "autopilot" / f"seed-{SEED}")


def copy_states(source: Path, target: Path) -> None:
    target.mkdir(parents=True, exist_ok=True)
    for file in source.glob("*.plt"):
        shutil.copy2(file, target / file.name)


def run_from_start(data: str, last: str) -> None:
    kept, fresh = states()
    autopilot(data, "routes up to " + (last or "the end"), *(["--to", last] if last else []))
    copy_states(fresh, kept)


def run_section_range(data: str, first: str, last: str, before: str) -> None:
    kept, fresh = states()
    if before and (kept / f"{before}.plt").is_file():
        copy_states(kept, fresh)
        try:
            autopilot(data, f"routes {first} to {last}, entered with the platoon after {before}",
                      "--from", first, "--to", last)
            return
        except Failed:
            print("affected: red when entered with the kept platoon: again from the start", flush=True)
    run_from_start(data, last)


def run_routes(selection: Selection, data: str) -> None:
    all_sections = sections(ROOT)
    everything = ALL in selection.routes
    if everything or TRAINING in selection.routes:
        autopilot(data, "training route", script="tests/playthrough/training", out="autopilot-training")
    if everything:
        run_from_start(data, "")
        return
    for first, last in ranges(selection.routes, all_sections):
        run_section_range(data, all_sections[first], all_sections[last], all_sections[first - 1] if first else "")


def execute(selection: Selection, data: str) -> None:
    build(selection)
    run_units(selection, data)
    jobs = default_jobs()
    if not (selection.sims and selection.routes) or jobs == 1:
        run_sims(selection, data, jobs)
        run_routes(selection, data)
        return
    # The routes are one long chain (one platoon carries through): they take one job, the sim scripts the others.
    with ThreadPoolExecutor(2) as pool:
        both = [pool.submit(run_routes, selection, data), pool.submit(run_sims, selection, data, jobs - 1)]
    for one in both:
        one.result()


def full() -> int:
    data = game_data()
    if not data:
        print("affected: no game folder (RESTTA_DATA or .local/paths.env), a full run needs it", file=sys.stderr)
        return 1
    key = "" if dirty_files() else code_key()
    execute(EVERYTHING, data)
    if key:
        write(full_stamp(), key)
        print("affected: full run passed and recorded")
    else:
        print("affected: full run passed, not recorded: the work tree has changes that are not committed")
    return 0


def released() -> int:
    if read(full_stamp()) == code_key():
        return 0
    print("affected: this code has no passed full run: uv run --no-project python -I tools/affected.py --full",
          file=sys.stderr)
    return 1


def changes(files: list[str] | None, do_run: bool) -> int:
    if files is None:
        selection, lines = EVERYTHING, ["no commit to compare with -> everything"]
    else:
        selection, lines = select(files)
    for line in lines:
        print(f"affected: {line}")
    print(f"affected: runs {selection.describe()}", flush=True)
    if not do_run or not selection:
        return 0
    data = game_data()
    if not data:
        print("affected: no game folder (set RESTTA_DATA or .local/paths.env), nothing built or run")
        return 0
    # git runs the hook once per push address: the same code with the same selection is not run twice.
    stamp = ROOT / ".local" / "affected-passed.txt"
    key = "" if dirty_files() else f"{code_key()} {selection.describe()}"
    if key and read(stamp) == key:
        print("affected: already passed for this code")
        return 0
    execute(selection, data)
    if key:
        write(stamp, key)
    return 0


def main(argv: list[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    mode = ap.add_mutually_exclusive_group()
    for name in ("--run", "--full", "--released", "--pre-push"):
        mode.add_argument(name, action="store_true")
    ap.add_argument("--base", default="", help="compare with this commit instead of origin/master")
    args = ap.parse_args(argv)
    try:
        if args.full:
            return full()
        if args.released:
            return released()
        if args.pre_push:
            return changes(pushed_files(sys.stdin.read().splitlines()), True)
        return changes(local_files(args.base), args.run)
    except Failed as error:
        print(f"affected: red, {error}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
