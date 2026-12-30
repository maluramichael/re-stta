"""Records the mission half of tests/playthrough/07_c1m7.route (RST-5642).

A route is a fixed list of player inputs, and C1M7 is too long a fight to write one by hand. This driver plays the mission
once, deciding by what the program knows (where the bugs are), and keeps only the inputs: moves, attack clicks on the
bug, camera drags, squad keys and waits. With the same seed the engine answers the same inputs the same way, so the
recording wins again. Run it again when a change in the engine breaks the route.

The engine is told to take its commands from a file as they come (RESTTA_FOLLOW, engine/app/debug_console.h), after the
briefing of the route:

    uv run --no-project python -I tools/record_c1m7.py --exe <restta> --data <game folder>

It plays the route from the main menu. `--state <06_c1m6.plt>` (autopilot/seed-N/ of a green tools/autopilot.py run with the
same build) enters at the section instead, that is the same run and saves a minute.

The route is rewritten only when the run wins. `--near` is the knob to try when it does not (16 to 30; 17, 18 and 19 won on 2026-12-26).
"""
import argparse
import math
import pathlib
import re
import shutil
import subprocess
import sys
import time

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))  # -I leaves the script's folder out
import autopilot  # noqa: E402
from gen_c1m7_sieg import DESILVA, RETREAT, ROUTE, ZONES  # noqa: E402

ROOT = pathlib.Path(__file__).resolve().parent.parent
PLAYTHROUGH = ROOT / "tests" / "playthrough"
ROUTE_FILE = "07_c1m7.route"
BEGIN = "# >>> mission, recorded by tools/record_c1m7.py"
END = "# <<< mission"
# Answers to these change nothing, so a route leaves them out.
QUERIES = {"echo", "nearest", "objectives", "state", "team", "unit", "weapons"}
SPIT_RANGE_M = 60  # a spit bug this close to the squad gets a salvo (the launchers cannot fire under 30 m)
TANKER_FLAME_M = 40  # closer than this the tanker's flame (25 m, spread 3 m) reaches the squad
CLOSE_M = 10  # a bug further than this is walked at, a closer one is fought standing
FIRING_SPOT = "900,1085"  # sees the plateau of the two spit bug zones, which no path reaches
DEPOT = ("1060.5,276.4", "1056.0,281.0", "1063.0,272.0")  # ammo dump: it only fills who stands next to it
HOME = ("883,958", "1033,899", "1076,863", "1149,808", "1210,827", "1271,849")  # the squad's way to the pickup zone
DESILVA_WAY = ("929,258", "1029,375", "1014,521", "987,680") + HOME


class Lost(Exception):
    pass


def point(x, y):
    return f"{x:.1f},{y:.1f}"


class Game:
    """One engine run that takes its script from a file while it runs."""

    def __init__(self, args, work, route_file=ROUTE_FILE, mission="C1M7", state=None):
        """state: a kept save before the section (autopilot/seed-N/*.plt), then the run enters there (-autopilot-from)."""
        self.mission = mission
        section = route_file[:2]
        shutil.rmtree(work, ignore_errors=True)
        (work / "home").mkdir(parents=True)
        shutil.copytree(PLAYTHROUGH, work / "routes", ignore=shutil.ignore_patterns("training"))
        route = work / "routes" / route_file
        route.write_text(route.read_text(encoding="utf-8").split(">>> mission")[0] + "\n", encoding="utf-8", newline="\n")
        exe = work / "home" / "restta.exe"  # a copy: restta.log lies beside the exe, parallel runs need their own
        shutil.copy(args.exe, exe)
        self.log_file = exe.with_name("restta.log")
        self.follow = work / "home" / "follow.txt"
        self.follow.write_text("", encoding="utf-8")
        self.out = work / "home" / "debug_out.txt"
        # The very start line of tools/autopilot.py: another window size already gives another run.
        ini = work / "home" / "restta.ini"
        ini.write_text("[Display]\nWidth=640\nHeight=480\n", encoding="utf-8")
        options = autopilot.Options(str(exe), str(args.data), str(work / "routes"), work, to=section)
        if state:
            saves = work / "home" / "autopilot" / f"seed-{args.seed}"
            saves.mkdir(parents=True)
            shutil.copy(state, saves / state.name)
            options.from_ = section
        cmd = autopilot.build_command(options.exe, options.data, options.script, args.seed, str(ini), options)
        env = dict(autopilot.build_env(options, str(work / "home")), RESTTA_FOLLOW=str(self.follow))
        self.proc = subprocess.Popen(cmd, cwd=work / "home", env=env)
        self.deadline = time.monotonic() + args.limit_s
        self.offset = 0
        self.sent = 0
        self.record = []

    def run(self, *lines):
        """Send the lines, wait until they ran, return their output."""
        self.sent += 1
        mark = f"mark-{self.sent}"
        with self.follow.open("a", encoding="utf-8", newline="\n") as f:
            f.write("".join(x + "\n" for x in lines) + f"echo {mark}\n")
        inputs = [x for x in lines if x.split()[0] not in QUERIES]
        while True:
            exited = self.proc.poll() is not None
            got = b""
            if self.out.exists():
                with self.out.open("rb") as f:
                    f.seek(self.offset)
                    got = f.read()
            end = got.find(f"\n{mark}".encode())
            if end >= 0 and got.find(b"\n", end + 1) >= 0:
                self.offset += got.find(b"\n", end + 1) + 1
                out = got[:end].decode("utf-8", "replace")
                self.keep(inputs, out.splitlines())
                return out
            if exited or time.monotonic() > self.deadline:
                raise Lost(f"engine ended or time is up (exit {self.proc.poll()})")
            time.sleep(0.002)

    def keep(self, inputs, out):
        """A failed input (a click beside the picture) did nothing but cost its tick: record a wait instead."""
        for i, row in enumerate(out):
            if row.startswith("FEHLER"):
                bad = next(r for r in reversed(out[:i]) if r.startswith("> [")).split("] ", 1)[1]
                if bad in inputs:
                    inputs[inputs.index(bad)] = "waitticks 1"
        self.record += inputs

    def logged(self, text):
        log = self.log_file.read_text(encoding="utf-8", errors="replace")
        return text in log[log.rfind(f"Einsatz geladen: {self.mission}"):]  # the earlier missions of the run log the same lines

    def close(self):
        if self.proc.poll() is None:
            self.proc.kill()
            self.proc.wait(30)


