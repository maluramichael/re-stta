"""Tests of the logic in the tools that used to be PowerShell scripts. No game data, no build.

    uv run --no-project python -I tools/test_tools.py              (the icon test is skipped without pillow)
    uv run --no-project --with pillow python -I tools/test_tools.py
"""
from __future__ import annotations

import contextlib
import hashlib
import io
import os
import struct
import subprocess
import sys
import tempfile
import unittest
import zlib
from pathlib import Path
from unittest import mock

TOOLS = Path(__file__).resolve().parent
sys.path.insert(0, str(TOOLS))
import check  # noqa: E402
import check_names  # noqa: E402
import linux_package  # noqa: E402
import machine  # noqa: E402
import run  # noqa: E402
import setup_d3d  # noqa: E402
import simtests  # noqa: E402

try:
    import make_icon
except ImportError:  # no pillow
    make_icon = None


def git(repo: Path, *args: str) -> None:
    subprocess.run(["git", "-c", "user.name=t", "-c", "user.email=t@t", *args], cwd=repo, check=True, capture_output=True)


class Machine(unittest.TestCase):
    def test_folders_come_from_the_environment_the_work_tree_or_the_main_one(self):
        with tempfile.TemporaryDirectory() as folder, mock.patch.dict(os.environ):
            os.environ.pop("RE_TEST_DIR", None)
            repo, tree = Path(folder, "repo"), Path(folder, "tree")
            repo.mkdir()
            git(repo, "init", "-q")
            git(repo, "commit", "-q", "--allow-empty", "-m", "start")
            git(repo, "worktree", "add", "-q", str(tree))
            self.assertEqual(machine.local_path("RE_TEST_DIR", tree), "")
            (repo / ".local").mkdir()
            (repo / ".local/paths.env").write_text("OTHER=x\nRE_TEST_DIR= E:/main \n", encoding="utf-8-sig")
            self.assertEqual(machine.local_path("RE_TEST_DIR", tree), "E:/main")
            (tree / ".local").mkdir()
            (tree / ".local/paths.env").write_text("RE_TEST_DIR=E:/tree\n", encoding="utf-8")
            self.assertEqual(machine.local_path("RE_TEST_DIR", tree), "E:/tree")
            os.environ["RE_TEST_DIR"] = "E:/environment"
            self.assertEqual(machine.local_path("RE_TEST_DIR", tree), "E:/environment")

    @unittest.skipUnless(machine.WINDOWS, "named mutexes exist only on Windows")
    def test_a_killed_build_gives_its_slot_back(self):
        names = tuple(f"re-test-slot-{os.getpid()}-{n}" for n in (1, 2))
        hold = (f"import sys, time; sys.path.insert(0, {str(TOOLS)!r}); import machine\n"
                f"with machine.mutex({names!r}, 10, 'busy'):\n    print('held')\n    time.sleep(60)")
        holders = [subprocess.Popen([sys.executable, "-I", "-c", hold], stdout=subprocess.PIPE, text=True) for _ in names]
        try:
            for holder in holders:
                self.assertEqual(holder.stdout.readline().strip(), "held")
            with self.assertRaisesRegex(SystemExit, "busy"), machine.mutex(names, 0, "busy"):
                pass
            holders[0].kill()
            holders[0].wait()
            # Some seconds: in a virtual environment python.exe is a launcher, the interpreter dies a moment after it.
            with machine.mutex(names, 10, "busy"):
                pass
        finally:
            for holder in holders:
                holder.kill()
                holder.communicate()


class Check(unittest.TestCase):
    def test_steps(self):
        self.assertEqual(check.options([]).steps, ["format", "tidy", "asan", "affected", "linux"])
        self.assertEqual(check.options(["--full"]).steps, list(check.STEPS))
        self.assertEqual(check.options(["--only", "format,tidy"]).steps, ["format", "tidy"])
        self.assertEqual(check.options(["--fix"]).steps, ["format"])
        with contextlib.redirect_stderr(io.StringIO()), self.assertRaises(SystemExit):
            check.options(["--only", "test"])

    def test_leaks(self):
        self.assertEqual(check.leak_problem("x\nleaks: 0 bytes in 3 measurements\n"), "")
        self.assertIn("5 bytes", check.leak_problem("leaks: 5 bytes in 3 measurements\n"))
        self.assertIn("nothing", check.leak_problem("all tests passed\n"))

    def test_settings_are_lines_that_check_sh_can_read(self):
        text = (TOOLS / "check.py").read_text(encoding="utf-8")
        for name in ("ARCH", "FOLDERS", "EXTENSIONS", "TEST_EXE", "BACKGROUND_ENV", "DATA_ENV", "BUILD_TARGET", "TIDY_SKIP"):
            self.assertRegex(text, rf'(?m)^{name} = "', name)
        self.assertRegex(text, r"(?m)^TEST_ARGS = \[\]")


