"""Records the mission half of tests/playthrough/09_c2m2.route (RST-5645), like tools/record_c2m1.py for C2M1.

C2M2 "Desert Swarm": the engineer repairs five burning oil derricks (in the order REP1, REP2, REP4, REP5, REP3, the script forces none; the fire zones
kill whoever steps in while a derrick burns), every open bug hole is destroyed, retrieval.

    uv run --no-project python -I tools/record_c2m2.py --exe <restta> --data <game folder>

`--state <08_c2m1.plt>` enters at the section instead, that is the same run.
The committed route was recorded with `--near 24`.
"""
import math
import pathlib
import sys

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))  # -I leaves the script's folder out
import record_c2m1 as c2  # noqa: E402
from record_c1m7 import Lost, point  # noqa: E402

c2.LEADER, c2.BISHOP, c2.MEDICS = 69, -1, (82,)
c2.c1.QUERIES.add("airstrikes")
ENGINEER = 81  # these two change places from campaign to campaign, find_specialists reads who is who
SQUAD = "key 1"  # everybody but the lieutenant
# The holes left after the derricks, in order; the last point of a part is the hole, the ones before are the way there.
# "!" is an air strike (two in this mission): the far eastern hole and one beside the brain bug.
# "@" is an ammo depot: its stock is limited, the middle one alone does not last to the end.
HOLES = ("130,240;200,170;350,170;480,300;@480,479;466,556|@480,479;400,420;293,325|150,560;@232,709;169,501|"
         "!727,220|!781,548|@480,479;600,550;672,620|680,700;700,850;795,651")


