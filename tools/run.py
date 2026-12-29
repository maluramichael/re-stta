"""Starts the game through stta.exe (rebuilt functions active), takes pictures of the game window only and ends it
(Windows).

    uv run --no-project python -I tools/run.py --name locale --shots 10,20 [--game-args nomovies] [--off all] [--original]

--off sets STTA_RE_OFF (comma list, all or @file for long lists), --original starts StarshipTroopers.exe directly without
rebuilt functions. Needs a game folder as in docs/testaufbau.md, the ISO mounted (drive "Troopers") only for --original
and --off: the rebuild starts without the CD (#3247).
"""
from __future__ import annotations

import argparse
import datetime
import os
import struct
import subprocess
import sys
import time
import zlib
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import machine

WM_CLOSE = 0x10
NOMOVE_NOZORDER_NOACTIVATE = 0x16
WINDOW_CLASS = "Starship Troopers"
# The game process: after the setup StarshipTroopers.orig (StarshipTroopers is then the starter without a window), in the
# image mode (--image) the host, a second stta.exe beside the starter.
GAME_PROCESSES = ("starshiptroopers.orig.exe", "starshiptroopers.exe", "stta.exe")
# Click sequence main menu > training > physical fitness > briefing > start > move order (docs/eingabe.md): the mission
# from about 60 s, the trooper walks from about 72 s.
MISSION_CLICKS = "380,445,400;112,318,1100;563,458,1700;156,474,2400;300,300,4000"


def png(bmp: bytes) -> bytes:
    """The 32 bit bottom-up BMP that the game writes (src/d3d/frame_dump.h) as an RGB PNG."""
    if bmp[:2] != b"BM":
        raise ValueError("not a BMP")
    offset = struct.unpack_from("<I", bmp, 10)[0]
    width, height, _, bits = struct.unpack_from("<iiHH", bmp, 18)
    if bits != 32 or width <= 0 or height <= 0 or len(bmp) < offset + width * height * 4:
        raise ValueError(f"unexpected BMP: {width}x{height}, {bits} bit, {len(bmp)} bytes")
    rows = bytearray()
    for y in range(height - 1, -1, -1):
        row = bmp[offset + y * width * 4:offset + (y + 1) * width * 4]
        rgb = bytearray(width * 3)
        rgb[0::3], rgb[1::3], rgb[2::3] = row[2::4], row[1::4], row[0::4]
        rows += b"\0" + rgb

    def chunk(kind: bytes, data: bytes) -> bytes:
        return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data))

    return (b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 2, 0, 0, 0))
            + chunk(b"IDAT", zlib.compress(bytes(rows), 9)) + chunk(b"IEND", b""))


