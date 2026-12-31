"""Takes the gallery pictures of the README and writes the gallery.

    uv run --no-project --with pillow python -I tools/shots.py [--only a,b] [--copy <folder>] [--data <game folder>]
    uv run --no-project python -I tools/shots.py --check        gallery fits docs/images/shots.txt, all pictures there
    uv run --no-project python -I tools/shots.py --readme       writes only the gallery, takes no pictures

Template: re-playbook/templates/tools/shots.py (handbook 21). docs/images/shots.txt, one line each:
    name | caption (English) | arguments of restta, or "launcher ..." for restta-launcher
Every picture runs headless (no window, no focus, no sound, fixed seed, own restta.ini) in a folder below .tmp/ and
comes from the program's own buffer: with --shot-tick T the picture after tick T, otherwise the script behind --script
(from tools/restta-scripts) gets "shot bild.png". The game folder is --data, RESTTA_DATA or .local/paths.env.
"""
import argparse
import html
import os
import re
import shlex
import shutil
import subprocess
import sys
import time
from pathlib import Path

REPO = Path(__file__).resolve().parent.parent

# Project
BIN = REPO / "build/Release"
FIXED = ["--headless", "--nosound", "--seed", "1", "--res", "1920x1080"]  # for every picture of the engine
SETTINGS = "[Display]\nwidth=640\nheight=480\nFullscreen=0\n"  # the area comes from --res, the unseen window stays
LIMIT_S = 300  # per picture
WIDTH = 1280  # of the JPEG files

IMAGES = REPO / "docs/images"
README = REPO / "README.md"
BLOCK = re.compile(r"<!-- gallery:start -->.*?<!-- gallery:end -->", re.S)


def read_list(text: str) -> list[tuple[str, str, list[str]]]:
    shots = []
    for line in text.splitlines():
        if not line.strip() or line.lstrip().startswith("#"):
            continue
        name, caption, args = (part.strip() for part in (line + "||").split("|")[:3])
        if not re.fullmatch(r"[a-z0-9-]+", name):
            raise SystemExit(f"shots.txt: name '{name}' may only have a-z, 0-9 and -")
        shots.append((name, caption, shlex.split(args)))
    return shots


def gallery(shots) -> str:
    """HTML: a Markdown table always has a header row, GitHub shows it as an empty line above the pictures."""
    rows = ["<table>"]
    for i in range(0, len(shots), 2):
        rows.append("<tr>")
        for name, caption, _ in shots[i:i + 2]:
            text = html.escape(caption, quote=True)
            rows.append(f'<td width="50%"><img src="docs/images/{name}.jpg" alt="{text}"><br>{text}</td>')
        rows.append("</tr>")
    return "\n".join([*rows, "</table>"])


def with_gallery(text: str, shots) -> str:
    block = f"<!-- gallery:start -->\n{gallery(shots)}\n<!-- gallery:end -->"
    if BLOCK.search(text):
        return BLOCK.sub(lambda _: block, text)
    return f"{text.rstrip()}\n\n## Screenshots\n\n{block}\n"


def write_readme(shots) -> None:
    README.write_bytes(with_gallery(README.read_text(encoding="utf-8"), shots).encode())


def check(shots) -> int:
    bad = [f"missing: docs/images/{name}.jpg" for name, _, _ in shots if not (IMAGES / f"{name}.jpg").is_file()]
    text = README.read_text(encoding="utf-8")
    if with_gallery(text, shots) != text:
        bad.append("the gallery in README.md does not fit docs/images/shots.txt: tools/shots.py --readme")
    print("\n".join(bad) if bad else f"gallery fits ({len(shots)} pictures)")
    return 1 if bad else 0


def game_folder(option: Path | None) -> Path:
    if option:
        return option
    if os.environ.get("RESTTA_DATA"):
        return Path(os.environ["RESTTA_DATA"])
    # A worktree reads .local/paths.env of the main work tree.
    git = subprocess.run(["git", "-C", str(REPO), "rev-parse", "--path-format=absolute", "--git-common-dir"],
                         capture_output=True, text=True, check=True)
    env = Path(git.stdout.strip()).parent / ".local/paths.env"
    for line in env.read_text(encoding="utf-8-sig").splitlines() if env.is_file() else []:
        if line.startswith("RESTTA_DATA="):
            return Path(line.split("=", 1)[1].strip())
    raise SystemExit("no game folder: --data <folder> or RESTTA_DATA")


