"""The Linux download: builds re-stta-linux-x86_64.tar.gz and starts it on another distribution. Needs Docker.

    uv run --no-project python -I tools/linux_package.py build [--version 0.5.0] [--jobs 4]
    uv run --no-project python -I tools/linux_package.py try [--image debian:12]

build compiles in the container of tools/linux/Dockerfile (old glibc, SDL2 built in), runs the tests that need no game
data there and packs engine, launcher and licences to .local/bin. try unpacks the archive in a fresh container of
another distribution: the launcher has to draw its window on a virtual screen, the engine started without a display and
without game data has to end with the message that the game folder is missing (not with a loader error). Picture and
logs end up in .local/linux-try. Both steps run in .github/workflows/build.yml, docs/platforms.md says more.
"""
from __future__ import annotations

import argparse
import hashlib
import os
import platform
import shutil
import sys
import tarfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import machine
from machine import REPO, run

IMAGE = "re-stta-linux-build"
BUILD = ".local/build-linux-package"
STAGE = REPO / ".local/linux-package"
TRY = REPO / ".local/linux-try"
FOLDER = "re-stta"  # the archive unpacks to this one folder
MACHINE = {"arm64": "aarch64", "aarch64": "aarch64"}.get(platform.machine(), "x86_64")  # Docker builds for its host
ARCHIVE = REPO / f".local/bin/re-stta-linux-{MACHINE}.tar.gz"
PROGRAMS = ("restta", "restta-launcher")
NEWEST_GLIBC = (2, 28)  # what README.txt promises, the glibc of tools/linux/Dockerfile

# LEGACY: libGL.so.1, which every desktop has. The GLVND libraries (libOpenGL.so.0) are missing on a plain Debian.
BUILD_STEPS = f"""
set -eu
cmake -S . -B {BUILD} -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=/opt/sdl2 -DRESTTA_VERSION="$VERSION" \\
  -DCMAKE_EXE_LINKER_FLAGS="-static-libstdc++ -static-libgcc -Wl,--as-needed" -DOpenGL_GL_PREFERENCE=LEGACY
cmake --build {BUILD} --parallel "${{JOBS:-$(nproc)}}" --target {" ".join(PROGRAMS)} restta_tests
RESTTA_BACKGROUND=1 SDL_AUDIODRIVER=dummy LIBGL_ALWAYS_SOFTWARE=1 xvfb-run -a {BUILD}/restta_tests
for program in {" ".join(PROGRAMS)}; do
  strip -o ".local/linux-package/{FOLDER}/$program" "{BUILD}/$program"
  objdump -p "{BUILD}/$program" > ".local/linux-package/$program.needs"
done
cp /opt/sdl2/LICENSE.txt .local/linux-package/{FOLDER}/SDL2-LICENSE.txt
cp {BUILD}/_deps/anvil-src/third_party/archivo/OFL.txt .local/linux-package/{FOLDER}/Archivo-OFL.txt
"""

# The engine's log comes last: CI shows that the try step ends with the message about the game folder.
TRY_STEPS = f"""
set -eu
export DEBIAN_FRONTEND=noninteractive
if command -v apt-get > /dev/null; then
  apt-get -qq update && apt-get -qq install -y --no-install-recommends xvfb xauth libgl1 libgl1-mesa-dri > /dev/null
else
  dnf -q -y install xorg-x11-server-Xvfb xorg-x11-xauth mesa-libGL mesa-dri-drivers > /dev/null
fi
. /etc/os-release && echo "$PRETTY_NAME, $(ldd --version | head -n 1)"
cd /try && tar xzf /archive.tar.gz
export SDL_AUDIODRIVER=dummy LIBGL_ALWAYS_SOFTWARE=1 RESTTA_BACKGROUND=1
status=0
timeout 60 xvfb-run -a {FOLDER}/restta-launcher -background -shot /try/launcher.png -quit || status=$?
echo "$status" > launcher.exit
status=0
env -u DISPLAY -u WAYLAND_DISPLAY timeout 60 {FOLDER}/restta --headless > game.out 2>&1 || status=$?
echo "$status" > game.exit
cat game.out
chown -R "$OWNER" /try
"""


def owner() -> str:
    return "0:0" if machine.WINDOWS else f"{os.getuid()}:{os.getgid()}"


def clean_folder(folder: Path) -> None:
    if folder.exists():
        shutil.rmtree(folder)
    folder.mkdir(parents=True)