class Player(c2.Player):
    def __init__(self, game, args):
        super().__init__(game, args)
        self.formation = " 0"
        self.alive = 0
        self.engineer = None
        self.looks = {}  # how often the squad was told to stop for a bug

    def note(self, text):
        st = self.status()
        hp = " ".join(f"{i}:{v[2]:.0f}" for i, v in st["soldiers"].items())
        print(f"[{st.get('zeit')} s] {text} | centre {point(*self.centre)} derricks {st.get('c2m2_t\u00fcrme')} "
              f"alive {len(st['soldiers'])} | {hp}", flush=True)

    def shoot(self, foe):
        """The whole team gets the target clicked."""
        self.turn_to(foe[2])
        x, y, z = foe[2]
        out = self.do(SQUAD, f"click world:{x:.1f},{y:.1f},{z + 1:.1f}", "team")
        if "FEHLER" not in out and f"ziel={foe[0]} " not in out:
            self.do("order stop")

    def fight(self):
        """One look around. True when nobody is near enough to stop for."""
        # A cherry bomber blows up some seconds after it dies: shot from afar, never walked at.
        bomber = self.target("type:17", 45)
        if bomber:
            if bomber[1] < 18:
                self.fall_back(bomber[2])
                self.q("waitticks 45")
            else:
                self.do(SQUAD, "order stop")
                self.click_on(SQUAD, bomber[2], 1.0, "waitticks 15", "order stop", "waitticks 10")
            return False
        tanker = self.target("type:25", 90)
        foe = tanker or self.target("fighter", self.near)
        if not foe and self.engineer:  # it has no weapon and lags behind
            foe = self.target("fighter", 14, point(*self.engineer[:2]))
        if foe:
            self.looks[foe[0]] = self.looks.get(foe[0], 0) + 1
            if self.looks[foe[0]] > 30 and foe != tanker:  # behind a rock: no click reaches it, walk on
                return True
            self.shoot(foe)
            if foe == tanker and foe[1] < 35:  # its flame reaches 25 m
                self.fall_back(foe[2])
            self.q("waitticks 45")
            return False
        return True

    def status(self):
        st = super().status()
        self.engineer = st["soldiers"].get(ENGINEER)
        if ENGINEER not in st["soldiers"] and st.get("c2m2_t\u00fcrme") != "0":
            raise Lost(f"engineer dead after {st.get('zeit')} s")
        if int(st.get("c2m2_ziel", 0)) < 3 and not any(70 <= i <= 80 for i in st["soldiers"]):
            raise Lost(f"squad dead after {st.get('zeit')} s")
        if c2.LEADER not in st["soldiers"]:
            raise Lost(f"lieutenant dead after {st.get('zeit')} s")
        if len(st["soldiers"]) < self.alive:
            print(f"[{st.get('zeit')} s] {self.alive - len(st['soldiers'])} dead, centre {point(*self.centre)}", flush=True)
        self.alive = len(st["soldiers"])
        return st

    def find_specialists(self):
        global ENGINEER
        pair = (ENGINEER, *c2.MEDICS)
        ENGINEER, medic = sorted(pair, key=lambda uid: "COMBATENG" not in self.q(f"unit {uid}"))
        c2.MEDICS = (medic,)
        print(f"engineer {ENGINEER}, medic {medic}", flush=True)

    def move(self, goal):
        self.do(SQUAD, f"order move {goal}{self.formation}")

    def fall_back(self, pos, metres=25):
        cx, cy = self.centre
        d = math.hypot(cx - pos[0], cy - pos[1]) or 1
        self.move(point(cx + (cx - pos[0]) / d * metres, cy + (cy - pos[1]) / d * metres))

    def park_lieutenant(self):
        """The lieutenant's death loses the mission and no derrick or hole needs them: they walk a little south of
        the landing zone. Everybody else is squad 1: the whole team is stored, then the lieutenant leaves it for squad 2
        (a soldier is in one squad only). A drag box would depend on where the dropship set the team down."""
        _, pos = self.unit(c2.LEADER)
        self.click_on("waitticks 1", pos, 0.9, "order move 136,808", "waitticks 600")
        self.do("select team", "key Alt+1")
        self.do("select leader", "key Alt+2", "order behaviour aggressive", "order move 110,875 0")

    def care(self):
        """The medic treats the two who must not die."""
        st = self.status()
        if st["soldiers"][c2.LEADER][2] < 90:
            self.heal(c2.LEADER, 130)
        if ENGINEER in st["soldiers"] and st["soldiers"][ENGINEER][2] < 40:
            self.heal(ENGINEER, 54)

    def engineer_to(self, node):
        """The engineer alone (clicked) walks there."""
        _, pos = self.unit(ENGINEER)
        self.click_on("waitticks 1", pos, 0.9, f"order move {node}")

    def repair(self, node):
        """The squad holds beside the node, the engineer alone walks onto it; done when the counter drops."""
        left = int(self.status()["c2m2_t\u00fcrme"])
        self.do(SQUAD, "order stop")
        for n in range(150):
            st = self.status()
            if int(st["c2m2_t\u00fcrme"]) < left:
                self.note(f"derrick {node} repaired")
                self.care()
                return
            self.fight()
            if n % 6 == 0:  # also in a fight: the squad's attack clicks give the engineer an order they cannot carry out
                self.engineer_to(node)
            self.q("waitticks 30")
        raise Lost(f"derrick {node} not repaired")

    def march(self, goal, radius=14, limit=240):
        """March to the goal and wait there for the engineer, who lags behind and has no weapon."""
        super().march(goal, radius, limit)
        for n in range(40):
            self.status()
            if not self.engineer or math.dist(self.engineer[:2], self.centre) < 22:
                return
            if self.fight() and n % 4 == 0:
                self.do(SQUAD, f"order move {point(*self.centre)}{self.formation}")
            self.q("waitticks 30")

    def clear(self, kind, radius, frm, limit=60):
        """Attack the target, but the bugs that come at the squad first."""
        for _ in range(limit):
            self.status()
            if not self.fight():
                continue
            foe = self.target(kind, radius, frm)
            if not foe:
                return True
            self.shoot(foe)
            self.q("waitticks 90")
        return False

    def strike(self, spot):
        """The lieutenant calls an air strike (Ctrl+A, two in this mission) on the bug hole at the spot."""
        foe = self.target("bughole", 25, spot)
        if not foe:
            return
        self.turn_to(foe[2])
        x, y, z = foe[2]
        self.do("select leader", "key Ctrl+A", f"click world:{x:.1f},{y:.1f},{z + 0.5:.1f}")
        for _ in range(60):
            self.q("waitticks 30")
            self.status()
            if "airstrike_active: 0" in self.q("airstrikes"):
                break
        self.note(f"air strike on {spot}, hole {'still there' if self.target('bughole', 15, spot) else 'gone'}")

    def refill(self, spot):
        self.march(spot, radius=10, limit=300)
        self.note(f"depot {spot}")

    def smash(self, spot, radius=35):
        """Destroy the bug hole at the spot, as long as it stands: every hole gone early spawns no more bugs."""
        if not self.target("bughole", 15, spot):
            return
        self.march(spot, radius=radius, limit=600)
        self.clear("bughole", 15, spot, limit=40)
        self.note(f"hole at {spot} done")
        self.patch_up()

    def patch_up(self):
        """The medic treats whoever is badly hurt; the lieutenant first."""
        self.do(SQUAD, "order stop")
        self.care()
        st = self.status()
        for uid, (_, _, hp) in sorted(st["soldiers"].items(), key=lambda kv: kv[1][2]):
            if hp < 45 and uid not in (c2.LEADER, c2.MEDICS[0]):
                self.heal(uid, 45)

    def stage_rep1(self):
        self.find_specialists()
        self.park_lieutenant()
        self.do(SQUAD, "order behaviour aggressive")
        self.march("180,700", radius=20, limit=300)
        self.clear("bughole", 60, "204,678")
        self.note("hole at depot 2 gone")
        self.refill("232,709")
        self.march("165,690", radius=15)
        self.repair("133.4,680.9")

    def stage_rep2(self):
        self.march("320,850", radius=20, limit=300)
        self.march("500,850", radius=20, limit=300)
        self.smash("566,811")
        self.march("650,850", radius=20, limit=400)
        self.repair("774.2,821.1")
        self.patch_up()

    def stage_rep4(self):
        self.march("680,700", radius=20, limit=300)  # west of the brain bug and its cherry bombers
        self.march("680,470", radius=20, limit=300)
        self.march("745,415", radius=12, limit=300)
        self.repair("773.8,401.4")
        self.patch_up()

    def stage_rep5(self):
        self.march("640,330", radius=20, limit=300)
        self.smash("478,280")
        self.march("540,250", radius=20, limit=300)  # from the west: the rhinos stand east of the derrick
        self.repair("601.7,173.5")
        self.patch_up()

    def stage_rep3(self):
        self.march("480,479", radius=5, limit=400)  # full rifles for the rhinos west of the derrick
        self.q("waitticks 600")
        for w in ("350,170", "200,170", "130,240"):  # from the north, past the western rhinos
            self.march(w, radius=15, limit=400)
        self.repair("157.5,276.2")
        self.patch_up()

    def stage_holes(self):
        """Whatever hole is still left."""
        for part in HOLES.split("|"):
            *way, spot = part.split(";")
            if spot.startswith("!"):
                self.strike(spot[1:])
                continue
            if not self.target("bughole", 15, spot):
                continue
            for w in way:
                if w.startswith("@"):  # it only fills who stands next to it
                    self.march(w[1:], radius=5, limit=400)
                    self.q("waitticks 600")
                else:
                    self.march(w, radius=15, limit=400)
            self.smash(spot)
            self.patch_up()
            if int(self.status()["c2m2_ziel"]) >= 3:
                return
        for _ in range(4):  # a hole that survived the first visit
            hole = self.target("bughole", 2000, "0,0")
            if not hole or int(self.status()["c2m2_ziel"]) >= 3:
                return
            self.smash(point(*hole[2][:2]))
        raise Lost("holes left")

    def stage_retrieve(self):
        self.march("390,120", radius=12, limit=600)
        self.do("select leader", "order move 390,135 0")
        for n in range(200):
            st = self.status()
            if math.dist(st["soldiers"][c2.LEADER][:2], (390, 135)) < 8:
                break
            self.fight()
            self.q("waitticks 30")
        for _ in range(60):
            self.status()
            if "Ready" in self.q("retrieval"):
                break
            self.fight()
            self.q("waitticks 30")
        self.do("select leader", "click command_14")
        for n in range(200):
            # The last wait can reach debriefing, where objectives and team no longer exist.
            if self.g.logged("Missionssteuerung: Ausgang gewonnen"):
                return
            self.status()
            if n % 6 == 0:
                self.do("select team", "order move 375,101.8 0")
            self.q("waitticks 60")
        raise Lost("not everybody aboard")

    STAGES = ("rep1", "rep2", "rep4", "rep5", "rep3", "holes", "retrieve")


if __name__ == "__main__":
    sys.exit(c2.main(Player, "09_c2m2.route", "C2M2", __doc__))