class Player:
    def __init__(self, game, near):
        self.g = game
        self.near = near  # m: a bug this close stops the march
        self.group = "select team"  # who marches: everybody, after the rescue squad 1 (without DeSilva)
        self.centre = None  # centre of the marching soldiers
        self.salvos = set()

    def q(self, *lines):
        return self.g.run(*lines)

    def status(self):
        out = self.q("objectives", "team")
        st = dict(re.findall(r"^([a-z0-9_]+): (.*)$", out, re.M))
        st["soldiers"] = {int(i): (float(x), float(y)) for i, x, y, hp in re.findall(
            r"soldat: unit:(\d+) lage=([-\d.]+),([-\d.]+),[-\d.]+ gesundheit=([\d.]+)/", out) if float(hp) > 0}
        if st.get("ausgang", "läuft") not in ("läuft", "gewonnen"):
            raise Lost(f"{st.get('grund')} after {st.get('zeit')} s")
        # The lieutenant (85) is left out, and DeSilva (99) once they stay behind.
        goers = [v for i, v in st["soldiers"].items() if i != 85 and (i != 99 or self.group == "select team")]
        if goers and self.group != "key 2":
            self.centre = (sum(x for x, _ in goers) / len(goers), sum(y for _, y in goers) / len(goers))
        return st

    def do(self, *lines):
        """Inputs, once the mission takes them (dialogues and cameras hold them)."""
        for _ in range(600):
            if "eingabe_frei: ja" in self.q("state"):
                return self.q(*lines)
            self.q("waitticks 15")
        raise Lost("input stays locked")

    def target(self, kind, radius, frm=None):
        """(id, distance, (x, y, z)) of the nearest enemy within radius of frm (default: the squad), else None."""
        frm = frm or (point(*self.centre) if self.centre else "")
        out = self.q(f"nearest {kind} {frm} {radius}".replace("  ", " "))
        if "innerhalb: ja" not in out:
            return None
        pos = tuple(map(float, re.search(r"lage: ([-\d.]+),([-\d.]+),([-\d.]+)", out).groups()))
        return (int(re.search(r"kennung: (\d+)", out)[1]), float(re.search(r"abstand: ([\d.]+)", out)[1]), pos)

    def turn_to(self, pos):
        """Turn and tilt the camera (right drag, about 0.01 rad per pixel) until the target is in the picture."""
        for _ in range(4):
            cam = self.q("state")
            x, y = map(float, re.search(r"kamera: ziel=\(([-\d.]+), ([-\d.]+)", cam).groups())
            yaw = float(re.search(r"gieren=([-\d.]+)", cam)[1])
            pitch = float(re.search(r"nicken=([-\d.]+)", cam)[1])
            turn = (math.atan2(pos[0] - x, -(pos[1] - y)) - yaw + math.pi) % (2 * math.pi) - math.pi
            flat = 0.12 if math.hypot(pos[0] - x, pos[1] - y) > 70 else 0.5  # far targets need a flat view
            dx = max(-300, min(300, round(-turn * 100))) if abs(turn) >= 0.3 else 0
            dy = round((flat - pitch) * 100) if abs(flat - pitch) >= 0.08 else 0
            if not dx and not dy:
                return
            self.do(f"drag 320,240 {320 + dx},{240 + dy} right 10")

    def shoot(self, foe):
        """The launchers (select special) get the bug clicked, like a player does it."""
        self.turn_to(foe[2])
        x, y, z = foe[2]
        out = self.do("select special", f"click world:{x:.1f},{y:.1f},{z + 1:.1f}", "team")
        if "FEHLER" not in out and not re.search(rf"ziel={foe[0]}\b", out):
            self.do("order stop")  # the click hit the ground: they would walk to the bug

    def fight_round(self, goal):
        """One decision: a salvo at a far spit bug, close in on a near bug, else march on. True when marched."""
        foe = self.target("type:24", SPIT_RANGE_M)
        if foe and foe[1] >= 31 and foe[0] not in self.salvos:
            self.salvos.add(foe[0])
            self.shoot(foe)
            self.q("waitticks 120")
            self.do(self.group, "order stop", "waitticks 60")
            return False
        bug = self.target("fighter", self.near)
        if bug:
            if bug[1] > CLOSE_M:
                self.do(self.group, f"order move {point(*bug[2][:2])}", "waitticks 20")
            else:
                self.do(self.group, "order stop", "waitticks 20")
            return False
        self.do(self.group, f"order move {goal}", "waitticks 15")
        return True

    def leg(self, goal, ticks):
        px, py = map(float, goal.split(","))
        self.do(self.group, f"order move {goal}")
        marched, limit = 0, math.ceil(ticks / 15) + 12
        for _ in range(limit * 4):
            self.status()
            if math.dist(self.centre, (px, py)) < 12 and not self.target("fighter", self.near):
                break
            marched += self.fight_round(goal)
            if marched >= limit:
                break

    def wait_log(self, text):
        for _ in range(300):
            if self.g.logged(text):
                return
            self.status()
            foe = self.target("fighter", self.near)
            if foe:
                self.shoot(foe)
            self.q("waitticks 30")
        raise Lost(f"never logged: {text}")

    def tanker(self):
        """SS5: the launchers trigger the tanker, pull back and shoot; its flame must not reach the squad."""
        self.do("select team", "order stop")
        for n in range(300):
            if n % 30 == 0:
                self.do("select special" if n < 150 else "select team", "order move 505.5,501.0")
            if self.target("type:25", 150):
                break
            self.status()
            self.q("waitticks 10")
        self.do("select special", "order move 452.0,506.0")
        for _ in range(400):
            self.status()
            foe = self.target("type:25", 250)
            if not foe:
                return
            if self.target("type:25", TANKER_FLAME_M):
                self.do("select team", f"order move {RETREAT}")
            elif self.target("type:25", 150):
                self.shoot(foe)
            self.q("waitticks 10")

    def leave_desilva(self):
        """DeSilva alone (clicked) becomes squad 2, everybody else goes on as squad 1 (stored before the rescue)."""
        out = self.q("unit 99")
        x, y, z = map(float, re.search(r"lage: ([-\d.]+),([-\d.]+),([-\d.]+)", out).groups())
        self.turn_to((x, y, z))
        self.do(f"click world:{x:.1f},{y:.1f},{z + 0.9:.1f}", "key Alt+2")
        self.group = "key 1"

    def spit_bugs(self):
        """Trigger the attack on Sigma 5, then kill what is left in the two zones from the firing spot."""
        self.do(self.group, "order stop")
        for _ in range(15):
            foe = self.target("type:24", 45, "875,1053")
            if foe:
                self.shoot(foe)
            self.q("waitticks 90")
        self.do(self.group, "order move 875,1053")
        for _ in range(200):
            self.status()
            if self.g.logged("Spitters attacking Sigma5 triggered"):
                break
            foe = self.target("fighter", self.near)
            if foe:
                self.shoot(foe)
                self.q("waitticks 20")
            else:
                self.do(self.group, "order move 875,1053", "waitticks 30")
        self.do(self.group, "order move 883,958", "waitticks 600")
        self.do("select special", f"order move {FIRING_SPOT}", "waitticks 900")
        for _ in range(40):
            self.status()
            if self.g.logged("Haul the brain away"):
                return
            found = [self.target("type:24", 70, FIRING_SPOT)] + [self.target("type:24", 40, z) for z in ZONES]
            foe = next((f for f in found if f), None)
            if foe:
                self.shoot(foe)
                self.q("waitticks 240")
            else:
                self.q("waitticks 90")
        raise Lost("spit bugs left in the zones")

    def walk_desilva(self, goal):
        px, py = map(float, goal.split(","))
        for i in range(40):
            st = self.status()
            if 99 not in st["soldiers"] or math.dist(st["soldiers"][99], (px, py)) < 6:
                return
            if i % 4 == 0:
                self.do("key 2", f"order move {goal}")
            self.q("waitticks 30")

    def go_home(self):
        self.wait_log("Haul the brain away")
        self.wait_log("End dialog C1M7_Dialogue_SS8")
        for goal in HOME:
            self.leg(goal, 600)
        self.group = "key 2"
        self.do("key 2", "order behaviour stealth")
        for goal in DESILVA_WAY:
            self.walk_desilva(goal)
        for i in range(200):
            if self.g.logged("Missionssteuerung: Ausgang gewonnen"):
                return
            if i % 20 == 0:
                self.do("select team", "order move 1271,849")
            self.q("waitticks 60")
        raise Lost("not everybody aboard")

    def play(self):
        self.status()
        self.do("select team", "order behaviour aggressive")
        for item in ROUTE:  # the waypoints and events of the debug script
            if item == "CLEAR":
                print("spit bug zones", flush=True)
                self.spit_bugs()
                print("way home", flush=True)
                self.go_home()
                return
            if isinstance(item, tuple):
                sel, goal, ticks = item
                if sel == DESILVA:
                    continue
                if goal == "727,392":  # the last leg before DeSilva: squad 1 is everybody who goes on
                    self.do("select team", "key Alt+1")
                if goal == "1029,375":
                    self.leg(DEPOT[0].strip(), 200)
                    for spot in DEPOT:
                        self.do("select special", f"order move {spot}", "waitticks 200")
                self.leg(goal, ticks)
            elif item == 'waitfor log "Tanker triggered" 3000':
                print("tanker", flush=True)
                self.tanker()
            elif item == 'waitfor log "(pSSTask=00000002)" 3000':
                self.wait_log("(pSSTask=00000002)")
                self.leave_desilva()
            elif item.startswith("waitfor log") and "non-passive" not in item and "Spitters" not in item:
                self.wait_log(item.split('"')[1])