class Names(unittest.TestCase):
    def test_namespaces(self):
        text = ("namespace a::b {\nstruct One {\n  struct Inner {\nenum class Two : int {\nclass Forward;\n"
                "struct Out::Of {\nnamespace c {\nclass Three final : One {\n}  // namespace c\nunion Four {\n"
                "}  // namespace a::b\nstruct Five {\n")
        self.assertEqual(check_names.type_names(text), {"a::b::One", "a::b::Two", "a::b::c::Three", "a::b::Four", "Five"})

    def test_the_same_name_in_two_headers_stops(self):
        with tempfile.TemporaryDirectory() as folder, contextlib.redirect_stdout(io.StringIO()) as out:
            (Path(folder) / "engine").mkdir()
            (Path(folder) / "engine/a.h").write_text("struct Vertex {\n};\n", encoding="utf-8")
            check_names.main(Path(folder))
            (Path(folder) / "engine/b.h").write_text("class Vertex : Base {\n", encoding="utf-8")
            with self.assertRaises(SystemExit):
                check_names.main(Path(folder))
        self.assertIn("Vertex: engine/a.h, engine/b.h", out.getvalue())


class Run(unittest.TestCase):
    def test_bmp_of_the_game_becomes_the_same_pixels_as_png(self):
        # 2x2, bottom up, BGRA: the lower row comes first in the file.
        pixels = bytes([1, 2, 3, 0, 4, 5, 6, 0, 7, 8, 9, 0, 10, 11, 12, 0])
        head = struct.pack("<2sIHHIIiiHHIIiiII", b"BM", 54 + 16, 0, 0, 54, 40, 2, 2, 1, 32, 0, 0, 0, 0, 0, 0)
        data = run.png(head + pixels)
        start = data.index(b"IDAT") + 4
        length = struct.unpack_from(">I", data, start - 8)[0]
        self.assertEqual(zlib.decompress(data[start:start + length]),
                         bytes([0, 9, 8, 7, 12, 11, 10, 0, 3, 2, 1, 6, 5, 4]))
        with self.assertRaises(ValueError):
            run.png(head + pixels[:8])

    def test_environment_of_the_game(self):
        with mock.patch.dict(os.environ, {"STTA_IMAGE": "1", "STTA_RE_CLICK": "kept"}):
            env = run.environment(run.parse(["--name", "n"]), Path("p"))
            self.assertEqual((env["STTA_RE_BACKGROUND"], env["STTA_RE_CLICK"]), ("1", "kept"))
            self.assertNotIn("STTA_IMAGE", env)
            self.assertNotIn("STTA_RE_OFF", env)
            env = run.environment(run.parse(["--name", "n", "--off", "all", "--focus", "--mission"]), Path("p"))
            self.assertEqual((env["STTA_IMAGE"], env["STTA_RE_OFF"]), ("0", "all"))
            self.assertNotIn("STTA_RE_BACKGROUND", env)
            self.assertEqual(env["STTA_RE_CLICK"], run.MISSION_CLICKS)


    def test_a_run_takes_pictures_resizes_and_closes_the_game(self):
        with tempfile.TemporaryDirectory() as folder:
            game, pictures = Path(folder, "game"), Path(folder, "pictures")
            game.mkdir()
            (game / "stta-re.log").write_text("old\n", encoding="utf-8")
            fake = FakeGame(pictures)
            out = fake.main(["--name", "n", "--dir", str(game), "--out-dir", str(pictures), "--shots", "2,3",
                             "--resize", "1=800x600", "--alt-tab", "1", "--close"], log=game / "stta-re.log")
        self.assertIn("Alt-Tab after 1 s: focus away for 3 s", out)
        self.assertIn("window set to 800x600 after 1 s", out)
        self.assertIn("WARNING: the game window got the focus", out)
        self.assertRegex(out, r"screenshot .*n-2s\.png")
        self.assertIn("after 3s: no picture from the game", out)
        self.assertIn("window 10 20 650 500 client 0 0 640 480 after 3s", out)
        self.assertIn("ended cleanly, exit code 0", out)
        self.assertIn("--- stta-re.log\nnew\n", out)
        self.assertEqual(fake.calls, ["lock 1", "alt-tab", "resize 800x600", "close", "lock 2"])

    def test_a_run_without_a_game_stops_at_the_first_picture(self):
        with tempfile.TemporaryDirectory() as folder:
            Path(folder, "game").mkdir()
            fake = FakeGame(Path(folder, "pictures"), running=False)
            out = fake.main(["--name", "n", "--dir", str(Path(folder, "game")), "--out-dir",
                             str(Path(folder, "pictures")), "--shots", "1,2", "--focus"])
        self.assertIn("after 1s: no game process (launcher exit code: 3)", out)
        self.assertNotIn("after 2s", out)
        self.assertEqual(fake.calls, [])