class Windows:
    """The calls of user32 and kernel32 this tool needs."""

    def __init__(self):
        import ctypes
        from ctypes import wintypes as w
        self.c, self.w = ctypes, w
        self.user = ctypes.WinDLL("user32", use_last_error=True)
        self.kernel = ctypes.WinDLL("kernel32", use_last_error=True)
        self.enum_proc = ctypes.WINFUNCTYPE(w.BOOL, w.HWND, w.LPARAM)
        for function, result, arguments in (
                (self.user.EnumWindows, w.BOOL, [self.enum_proc, w.LPARAM]),
                (self.user.GetWindowThreadProcessId, w.DWORD, [w.HWND, ctypes.POINTER(w.DWORD)]),
                (self.user.IsWindowVisible, w.BOOL, [w.HWND]),
                (self.user.GetClassNameW, ctypes.c_int, [w.HWND, w.LPWSTR, ctypes.c_int]),
                (self.user.GetWindowRect, w.BOOL, [w.HWND, ctypes.POINTER(w.RECT)]),
                (self.user.GetClientRect, w.BOOL, [w.HWND, ctypes.POINTER(w.RECT)]),
                (self.user.ClientToScreen, w.BOOL, [w.HWND, ctypes.POINTER(w.POINT)]),
                (self.user.PostMessageW, w.BOOL, [w.HWND, w.UINT, w.WPARAM, w.LPARAM]),
                (self.user.GetForegroundWindow, w.HWND, []),
                (self.user.SetForegroundWindow, w.BOOL, [w.HWND]),
                (self.user.SetProcessDPIAware, w.BOOL, []),
                (self.user.SetWindowPos, w.BOOL, [w.HWND, w.HWND, ctypes.c_int, ctypes.c_int, ctypes.c_int,
                                                  ctypes.c_int, w.UINT]),
                (self.user.LockSetForegroundWindow, w.BOOL, [w.UINT]),
                (self.user.keybd_event, None, [w.BYTE, w.BYTE, w.DWORD, ctypes.c_size_t]),
                (self.kernel.OpenProcess, w.HANDLE, [w.DWORD, w.BOOL, w.DWORD]),
                (self.kernel.CloseHandle, w.BOOL, [w.HANDLE]),
                (self.kernel.GetProcessTimes, w.BOOL, [w.HANDLE] + [ctypes.POINTER(w.FILETIME)] * 4),
                (self.kernel.WaitForSingleObject, w.DWORD, [w.HANDLE, w.DWORD]),
                (self.kernel.GetExitCodeProcess, w.BOOL, [w.HANDLE, ctypes.POINTER(w.DWORD)]),
                (self.kernel.TerminateProcess, w.BOOL, [w.HANDLE, w.UINT]),
                (self.kernel.CreateToolhelp32Snapshot, w.HANDLE, [w.DWORD, w.DWORD]),
                (self.kernel.GetLogicalDrives, w.DWORD, []),
                (self.kernel.GetVolumeInformationW, w.BOOL, [w.LPCWSTR, w.LPWSTR, w.DWORD, ctypes.c_void_p,
                                                             ctypes.c_void_p, ctypes.c_void_p, ctypes.c_void_p,
                                                             w.DWORD]),
        ):
            function.restype, function.argtypes = result, arguments

    def volume_mounted(self, label: str) -> bool:
        drives = self.kernel.GetLogicalDrives()
        name = self.c.create_unicode_buffer(261)
        for n in range(26):
            if drives >> n & 1 and self.kernel.GetVolumeInformationW(f"{chr(65 + n)}:\\", name, 261, None, None, None,
                                                                     None, 0) and name.value.lower() == label.lower():
                return True
        return False

    def processes(self, names: tuple[str, ...]) -> list[tuple[int, str]]:
        """(pid, exe name) of the running processes with one of these names (lower case)."""
        c, w = self.c, self.w

        class Entry(c.Structure):
            _fields_ = [("dwSize", w.DWORD), ("cntUsage", w.DWORD), ("th32ProcessID", w.DWORD),
                        ("th32DefaultHeapID", c.c_size_t), ("th32ModuleID", w.DWORD), ("cntThreads", w.DWORD),
                        ("th32ParentProcessID", w.DWORD), ("pcPriClassBase", c.c_long), ("dwFlags", w.DWORD),
                        ("szExeFile", w.WCHAR * 260)]

        snapshot = self.kernel.CreateToolhelp32Snapshot(2, 0)  # processes
        entry = Entry(dwSize=c.sizeof(Entry))
        found = []
        more = self.kernel.Process32FirstW(c.c_void_p(snapshot), c.byref(entry))
        while more:
            if entry.szExeFile.lower() in names:
                found.append((entry.th32ProcessID, entry.szExeFile.lower()))
            more = self.kernel.Process32NextW(c.c_void_p(snapshot), c.byref(entry))
        self.kernel.CloseHandle(snapshot)
        return found

    def open(self, pid: int) -> int | None:
        # terminate, synchronize, query limited information
        return self.kernel.OpenProcess(0x0001 | 0x00100000 | 0x1000, False, pid) or None

    def started(self, handle: int) -> float:
        """Creation time of the process as a Unix time."""
        times = [self.w.FILETIME() for _ in range(4)]
        self.kernel.GetProcessTimes(handle, *map(self.c.byref, times))
        return (times[0].dwHighDateTime << 32 | times[0].dwLowDateTime) / 1e7 - 11644473600

    def exited(self, handle: int, milliseconds: int = 0) -> bool:
        return self.kernel.WaitForSingleObject(handle, milliseconds) == 0

    def exit_code(self, handle: int) -> int:
        code = self.w.DWORD()
        self.kernel.GetExitCodeProcess(handle, self.c.byref(code))
        return self.c.c_int32(code.value).value

    def window(self, pid: int) -> int | None:
        found = []
        name = self.c.create_unicode_buffer(64)

        def visit(handle, _):
            owner = self.w.DWORD()
            self.user.GetWindowThreadProcessId(handle, self.c.byref(owner))
            self.user.GetClassNameW(handle, name, 64)
            if owner.value == pid and self.user.IsWindowVisible(handle) and name.value == WINDOW_CLASS:
                found.append(handle)
                return False
            return True

        self.user.EnumWindows(self.enum_proc(visit), 0)
        return found[0] if found else None

    def front(self, handle: int | None) -> None:
        # Windows lets only the foreground process move the focus; a simulated Alt key lifts that lock.
        if not handle or self.user.GetForegroundWindow() == handle:
            return
        self.user.keybd_event(0x12, 0, 0, 0)
        self.user.keybd_event(0x12, 0, 2, 0)
        self.user.SetForegroundWindow(handle)

    def alt_tab(self) -> None:
        # Alt+Tab as by hand: hold Alt, type Tab, release Alt (the game sees the keys through DirectInput).
        for key, scan, flags, pause in ((0x12, 0x38, 0, 0.15), (0x09, 0x0F, 0, 0.15), (0x09, 0x0F, 2, 0.3),
                                        (0x12, 0x38, 2, 0)):
            self.user.keybd_event(key, scan, flags, 0)
            time.sleep(pause)