def verb(line):
    """A debug command as the route verb with the same effect."""
    word, _, rest = line.partition(" ")
    if word in ("waitticks", "select", "click", "drag"):
        return line
    if word == "key":
        m = re.fullmatch(r"(Alt\+)?([1-9])", rest)
        return f"squad {'store' if m[1] else 'select'} {m[2]}"
    what, _, arg = rest.partition(" ")
    assert word == "order" and what in ("move", "stop", "behaviour"), line
    return f"{what} {arg}".strip()


def route_lines(record):
    out = []
    for line in map(verb, record):
        if line.startswith("waitticks ") and out and out[-1].startswith("waitticks "):
            out[-1] = f"waitticks {int(out[-1].split()[1]) + int(line.split()[1])}"
        else:
            out.append(line)
    return out


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--exe", type=pathlib.Path, default=ROOT / "build" / "Release" / "restta.exe")
    ap.add_argument("--data", type=pathlib.Path, required=True, help="game folder")
    ap.add_argument("--seed", type=int, default=1)
    ap.add_argument("--near", type=int, default=20)
    ap.add_argument("--limit-s", type=int, default=1500, help="the engine is ended after this many seconds")
    ap.add_argument("--state", type=pathlib.Path, help="enter at the section with this kept save")
    args = ap.parse_args()
    args.exe, args.data = args.exe.resolve(), args.data.resolve()
    work = ROOT / "work" / f"record-{args.seed}-{args.near}"
    game = Game(args, work, state=args.state.resolve() if args.state else None)
    try:
        Player(game, args.near).play()
    except Lost as e:
        print(f"lost: {e}")
        return 1
    finally:
        game.close()
    target = PLAYTHROUGH / ROUTE_FILE
    head, _, rest = target.read_text(encoding="utf-8").partition(BEGIN)
    tail = rest.partition(END)[2]
    body = "\n".join([BEGIN, *route_lines(game.record), END])
    target.write_text(head + body + tail, encoding="utf-8", newline="\n")
    print(f"won, {target.name} rewritten")
    return 0


if __name__ == "__main__":
    sys.exit(main())