class FakeGame:
    """Windows, clock and launcher of tools/run.py: one game process whose window draws a picture at 1.5 s."""

    def __init__(self, pictures: Path, running: bool = True):
        import ctypes
        from ctypes import wintypes
        self.pictures, self.running, self.calls, self.now, self.closed = pictures, running, [], 1e9, False
        self.c, self.w = ctypes, wintypes

        def rect(_, r):
            r._obj.left, r._obj.top, r._obj.right, r._obj.bottom = 10, 20, 650, 500

        def client(_, r):
            r._obj.right, r._obj.bottom = 640, 480

        def origin(_, p):
            p._obj.x, p._obj.y = 10, 20

        def close(*_):
            self.calls.append("close")
            self.closed = True

        self.user = mock.Mock(
            SetProcessDPIAware=lambda: 1, LockSetForegroundWindow=lambda n: self.calls.append(f"lock {n}"),
            SetWindowPos=lambda h, a, x, y, w, ht, f: self.calls.append(f"resize {w}x{ht}"),
            GetForegroundWindow=lambda: 99, GetWindowRect=rect, GetClientRect=client, ClientToScreen=origin,
            PostMessageW=close)
        self.kernel = mock.Mock(TerminateProcess=lambda *_: self.calls.append("terminate"), CloseHandle=lambda h: 1)

    def volume_mounted(self, label):
        return True

    def processes(self, names):
        return [(42, "stta.exe")] if self.running else []

    def open(self, pid):
        return 7

    def started(self, handle):
        return self.now

    def exited(self, handle, milliseconds=0):
        return self.closed

    def exit_code(self, handle):
        return 0

    def window(self, pid):
        return 99

    def front(self, handle):
        self.calls.append("front")

    def alt_tab(self):
        self.calls.append("alt-tab")

    def sleep(self, seconds):
        before, self.now = self.now, self.now + seconds
        if before < 1e9 + 1.5 <= self.now:
            head = struct.pack("<2sIHHIIiiHHIIiiII", b"BM", 58, 0, 0, 54, 40, 1, 1, 1, 32, 0, 0, 0, 0, 0, 0)
            folder = next(self.pictures.glob("lauf-*"))
            (folder / "n-2s.bmp").write_bytes(head + b"\1\2\3\0")
            os.utime(folder / "n-2s.bmp", (self.now, self.now))

    def main(self, argv: list[str], log: Path | None = None) -> str:
        def launch(*_, **__):
            if log:
                log.write_text("new\n", encoding="utf-8")
            return mock.Mock(pid=1, poll=lambda: 3)

        clock = mock.Mock(time=lambda: self.now, sleep=self.sleep)
        with mock.patch.object(run, "Windows", lambda: self), mock.patch.object(run, "time", clock), \
                mock.patch.object(run.subprocess, "Popen", launch), \
                mock.patch.object(run.machine, "require_windows", lambda what: None), \
                contextlib.redirect_stdout(io.StringIO()) as out:
            run.main(argv)
        return out.getvalue()

class SetupD3d(unittest.TestCase):
    def test_the_original_is_copied_once_and_a_foreign_dll_stops(self):
        with tempfile.TemporaryDirectory() as folder:
            folder = Path(folder)
            (folder / "D3D.dll").write_bytes(b"original")
            with self.assertRaisesRegex(SystemExit, "not the Nvidia original"):
                setup_d3d.prepare(folder)
            with mock.patch.object(setup_d3d, "WANT", hashlib.sha256(b"original").hexdigest()):
                self.assertIn("original saved", setup_d3d.prepare(folder))
                (folder / "D3D.dll").write_bytes(b"own")
                self.assertIn("checked", setup_d3d.prepare(folder))
            self.assertEqual((folder / "D3D.dll.original").read_bytes(), b"original")
            self.assertEqual((folder / "D3D_orig.dll").read_bytes(), b"original")