def environment(o: argparse.Namespace, pictures: Path) -> dict[str, str]:
    """The environment of the game. An empty value removes the variable, a variable left out stays as the caller has
    it."""
    wanted = {
        "STTA_RE_OFF": o.off,
        # The game writes the pictures itself from its back buffer (src/d3d/frame_dump.h, playbook section 24).
        "STTA_RE_SHOTS": o.shots,
        "STTA_RE_SHOT_PATH": str(pictures / o.name),
        "STTA_IMAGE": "0" if o.hook or o.off or o.poison else "1" if o.image else "",
        "STTA_RE_POISON": str(Path(o.poison).resolve(strict=True)) if o.poison else "",
        "STTA_RE_KEYS": o.keys,
        "STTA_RE_MOUSE": o.mouse,
        # Default: background mode (window without activation, the game counts as active), so no focus is taken.
        "STTA_RE_BACKGROUND": "" if o.focus else "1",
    }
    if o.mission:
        wanted["STTA_RE_CLICK"] = os.environ.get("STTA_RE_CLICK_MISSION") or MISSION_CLICKS
    result = {**os.environ, **wanted}
    return {name: value for name, value in result.items() if value}


def parse(argv: list[str] | None = None) -> argparse.Namespace:
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("--name", required=True)
    p.add_argument("--dir", default="", help="game folder, else STTA_GAME_DIR or .local/paths.env")
    p.add_argument("--launcher", default="stta.exe", help="after the setup (docs/archiv/installer-hook-nachbau.md): "
                   "StarshipTroopers.exe, the game then runs as StarshipTroopers.orig.exe")
    p.add_argument("--shots", default="10", help="seconds, comma list")
    p.add_argument("--game-args", default="nomovies")
    p.add_argument("--off", default="")
    p.add_argument("--original", action="store_true")
    p.add_argument("--close", action="store_true", help="WM_CLOSE at the end and wait for a clean exit")
    p.add_argument("--focus", action="store_true", help="keep the game window in front instead of the background mode "
                   "(takes the focus from the user)")
    p.add_argument("--mission", action="store_true", help="test clicks into the first training mission (STTA_RE_CLICK)")
    p.add_argument("--poison", default="", help="STTA_RE_POISON: list of bodies (like work/bodies.txt), bodies of "
                   "replaced functions filled with 0xCC")
    p.add_argument("--image", action="store_true", help="force the own image (STTA_IMAGE=1); without it the image is "
                   "used when stta-image.bin is there (stta.exe --make-image)")
    p.add_argument("--hook", action="store_true", help="force the hook mode in the original exe (STTA_IMAGE=0), --off "
                   "and --poison do that themselves")
    p.add_argument("--mouse", default="", help="STTA_RE_MOUSE: raw motion, dx,dy,frame,frames[,buttons] "
                   "(src/re/game/input.cpp, #3316)")
    p.add_argument("--keys", default="", help="STTA_RE_KEYS: keys in the background, dik,frame[,frames][;...]")
    p.add_argument("--resize", default="", help="'second=WxH': set the window to this outer size then, without "
                   "activation (#3311)")
    p.add_argument("--alt-tab", default="", help="seconds (comma list): real Alt+Tab there, focus back after 3 s, needs "
                   "--focus")
    p.add_argument("--out-dir", default=str(Path.home() / ".claude/screenshots/re-stta"))
    return p.parse_args(argv)