def needs(dump: str) -> tuple[list[str], tuple[int, ...]]:
    """Libraries and the newest glibc that a program asks for, from "objdump -p"."""
    words = dump.split()
    libraries = [after for word, after in zip(words, words[1:]) if word == "NEEDED"]
    versions = [tuple(map(int, word[6:].split("."))) for word in words
                if word.startswith("GLIBC_") and word[6:].replace(".", "").isdigit()]
    return libraries, max(versions, default=(0,))


def build(version: str, jobs: int | None) -> None:
    clean_folder(STAGE)
    (STAGE / FOLDER).mkdir()
    ARCHIVE.parent.mkdir(parents=True, exist_ok=True)
    run("docker", "build", "-t", IMAGE, REPO / "tools/linux")
    run("docker", "run", "--rm", "--init", "--user", owner(), "-e", "HOME=/tmp", "-e", f"VERSION={version}",
        "-e", f"JOBS={jobs or ''}", "-v", f"{REPO}:/src", "-w", "/src", IMAGE, "sh", "-c", BUILD_STEPS,
        failure="build in the container failed")
    for name in PROGRAMS:
        libraries, glibc = needs((STAGE / f"{name}.needs").read_text(encoding="utf-8"))
        print(f"{name}: glibc {'.'.join(map(str, glibc))}, {', '.join(libraries)}")
        if glibc > NEWEST_GLIBC or any("SDL" in lib or "stdc++" in lib for lib in libraries):
            sys.exit(f"{name} needs more than an old system has")
    for source in ("LICENSE", "NOTICE", "tools/linux/README.txt"):
        shutil.copy(REPO / source, STAGE / FOLDER)

    def plain(entry: tarfile.TarInfo) -> tarfile.TarInfo:
        entry.uid = entry.gid = 0
        entry.uname = entry.gname = ""
        entry.mode = 0o755 if entry.isdir() or Path(entry.name).name in PROGRAMS else 0o644
        return entry

    with tarfile.open(ARCHIVE, "w:gz") as archive:
        archive.add(STAGE / FOLDER, FOLDER, filter=plain)
    print(f"{ARCHIVE}, {ARCHIVE.stat().st_size / 1e6:.1f} MB")
    print(f"SHA256 {hashlib.sha256(ARCHIVE.read_bytes()).hexdigest()}")


def try_problems(folder: Path) -> list[str]:
    """What is wrong with the two starts whose files lie in folder."""
    def text(name: str) -> str:
        path = folder / name
        return path.read_text(encoding="utf-8", errors="replace") if path.is_file() else ""

    problems = []
    if text("launcher.exit").strip() != "0" or not (folder / "launcher.png").is_file():
        problems.append("the launcher did not draw its window")
    log = text(f"{FOLDER}/restta.log")
    if text("game.exit").strip() != "1" or "Not a Starship Troopers" not in log or "Missing: Locale" not in log:
        problems.append("the engine did not end with the message that the game folder is missing")
    return problems


def try_archive(image: str) -> None:
    if not ARCHIVE.is_file():
        sys.exit(f"no archive at {ARCHIVE}, build it first")
    clean_folder(TRY)
    run("docker", "run", "--rm", "--init", "-e", f"OWNER={owner()}", "-v", f"{ARCHIVE}:/archive.tar.gz:ro",
        "-v", f"{TRY}:/try", image, "sh", "-c", TRY_STEPS, failure=f"{image}: container failed")
    problems = try_problems(TRY)
    log = TRY / FOLDER / "restta.log"
    print(f"{image}: {', '.join(problems) if problems else 'launcher draws, engine asks for the game folder'}")
    print(log.read_text(encoding="utf-8", errors="replace").rstrip() if log.is_file() else "no restta.log")
    if problems:
        sys.exit(1)


def main() -> None:
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    commands = p.add_subparsers(dest="command", required=True)
    b = commands.add_parser("build")
    b.add_argument("--version", help="without it dev-<commit>")
    b.add_argument("--jobs", type=int, help="parallel compile jobs, without it all cores")
    t = commands.add_parser("try")
    t.add_argument("--image", default="debian:12")
    o = p.parse_args()
    if o.command == "build":
        # Asked here: the git folder of a work tree is not visible inside the container.
        build(o.version or f"dev-{machine.git('rev-parse', '--short=7', 'HEAD') or 'local'}", o.jobs)
    else:
        try_archive(o.image)


if __name__ == "__main__":
    main()