class SimTests(unittest.TestCase):
    def test_header(self):
        found = simtests.header("# Test --headless Width=800 Height=600\n\n# --mission C1M2 --seed 7\nwaitticks 1\n# --seed 9\n")
        self.assertEqual((found["headless"], found["size"], found["args"]),
                         (True, ("800", "600"), ["--mission", "C1M2", "--seed", "7"]))
        found = simtests.header("# simtests: --seed 3\n# vergleich: --headless\n# vergleich: --speed 2\n# auflösung: 4x5\n")
        self.assertEqual((found["args"], found["compare"], found["size"]),
                         (["--seed", "3"], ["--headless", "--speed 2"], ("4", "5")))

    def test_shots_below_the_user_folder_go_into_the_folder_of_the_run(self):
        with tempfile.TemporaryDirectory() as folder:
            text = 'shot "E:\\home\\proof\\a.png"\necho E:/home/b\n'
            out = simtests.redirect_shots(text, "E:\\home", Path(folder))
            self.assertEqual(out, 'shot "~\\proof\\a.png"\necho E:/home/b\n')
            self.assertTrue((Path(folder) / "proof").is_dir())

    def test_a_won_script_needs_a_won_mission_and_no_lost_one(self):
        self.assertEqual(simtests.mission_failure("x Ausgang gewonnen (done)\n"), "")
        self.assertEqual(simtests.mission_failure("Ausgang gewonnen (a)\nAusgang verloren (all dead)\n"), "lost (all dead)")
        self.assertEqual(simtests.mission_failure(""), "no mission won")

    def test_judge_compares_the_hashes_with_the_first_run(self):
        one, two = "simhash: " + "1" * 16, "simhash: " + "2" * 16
        reference: dict = {}
        base = {"script": Path("determinismus.txt"), "header": {"compare": ["a"]}, "exit": 0, "error": ""}
        self.assertEqual(simtests.judge({**base, "hashes": [one]}, reference), "ok, 1 simhash values")
        self.assertEqual(simtests.judge({**base, "hashes": [one]}, reference), "ok, same as run 1 (1 values)")
        self.assertIn("differs (line 1", simtests.judge({**base, "hashes": [two]}, reference))
        self.assertIn("no simhash", simtests.judge({**base, "hashes": []}, reference))
        self.assertIn("exit 3", simtests.judge({**base, "exit": 3, "hashes": [one]}, reference))


class LinuxPackage(unittest.TestCase):
    def test_needs_reads_libraries_and_the_newest_glibc(self):
        dump = "NEEDED libGL.so.1\n NEEDED libc.so.6\n 0x1 GLIBC_2.2.5\n 0x2 GLIBC_2.28 GLIBC_PRIVATE\n"
        self.assertEqual(linux_package.needs(dump), (["libGL.so.1", "libc.so.6"], (2, 28)))

    def test_a_start_passes_only_with_a_picture_and_the_message_about_the_game_folder(self):
        with tempfile.TemporaryDirectory() as folder:
            run = Path(folder)
            (run / "re-stta").mkdir()
            self.assertEqual(len(linux_package.try_problems(run)), 2)
            (run / "launcher.exit").write_text("0\n")
            (run / "launcher.png").write_bytes(b"png")
            (run / "game.exit").write_text("1\n")
            (run / "re-stta/restta.log").write_text("Not a Starship Troopers: ... Missing: Locale, units\n")
            self.assertEqual(linux_package.try_problems(run), [])
            (run / "game.exit").write_text("127\n")  # loader error
            self.assertEqual(len(linux_package.try_problems(run)), 1)


@unittest.skipUnless(make_icon, "needs pillow")
class Icon(unittest.TestCase):
    def test_ico_has_all_sizes_as_bmp(self):
        from PIL import Image
        frames = [Image.new("RGBA", (size, size), (1, 2, 3, 255)) for size in make_icon.SIZES]
        data = make_icon.ico(frames)
        self.assertEqual(struct.unpack_from("<HHH", data), (0, 1, 5))
        for i, size in enumerate(make_icon.SIZES):
            width, *_, length, offset = struct.unpack_from("<BBBBHHII", data, 6 + 16 * i)
            self.assertEqual(width, size % 256)
            self.assertEqual(struct.unpack_from("<Iii", data, offset), (40, size, 2 * size))
            self.assertEqual(length, 40 + size * size * 4 + (size + 31) // 32 * 4 * size)


if __name__ == "__main__":
    unittest.main()