def main(argv: list[str] | None = None) -> None:
    o = parse(argv)
    machine.require_windows("the original game")
    folder = o.dir or machine.local_path("STTA_GAME_DIR")
    if not folder:
        sys.exit("no game folder: pass --dir, or set STTA_GAME_DIR or .local/paths.env")
    folder = Path(folder).resolve()
    win = Windows()
    win.user.SetProcessDPIAware()  # else at 150 % only 2/3 of the (DPI aware) game window is measured
    # Pictures are evidence: every run writes into a new folder and overwrites nothing.
    now = datetime.datetime.now()
    pictures = Path(o.out_dir).resolve() / f"lauf-{now:%Y%m%d-%H%M%S}-{now.microsecond // 1000:03}"
    pictures.mkdir(parents=True, exist_ok=True)
    if (o.original or o.off) and not win.volume_mounted("Troopers"):
        sys.exit('ISO not mounted (drive "Troopers" is missing)')
    env = environment(o, pictures)
    for name in ("stta-re.log", "btlog.log"):
        (folder / name).unlink(missing_ok=True)
    exe = folder / ("StarshipTroopers.exe" if o.original else o.launcher)
    seconds = [int(s) for s in o.shots.split(",")]
    resize_at = int(o.resize.split("=")[0]) if o.resize else 0
    alt_left = [int(s) for s in o.alt_tab.split(",") if s]

    handles: dict[int, int] = {}
    launcher = None
    start = time.time()

    def elapsed() -> float:
        return time.time() - start

    def find_game() -> tuple[int, int] | None:
        """(pid, handle) of the game: of the processes started by this run the one with the window, then the .orig."""
        found = []
        for pid, name in win.processes(GAME_PROCESSES):
            if pid == launcher.pid or not (handle := handles.get(pid) or win.open(pid)):
                continue
            handles[pid] = handle
            if win.started(handle) >= start - 1 and not win.exited(handle):
                found.append((not win.window(pid), name != GAME_PROCESSES[0], pid, handle))
        return min(found)[2:] if found else None

    # Background mode: forbid other processes to take the focus (Windows lifts that itself on Alt or a click).
    if not o.focus:
        win.user.LockSetForegroundWindow(1)
    game = None
    stole = False
    try:
        launcher = subprocess.Popen(f'"{exe}" {o.game_args}', cwd=folder, env=env, stdin=subprocess.DEVNULL,
                                    stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        for second in seconds:
            # Keep the game window in front: without focus the game does not draw on after a screen change (#3159).
            while elapsed() < second:
                found = find_game()
                if alt_left and elapsed() >= alt_left[0]:
                    print(f"Alt-Tab after {alt_left.pop(0)} s: focus away for 3 s")
                    win.alt_tab()
                    time.sleep(3)
                if resize_at and found and elapsed() >= resize_at:
                    size = o.resize.split("=")[1].split("x")
                    win.user.SetWindowPos(win.window(found[0]), None, 0, 0, int(size[0]), int(size[1]),
                                          NOMOVE_NOZORDER_NOACTIVATE)
                    print(f"window set to {'x'.join(size)} after {resize_at} s")
                    resize_at = 0
                if found and o.focus:
                    win.front(win.window(found[0]))
                if found and not o.focus and not stole and (window := win.window(found[0])) and \
                        win.user.GetForegroundWindow() == window:
                    stole = True
                    print(f"WARNING: the game window got the focus (after {elapsed():.0f} s)")
                time.sleep(0.25)
            game = find_game()
            if not game:
                print(f"after {second}s: no game process (launcher exit code: {launcher.poll()})")
                break
            window = win.window(game[0])
            if not window:
                print(f"after {second}s: no game window")
                continue
            outer = win.w.RECT()
            win.user.GetWindowRect(window, win.c.byref(outer))
            # Never from the screen and never from the window: the picture comes from the game itself (section 24).
            raw = pictures / f"{o.name}-{second}s.bmp"
            for _ in range(20):
                if raw.exists():
                    break
                time.sleep(0.25)
            if raw.exists() and raw.stat().st_mtime >= start:
                time.sleep(0.2)
                picture = raw.with_suffix(".png")
                picture.write_bytes(png(raw.read_bytes()))
                raw.unlink()  # the same picture lies beside it as a PNG, without loss
                print(f"screenshot {picture}")
            else:
                print(f"after {second}s: no picture from the game")
            client, origin = win.w.RECT(), win.w.POINT()
            win.user.GetClientRect(window, win.c.byref(client))
            win.user.ClientToScreen(window, win.c.byref(origin))
            print(f"window {outer.left} {outer.top} {outer.right} {outer.bottom} client {origin.x - outer.left} "
                  f"{origin.y - outer.top} {client.right} {client.bottom} after {second}s")  # relative to the picture
        if o.close and game and not win.exited(game[1]):
            win.user.PostMessageW(win.window(game[0]), WM_CLOSE, 0, 0)
            print(f"ended cleanly, exit code {win.exit_code(game[1])}" if win.exited(game[1], 15000)
                  else "WM_CLOSE: not ended after 15 s")
    finally:
        # Only processes this run found by their start time, by their own handle.
        if game and not win.exited(game[1]):
            win.kernel.TerminateProcess(game[1], 1)
        for handle in handles.values():
            win.kernel.CloseHandle(handle)
        if not o.focus:
            win.user.LockSetForegroundWindow(2)
    time.sleep(0.5)
    for name in ("stta-re.log", "btlog.log"):
        if (folder / name).is_file():
            print(f"--- {name}")
            print((folder / name).read_text(encoding="utf-8", errors="replace"), end="")


if __name__ == "__main__":
    main()