def command(args: list[str], work: Path, data: Path | None) -> tuple[list[str], Path]:
    """The command line of one picture and the file it writes."""
    png = work / "bild.png"
    suffix = ".exe" if sys.platform == "win32" else ""
    if args[0] == "launcher":
        # Relative paths only: the launcher shows them, and local paths do not belong in a picture. An empty folder
        # with the three names counts as a game folder.
        for folder in ("Locale", "units", "missions"):
            (work / "Starship Troopers" / folder).mkdir(parents=True, exist_ok=True)
        return [str(BIN / f"restta-launcher{suffix}"), "-background", "--data", "Starship Troopers", "--settings",
                "Starship Troopers/restta.ini", *args[1:], "-shot", str(png), "-quit"], png
    ini = work / "restta.ini"
    ini.write_text(SETTINGS, encoding="ascii")
    argv = [str(BIN / f"restta{suffix}"), "--data", str(data), "--settings", str(ini), *FIXED, *args]
    for i, arg in enumerate(argv[:-1]):
        if arg == "--script":  # a copy in the work folder: paths of a script start from its own folder
            argv[i + 1] = str(shutil.copy(REPO / "tools/restta-scripts" / argv[i + 1], work / argv[i + 1]))
        if arg == "--shot-tick":
            png = BIN / f"restta_shot_t{argv[i + 1]}.png"
            png.unlink(missing_ok=True)
    return argv, png


def take(shots, copy: Path | None, data_option: Path | None) -> list[str]:
    from PIL import Image
    needs_data = any(args[0] != "launcher" for _, _, args in shots)
    data = game_folder(data_option) if needs_data else None
    stamp, failed = time.strftime("%Y%m%d-%H%M%S"), []
    # The raw pictures stay as evidence, nobody deletes them.
    keep = Path.home() / ".claude/screenshots/re-stta/galerie" / stamp
    keep.mkdir(parents=True, exist_ok=True)
    for name, _, args in shots:
        work = REPO / ".tmp/shots" / stamp / name
        work.mkdir(parents=True, exist_ok=True)
        argv, png = command(args, work, data)
        try:
            code = subprocess.run(argv, cwd=work, env={**os.environ, "RESTTA_BACKGROUND": "1"}, timeout=LIMIT_S,
                                  stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL).returncode
        except subprocess.TimeoutExpired:
            code = f"stopped after {LIMIT_S} s"
        if code != 0 or not png.is_file():
            print(f"{name}: no picture ({code}), see {work}")
            failed.append(name)
            continue
        raw = Path(shutil.move(png, keep / f"{name}.png"))
        with Image.open(raw) as source:
            size = (WIDTH, round(source.height * WIDTH / source.width))
            small = source.convert("RGB").resize(size, Image.LANCZOS)
        small.save(IMAGES / f"{name}.jpg", quality=88)
        if copy:
            copy.mkdir(parents=True, exist_ok=True)
            small.save(copy / f"{stamp}-{name}.jpg", quality=88)
        print(f"{name}: docs/images/{name}.jpg")
    return failed


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--check", action="store_true")
    parser.add_argument("--readme", action="store_true")
    parser.add_argument("--only", default="")
    parser.add_argument("--copy", type=Path)
    parser.add_argument("--data", type=Path)
    options = parser.parse_args()
    shots = read_list((IMAGES / "shots.txt").read_text(encoding="utf-8"))
    if options.check:
        return check(shots)
    failed = []
    if not options.readme:
        only = [n for n in options.only.split(",") if n]
        unknown = set(only) - {name for name, _, _ in shots}
        if unknown:
            raise SystemExit(f"not in shots.txt: {', '.join(sorted(unknown))}")
        failed = take([s for s in shots if not only or s[0] in only], options.copy, options.data)
    write_readme(shots)
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
