"""Records the mission half of tests/playthrough/08_c2m1.route (RST-5644), like tools/record_c1m7.py for C1M7.

The driver plays C2M1 once with what the program knows and keeps only the player's inputs. Order of the original's
walkthroughs: west over the ice bridge to the ammo dump (tanker), melt the three solar generators with the flame
thrower, open the middle door, Bishop to the main gate, hold 180 s, Bishop back, leave, retrieval.

    uv run --no-project python -I tools/record_c2m1.py --exe <restta> --data <game folder>

It plays the route from the main menu. `--state <07_c1m7.plt>` enters at the section instead, that is the same run.
`--stop <stage>` ends after a stage and writes nothing.
"""
import argparse
import math
import pathlib
import re
import sys

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))  # -I leaves the script's folder out
import record_c1m7 as c1  # noqa: E402
from record_c1m7 import Lost, point  # noqa: E402

ROOT = c1.ROOT
ROUTE_FILE = "08_c2m1.route"
END = "# <<< mission"
c1.QUERIES.add("retrieval")
LEADER, BISHOP = 89, 106
MEDICS = (101, 102)
TANKER, BOMBER = 25, 17
MOUNDS = (17, 14, 63)
DOOR = 109  # DoorPoint2, the middle door


class Player(c1.Player):
    def __init__(self, game, args):
        super().__init__(game, args.near)
        self.args = args
        self.stage = "start"
        self.trail = False  # the lieutenant walks to where the others were, not in front of them
        # Way back: a move without formation keeps each soldier's offset to the lieutenant, and a target off the
        # nav mesh drives that soldier into a wall for good (RST-6220). Formation 0 keeps the targets at the point.
        self.formation = ""

    def status(self):
        out = self.q("objectives", "team")
        st = dict(re.findall(r"^([^\s:]+): (.*?)\r?$", out, re.M))
        st["soldiers"] = {int(i): (float(x), float(y), float(hp)) for i, x, y, hp in re.findall(
            r"soldat: unit:(\d+) lage=([-\d.]+),([-\d.]+),[-\d.]+ gesundheit=([\d.]+)/", out) if float(hp) > 0}
        if st.get("ausgang", "läuft") not in ("läuft", "gewonnen"):
            raise Lost(f"{st.get('grund')} after {st.get('zeit')} s")
        goers = [v for i, v in st["soldiers"].items() if i not in (LEADER, BISHOP)]
        if goers:
            self.centre = (sum(v[0] for v in goers) / len(goers), sum(v[1] for v in goers) / len(goers))
        return st

    def note(self, text):
        st = self.status()
        hp = " ".join(f"{i}:{v[2]:.0f}" for i, v in st["soldiers"].items())
        print(f"[{st.get('zeit')} s] {text} | centre {point(*self.centre)} state {st.get('c2m1_zustand')} "
              f"mounds {st.get('c2m1_h\u00fcgel')} alive {len(st['soldiers'])} | {hp}", flush=True)

    def unit(self, uid):
        """(health, (x, y, z)) of a unit."""
        out = self.q(f"unit {uid}")
        hp = float(re.search(r"gesundheit: ([\d.]+)/", out)[1])
        return hp, tuple(map(float, re.search(r"lage: ([-\d.]+),([-\d.]+),([-\d.]+)", out).groups()))

    def click_on(self, sel, pos, lift=1.0, *then):
        self.turn_to(pos)
        x, y, z = pos
        return self.do(sel, f"click world:{x:.1f},{y:.1f},{z + lift:.1f}", *then)

    def move(self, goal):
        self.do("select team", f"order move {goal}{self.formation}")

    def follow(self, st):
        """The lieutenant keeps about 20 m behind: walks to the squad when further off, stops when close."""
        leader = st["soldiers"][LEADER]
        away = math.dist(leader[:2], self.centre)
        if away > 24:
            self.do("select leader", f"order move {point(*self.centre)}")
        elif away < 14:
            self.do("select leader", "order stop")

    def heal(self, uid, want):
        """A medic treats a soldier up to want health. The HUD offers Heal only for the medic on its own, so one is
        clicked first, then key H and a click on the patient."""
        for n in range(8):
            st = self.status()
            medic = next((m for m in MEDICS if m in st["soldiers"]), None)
            if medic is None:
                break
            hp, pos = self.unit(uid)
            if hp <= 0 or hp >= want:
                break
            if not self.fight():
                self.q("waitticks 60")
                continue
            self.click_on("waitticks 1", self.unit(medic)[1], 0.9)
            self.turn_to(pos)
            self.do("key H", f"click world:{pos[0]:.1f},{pos[1]:.1f},{pos[2] + 1:.1f}", "waitticks 150")
        self.note(f"healed {uid}: {self.unit(uid)[0]:.0f}")

    def fall_back(self, pos, metres=25):
        """The squad walks away from pos."""
        cx, cy = self.centre
        d = math.hypot(cx - pos[0], cy - pos[1]) or 1
        self.move(point(cx + (cx - pos[0]) / d * metres, cy + (cy - pos[1]) / d * metres))

    def fight(self):
        """One look around. True when nobody is near enough to stop for."""
        tanker = self.target(f"type:{TANKER}", 130)
        if tanker:
            self.shoot(tanker)
            if tanker[1] < 35:
                self.fall_back(tanker[2])
            self.q("waitticks 60")
            return False
        # A cherry bomber blows up some seconds after it dies: shot from afar, never walked at.
        bomber = self.target(f"type:{BOMBER}", 55)
        if bomber:
            if bomber[1] < 22:
                self.fall_back(bomber[2])
                self.q("waitticks 45")
            else:
                self.do("select team", "order stop")
                self.click_on("select special", bomber[2], 1.0, "waitticks 20", "order stop", "waitticks 10")
            return False
        if self.target("fighter", self.near):
            self.do("select team", "order stop", "waitticks 30")
            return False
        return True

    def march(self, goal, radius=14, limit=240):
        """March to the goal, fighting on the way."""
        px, py = map(float, goal.split(","))
        self.move(goal)
        stuck, last = 0, None
        for n in range(limit):
            st = self.status()
            if math.dist(self.centre, (px, py)) < radius and not self.target("fighter", self.near):
                return
            if self.trail and n % 3 == 2:
                self.follow(st)
            if self.fight():
                if n % 4 == 0:
                    self.move(goal)
                self.q("waitticks 30")
                stuck = stuck + 1 if last and math.dist(self.centre, last) < 0.5 else 0
                last = self.centre
                if stuck > 20:
                    break
        self.note(f"march to {goal} ended short")

    def clear(self, kind, radius, frm, limit=60):
        for _ in range(limit):
            self.status()
            foe = self.target(kind, radius, frm)
            if not foe:
                return True
            self.shoot(foe)
            self.q("waitticks 90")
        return False

    def stage_bridge(self):
        self.do("select team", "order behaviour aggressive")
        self.march("760,180")
        self.note("LZ warriors passed")
        self.march("560,260")
        self.note("near the bombers")
        self.march("430,440", radius=20)
        self.note("at the bridge")
        self.clear("bughole", 80, "421,521")
        self.march("377,494")
        self.note("ammo dump 1")
        self.heal(LEADER, 135)

    def stage_mounds(self):
        self.march("148.8,703.4", radius=10, limit=500)
        self.note("SS2")
        self.march("280,838", radius=10)
        self.note("generators")
        for uid in MOUNDS:
            for n in range(60):
                self.status()
                hp, pos = self.unit(uid)
                if hp <= 0:
                    break
                if not self.fight():
                    continue
                if n % 6 == 0:
                    self.click_on("select leader", pos, (2.0, 1.0, 3.0, 0.5)[n // 6 % 4])  # something may cover one spot
                self.q("waitticks 45")
            self.note(f"mound {uid}: {self.unit(uid)[0]:.0f}")
            if self.unit(uid)[0] > 0:
                raise Lost(f"mound {uid} still stands")

    def stage_door(self):
        # The launchers are empty by now, and the tankers on the way out need rockets (RST-6191).
        self.march("377,494", limit=300)
        self.note("ammo dump 1 again")
        self.march("351,890", radius=12, limit=300)
        self.note("middle door")
        for _ in range(5):
            self.click_on("select team", self.unit(DOOR)[1], 1.5, "waitticks 60")
            if self.status()["c2m1_tore"] != "0 0 0 0 (bedienbar 1 1 1)":
                break
        self.note(f"door {self.status()['c2m1_tore']}")
        self.march("205.7,1040", radius=10, limit=300)
        self.note("main gate")

    def bishop_to(self, goal):
        """Bishop alone (clicked) walks there."""
        _, pos = self.unit(BISHOP)
        self.click_on("waitticks 1", pos, 0.9, f"order move {goal}")

    def hold(self, post, until, limit=900):
        px, py = map(float, post.split(","))
        for n in range(limit):
            st = self.status()
            if until(st):
                return st
            if self.fight() and n % 8 == 0:
                if math.dist(self.centre, (px, py)) > 15:
                    self.do("select team", f"order move {post}")
            self.q("waitticks 30")
            if n % 60 == 59:
                self.note(f"holding, zustand {st.get('c2m1_zustand')} zeit {st.get('c2m1_zeit')}")
        raise Lost(f"held too long at {post}")

    def stage_bishop(self):
        for n in range(30):
            st = self.status()
            if int(st["c2m1_zustand"]) >= 3:
                break
            _, pos = self.unit(BISHOP)
            if math.dist(pos[:2], (205.7, 1065)) > 4 and st["c2m1_zustand"] == "2" and n % 4 == 0:
                self.bishop_to("205.7,1065")
            if self.fight():
                self.q("waitticks 90")
        else:
            raise Lost("Bishop did not get inside")
        self.note("Bishop inside")

    def stage_defend(self):
        self.hold("230,1020", lambda st: int(st["c2m1_zustand"]) >= 5)
        self.note("defended")  # no time to lose now: the tankers melt the bridges

    def stage_leave(self):
        """Out of the base and over the south bridge B2 before the tanker there melts it (253 s)."""
        self.formation = " 0"
        self.march("657,990", radius=12, limit=200)
        self.note("east door, inside")
        self.clear(f"type:{BOMBER}", 90, "650,862", limit=15)
        self.note("east door clear")
        self.trail = True
        self.march("394,372", radius=20, limit=260)
        self.note("bridge B2")
        self.clear(f"type:{TANKER}", 120, None, limit=20)
        self.note("tanker at B2 gone")
        self.trail = False
        self.march("470,285", radius=15, limit=200)
        self.note("before the bombers")
        self.clear(f"type:{BOMBER}", 100, "505,215", limit=20)
        self.note("bombers beside the way gone")
        self.march("332,128", radius=12, limit=300)  # beside the zone: it stays shut while anyone stands in it
        self.note("beside the retrieval zone")

    def stage_retrieve(self):
        self.do("select team", "order stop")
        self.do("select leader", "order move 312,129")  # on the plateau, within 40 m of the zone
        for n in range(60):
            self.status()
            out = self.q("retrieval")
            if "Ready" in out:
                break
            self.fight()
            self.q("waitticks 30")
        self.do("select leader", "click command_14")
        for n in range(200):
            self.status()
            if "Open" in self.q("retrieval"):
                break
            self.fight()
            self.q("waitticks 30")
        self.note("boat is down")
        for n in range(200):
            self.status()
            if self.g.logged("Missionssteuerung: Ausgang gewonnen"):
                self.note("won")
                return
            if n % 6 == 0:
                self.do("select team", "order move 282,131 0")
            self.q("waitticks 60")
            if n % 20 == 19:
                self.note("boarding")
        raise Lost("not everybody aboard")

    STAGES = ("bridge", "mounds", "door", "bishop", "defend", "leave", "retrieve")

    def play(self):
        self.status()
        for name in self.STAGES:
            self.stage = name
            getattr(self, f"stage_{name}")()
            if self.args.stop == name:
                return


def route_lines(record):
    """c1.route_lines, plus the special commands: the key of a heal (H) is the same in a route, the air strike (Ctrl+A
    and the click on its target) is the route verb `airstrike`."""
    out, rest = [], []
    record = iter(record)
    for line in record:
        if line == "key Ctrl+A":
            line = "airstrike " + next(record).removeprefix("click ")
        elif not re.fullmatch(r"key [A-Z]", line):
            rest.append(line)
            continue
        out += c1.route_lines(rest) + [line]
        rest = []
    return out + c1.route_lines(rest)


def main(cls=Player, route_file=ROUTE_FILE, mission="C2M1", doc=__doc__):
    """Record one mission with the Player class cls; used by the recorders of the later missions as well."""
    ap = argparse.ArgumentParser(description=doc, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--exe", type=pathlib.Path, default=ROOT / "build" / "Release" / "restta.exe")
    ap.add_argument("--data", type=pathlib.Path, required=True, help="game folder")
    ap.add_argument("--seed", type=int, default=1)
    ap.add_argument("--near", type=int, default=25)
    ap.add_argument("--limit-s", type=int, default=1500, help="the engine is ended after this many seconds")
    ap.add_argument("--state", type=pathlib.Path, help="enter at the section with this kept save")
    ap.add_argument("--stop", default="", help="end after this stage (trying only)")
    ap.add_argument("--work", default="", help="work folder name under work/")
    args = ap.parse_args()
    args.exe, args.data = args.exe.resolve(), args.data.resolve()
    work = ROOT / "work" / (args.work or f"record-{mission.lower()}-{args.seed}-{args.near}")
    game = c1.Game(args, work, route_file, mission, args.state.resolve() if args.state else None)
    player = cls(game, args)
    try:
        player.play()
    except Lost as e:
        print(f"lost in stage {player.stage}: {e}")
        return 1
    finally:
        (work / "record.txt").write_text("\n".join(game.record), encoding="utf-8")
        game.close()
    if args.stop:
        return 0
    target = c1.PLAYTHROUGH / route_file
    begin = f"# >>> mission, recorded by tools/record_{mission.lower()}.py"
    head, _, rest = target.read_text(encoding="utf-8").partition(begin)
    tail = rest.partition(END)[2]
    body = "\n".join([begin, *route_lines(game.record), END])
    target.write_text(head + body + tail, encoding="utf-8", newline="\n")
    print(f"won, {target.name} rewritten")
    return 0


if __name__ == "__main__":
    sys.exit(main())
