"""Autopilot-Video (1920x1080 mit Ton, ohne Hintergrundmusik): nimmt die Routen unter tests/playthrough auf.

Derselbe Fahrer wie im Test (Saat 1, die Routen sind damit aufgenommen), kopflos und ohne Fenster. Ergebnis:
<out>/<JJJJMMTT>-re-stta-<commit>.mp4 und daneben .txt (Commit, Dauer, Tempo, Endpunkt, Hilfen).

    uv run --no-project python -I tools/video.py --data <Spielordner> --out <Videoordner>
"""

import argparse
import datetime
import os
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
EXIT_GAP = 20  # the routes end at the known gap after the last recorded mission
STILL_S = 18  # a picture standing still this long is cut down (playbook 42 allows 20 s)
KEEP_S = 15  # of a still stretch this much stays


def summary(log: str) -> dict:
    """Gewonnene Einsätze, geladene Einsätze und letzte Hilfenzeile aus restta.log."""
    lines = [line for line in log.splitlines() if "dbg|" not in line]
    loaded = [m[1] for line in lines if (m := re.search(r"Einsatz geladen: (\w+)", line))]
    helps = [m[1] for line in lines if (m := re.search(r"Hilfen: (.+)", line))]
    return {
        "won": sum("Ausgang gewonnen" in line for line in lines),
        "loaded": loaded,
        "helps": helps[-1] if helps else "unbekannt",
    }


def command(exe: Path, data: str, ini: Path, video: Path, seed: int, tempo: float) -> list[str]:
    return [str(exe), "nomovies", "--data", data, "--settings", str(ini), "--background", "-autopilot-seed", str(seed),
            "--script", str(ROOT / "tests" / "playthrough"), "-showcase-nomusic", "-showcase-classicview", "-showcase-tempo", str(tempo),
            "-showcase-record", str(video)]


def cuts(freeze_log: str) -> list[tuple[float, float]]:
    """Idle time to cut out of the still stretches ffmpeg freezedetect reports: after KEEP_S, up to 1 s before the end."""
    starts = [float(x) for x in re.findall(r"freeze_start: ([0-9.]+)", freeze_log)]
    ends = [float(x) for x in re.findall(r"freeze_end: ([0-9.]+)", freeze_log)]
    return [(start + KEEP_S, end - 1.0) for start, end in zip(starts, ends) if end - 1.0 > start + KEEP_S]


def cut_command(video: Path, out: Path, spans: list[tuple[float, float]]) -> list[str]:
    keep = zip([0.0] + [end for _, end in spans], [start for start, _ in spans] + [None])
    parts, labels, n = [], "", 0
    for start, end in keep:
        span = f"start={start}" + ("" if end is None else f":end={end}")
        parts.append(f"[0:v]trim={span},setpts=PTS-STARTPTS[v{n}];[0:a]atrim={span},asetpts=PTS-STARTPTS[a{n}]")
        labels += f"[v{n}][a{n}]"
        n += 1
    graph = (";".join(parts) + f";{labels}concat=n={n}:v=1:a=1[c][a];"
             "[c]setparams=colorspace=bt709:color_primaries=bt709:color_trc=bt709:range=tv[v]")
    return ["ffmpeg", "-y", "-loglevel", "error", "-i", str(video), "-filter_complex", graph, "-map", "[v]", "-map",
            "[a]", "-c:v", "libx264", "-preset", "veryfast", "-crf", "18", "-pix_fmt", "yuv420p", "-c:a", "aac",
            "-b:a", "192k", "-movflags", "+faststart", str(out)]


def cut_stills(video: Path) -> list[tuple[float, float]]:
    """Cuts idle time out of the finished file. It cannot tell speech from ambience: listen to the reported spans."""
    probe = subprocess.run(["ffmpeg", "-hide_banner", "-nostats", "-i", str(video), "-an", "-vf",
                            f"fps=2,scale=480:-2,freezedetect=n=-60dB:d={STILL_S}", "-f", "null", "-"],
                           capture_output=True, text=True, errors="replace", check=True)
    spans = cuts(probe.stderr)
    if spans:
        out = video.with_suffix(".cut.mp4")
        subprocess.run(cut_command(video, out, spans), check=True)
        out.replace(video)
    return spans


def main() -> int:
    p = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    p.add_argument("--data", required=True, help="Spielordner")
    p.add_argument("--out", required=True, type=Path, help="Zielordner der Videos")
    p.add_argument("--exe", type=Path, default=ROOT / "build" / "Release" / "restta.exe")
    p.add_argument("--seed", type=int, default=1)
    p.add_argument("--tempo", type=float, default=3.2, help="Ticks je Videobild im Einsatz (Menüs und Dialoge 1)")
    p.add_argument("--timeout-s", type=int, default=14400)
    a = p.parse_args()

    commit = subprocess.run(["git", "-C", str(ROOT), "rev-parse", "--short", "HEAD"], capture_output=True,
                            text=True, check=True).stdout.strip()
    a.out.mkdir(parents=True, exist_ok=True)
    stem = f"{datetime.date.today():%Y%m%d}-re-stta-{commit}"
    work = ROOT / "work" / "video" / stem
    work.mkdir(parents=True, exist_ok=True)
    video = a.out / f"{stem}.mp4"
    # the 640x480 view fills the height of the 1920x1080 picture instead of stopping at the whole factor 2
    (work / "restta.ini").write_text("[Display]\ninteger_scale=0\n", encoding="utf-8")
    env = dict(os.environ, RESTTA_BACKGROUND="1", USERPROFILE=str(work))  # saves of the run stay in work
    cmd = command(a.exe, a.data, work / "restta.ini", video, a.seed, a.tempo)
    code = subprocess.run(cmd, env=env, timeout=a.timeout_s, check=False).returncode
    log = (a.exe.parent / "restta.log").read_text(encoding="utf-8", errors="replace")
    (work / "restta.log").write_text(log, encoding="utf-8")
    if not video.exists() or code != EXIT_GAP:
        print(f"Aufnahme gescheitert, Exit {code}, Log {work / 'restta.log'}")
        return 1
    spans = cut_stills(video)
    seconds = float(subprocess.run(["ffprobe", "-v", "error", "-show_entries", "format=duration", "-of",
                                    "csv=p=0", str(video)], capture_output=True, text=True, check=True).stdout)
    s = summary(log)
    text = (f"Commit: {commit}\n"
            f"Dauer: {int(seconds // 3600)}:{int(seconds % 3600 // 60):02}:{int(seconds % 60):02}\n"
            f"Tempo: Einsätze {a.tempo}x, Menüs und Dialoge 1x\n"
            f"Weg: eigene Engine restta.exe, tests/playthrough, Saat {a.seed}, ohne Intro-Filme und Hintergrundmusik\n"
            f"Bild: Spielansicht 640x480 (die Routen klicken an Bildschirmpositionen), auf 1920x1080 mit Rand\n"
            f"Endpunkt: {s['won']} Einsätze gewonnen ({', '.join(s['loaded'][:s['won']])}), Exit {code}\n"
            f"Hilfen: {s['helps']}. Keine Cheats, kein Teleport, kein --dev.\n"
            f"Schnitte (Standbild): {', '.join(f'{a:.1f}-{b:.1f} s' for a, b in spans) or 'keine'}\n")
    video.with_suffix(".txt").write_text(text, encoding="utf-8")
    print(video)
    print(text, end="")
    return 0


if __name__ == "__main__":
    sys.exit(main())
