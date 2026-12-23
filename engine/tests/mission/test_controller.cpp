// Tests der Missionssteuerung (mission/controller.h) und der Registrierung (mission/script_registry.h): Ausgang,
// Leutnant tot, Logzeilen, Einhänger ohne Engine, Knotenauslöser, Debug-Befehl "objectives". Paket w6-missionsskript.
#include "test.h"

#include "core/debug_commands.h"
#include "core/files.h"
#include "mission/controller.h"
#include "mission/script_registry.h"
#include "nav/nav_file.h"
#include "nav/nav_mesh.h"

#include <algorithm>
#include <string>
#include <vector>

using namespace restta;
using namespace restta::mission;
using game::EventKind;
using game::GameEvent;
using game::units::kNoUnit;
using game::units::Side;
using game::units::Unit;
using game::units::UnitId;

namespace {

// Attrappe eines Skripts: ruft, was der Test vorgibt, und zählt die Aufrufe.
class ProbeScript final : public MissionScript {
public:
    std::string_view name() const override { return "PROBE"; }
    void create(ScriptHost& host) override {
        ++creates;
        host.log("PROBE: Create");
        if (on_create) on_create(host);
    }
    void tick(ScriptHost& host, double seconds) override {
        ++ticks;
        last_seconds = seconds;
        host.events().read(cursor, [&](const GameEvent& e) { seen.push_back(e); });
        if (on_tick) on_tick(host);
    }
    void destroy(ScriptHost& host) override {
        ++destroys;
        host.log("PROBE: Destroy");
    }
    std::string debug_state() const override { return "probe_a: 1\nprobe_b: zwei"; }
    void resurrect(ScriptHost&) override { ++resurrects; }
    int resurrects = 0;

    int creates = 0, ticks = 0, destroys = 0;
    double last_seconds = 0;
    uint64_t cursor = 0;
    std::vector<GameEvent> seen;
    std::function<void(ScriptHost&)> on_create;
    std::function<void(ScriptHost&)> on_tick;
};

struct Fixture {
    LevelEntry level{5, "C1M1A"};
    game::units::UnitList units;
    game::EventQueue events;
    MsvcRand rng{1};
    std::vector<std::string> log;
    uint64_t tick = 0;

    MissionController::Links links() {
        MissionController::Links l;
        l.log = [this](std::string_view s) { log.emplace_back(s); };
        return l;
    }
    void next_tick() { events.begin_tick(++tick); }
    bool logged(std::string_view needle) const {
        return std::any_of(log.begin(), log.end(), [&](const std::string& s) { return s.find(needle) != s.npos; });
    }
};

ProbeScript* attach(MissionController& c) {
    auto s = std::make_unique<ProbeScript>();
    ProbeScript* p = s.get();
    c.set_script(std::move(s));
    return p;
}

int count_kind(const std::vector<GameEvent>& v, EventKind k) {
    return static_cast<int>(std::count_if(v.begin(), v.end(), [&](const GameEvent& e) { return e.kind == k; }));
}

}  // namespace

TEST("mission: Registrierung der Skripte, Klasse 5 ist C1M1A") {
    CHECK(script_registered(kScriptClassC1M1A));
    CHECK_EQ(script_name(5), std::string_view("C1M1A"));
    const auto s = make_script(5);
    REQUIRE(s != nullptr);
    CHECK_EQ(s->name(), std::string_view("C1M1A"));
    // Klasse ohne Skript (30 ist in tables_register_all_51aa30 und 4ed8e0 nicht eingetragen): kein Skript, Einsatz ohne
    // Ziele. ENDGAME (29, Handler 0x4ecc50) hat seit #3547 eins.
    CHECK(!script_registered(30));
    CHECK(make_script(30) == nullptr);
    CHECK(script_name(30).empty());
    CHECK(script_registered(kScriptClassEndgame));
    CHECK_EQ(script_name(29), std::string_view("ENDGAME"));
}

TEST("mission: Steuerung lädt das Skript nach der Klasse des Levels") {
    Fixture f;
    MissionController c({f.level, f.units, f.events, f.rng}, f.links());
    CHECK(c.load_script());
    CHECK_EQ(c.status().script, std::string("C1M1A"));
    CHECK_EQ(c.status().level, std::string("C1M1A"));
    // Eine Klasse ohne Skript (30): Einsatz ohne Ziele.
    const LevelEntry other{30, "NOSCRIPT"};
    MissionController d({other, f.units, f.events, f.rng}, f.links());
    CHECK(!d.load_script());
    CHECK(d.script() == nullptr);
    CHECK(d.status().script.empty());
    // Ohne Skript laufen create und tick ohne Wirkung, der Einsatz endet nie von selbst.
    d.create();
    f.next_tick();
    d.tick(1.0 / 30);
    CHECK(d.outcome() == MissionOutcome::Running);
}

TEST("mission: Steuerung Lebenslauf, Ausgang und Logzeilen") {
    Fixture f;
    MissionController c({f.level, f.units, f.events, f.rng}, f.links());
    ProbeScript* s = attach(c);
    c.tick(0.1);  // vor create ohne Wirkung
    CHECK_EQ(s->ticks, 0);
    c.create();
    c.create();
    CHECK_EQ(s->creates, 1);
    f.next_tick();
    c.tick(1.0 / 30);
    CHECK_EQ(s->ticks, 1);
    CHECK_NEAR(s->last_seconds, 1.0 / 30, 1e-12);
    CHECK_NEAR(c.status().seconds, 1.0 / 30, 1e-12);
    CHECK(c.outcome() == MissionOutcome::Running);
    c.finish(MissionOutcome::Running, "nichts");  // Running ist kein Ausgang
    CHECK(c.outcome() == MissionOutcome::Running);
    c.finish(MissionOutcome::Won, "Mission completed");
    c.finish(MissionOutcome::Lost, "Mission failed");  // der erste Ausgang gilt
    CHECK(c.outcome() == MissionOutcome::Won);
    CHECK_EQ(c.status().outcome_reason, std::string("Mission completed"));
    CHECK(f.logged("Missionssteuerung: Ausgang gewonnen (Mission completed)"));
    // Die Zeile ">[MISSIONCONTROLLER] ... SUCCESS!!" schreibt der Einsatz-Task, nicht die Steuerung.
    CHECK(!f.logged("MISSIONCONTROLLER"));
    c.destroy();
    c.destroy();
    CHECK_EQ(s->destroys, 1);
    CHECK(f.logged("PROBE: Destroy"));
    f.next_tick();
    c.tick(1.0 / 30);  // nach destroy kein Tick mehr
    CHECK_EQ(s->ticks, 1);
}

TEST("mission: Steuerung Leutnant tot ergibt LieutenantDead, Strike-Team gezählt") {
    Fixture f;
    Unit lt;
    lt.side = Side::Human;
    lt.flags = game::units::UnitLeader | game::units::UnitStrikeTeam;
    const UnitId lt_id = f.units.add(lt);
    Unit trooper;
    trooper.side = Side::Human;
    trooper.flags = game::units::UnitStrikeTeam;
    const UnitId tr_id = f.units.add(trooper);
    Unit bug;
    bug.side = Side::Computer;
    const UnitId bug_id = f.units.add(bug);
    MissionController c({f.level, f.units, f.events, f.rng}, f.links());
    attach(c);
    c.create();
    CHECK_EQ(c.strike_team().alive, 2);
    CHECK_EQ(c.strike_team().total, 2);
    // Ein Soldat und ein Bug sterben: kein Ausgang.
    f.next_tick();
    f.units.find(tr_id)->flags |= game::units::UnitDead;
    f.events.push(EventKind::UnitKilled, tr_id, bug_id);
    f.events.push(EventKind::UnitKilled, bug_id, tr_id);
    c.tick(1.0 / 30);
    CHECK(c.outcome() == MissionOutcome::Running);
    CHECK_EQ(c.strike_team().alive, 1);
    // Der Leutnant stirbt.
    f.next_tick();
    f.units.find(lt_id)->flags |= game::units::UnitDead;
    f.events.push(EventKind::UnitKilled, lt_id, bug_id);
    c.tick(1.0 / 30);
    CHECK(c.outcome() == MissionOutcome::LieutenantDead);
    CHECK_EQ(c.status().outcome_reason, std::string("Lieutenant killed"));
    CHECK(f.logged("Missionssteuerung: Leutnant tot (Einheit 1)"));
    CHECK_EQ(c.strike_team().alive, 0);
}

namespace {

// Was das Skript beim Anlegen ohne Einhänger der Engine ruft.
struct DefaultSpawns {
    UnitId spawned = kNoUnit, object = kNoUnit;

    void create(ScriptHost& h) {
        SpawnRequest bug;
        bug.type = 0x1b;
        bug.side = Side::Computer;
        bug.position = {1, 2, 3};
        bug.label = "Worker";
        spawned = h.spawn(bug);
        SpawnRequest cage;
        cage.model = "Export/Pows/c1m1_bugcage.pow";
        object = h.spawn(cage);
        h.show_objective(0x263);
        h.play_dialogue(1, "C1M1A_Dialogue_SS1", DialogueDef{});
        h.camera_move({}, {}, {}, {}, 0.5f);
        h.set_hud_enabled(0x5);
        h.play_music(10);
        h.play_effect(3);
        CHECK(h.locale_text(0x263).empty());
        CHECK(!h.node_position("SS1"));  // ohne Wegnetz
    }
};

// spawn: Einheit in der Liste mit Lage, Typ, Label; Objekt ohne Typ. Ziel, Dialog, HUD im Zustand, der Rest im Log.
void check_defaults_after_create(const Fixture& f, MissionController& c, const DefaultSpawns& spawns) {
    const Unit* u = f.units.find(spawns.spawned);
    REQUIRE(u != nullptr);
    CHECK_EQ(u->type, 0x1b);
    CHECK(u->side == Side::Computer);
    CHECK(u->kind == game::units::UnitKind::Bug);
    CHECK_EQ(u->label, std::string("Worker"));
    CHECK_EQ(u->position.y, 2.0f);
    const Unit* o = f.units.find(spawns.object);
    REQUIRE(o != nullptr);
    CHECK(o->kind == game::units::UnitKind::Object);
    CHECK_EQ(c.status().objective_line, 0x263);
    CHECK_EQ(c.status().dialogue, std::string("C1M1A_Dialogue_SS1"));
    CHECK_EQ(c.status().hud_enabled, 0x5u);
    CHECK(f.logged("Missionssteuerung: Musik 10 ohne Einhänger"));
    CHECK(f.logged("Missionssteuerung: Effekt 3 ohne Einhänger"));
    CHECK(f.logged("Missionssteuerung: Zieltext Zeile 611 ohne Einhänger"));
}

// Kamera endet nach 0,5 s, der Dialog nach 3 s (13.11) mit DialogueFinished a = 1.
void check_default_endings(Fixture& f, MissionController& c, ProbeScript& s) {
    int camera_tick = -1, dialogue_tick = -1;
    for (int t = 2; t <= 120 && dialogue_tick < 0; ++t) {
        s.seen.clear();
        f.next_tick();
        c.tick(1.0 / 30);
        for (const GameEvent& e : s.seen) {
            if (e.kind == EventKind::ScriptSignal && e.text == kSignalCamera) camera_tick = t;
            if (e.kind == EventKind::DialogueFinished) {
                dialogue_tick = t;
                CHECK_EQ(e.a, 1);
                CHECK_EQ(e.text, std::string("C1M1A_Dialogue_SS1"));
            }
        }
    }
    CHECK_EQ(camera_tick, 15);    // 0,5 s = 15 Ticks nach dem Anlegen
    CHECK_EQ(dialogue_tick, 90);  // 3 s = 90 Ticks
    CHECK(c.status().dialogue.empty());
}

// camera_release bricht die Vorgabefahrt ohne Ende-Meldung ab.
void check_release_without_signal(Fixture& f, MissionController& c, ProbeScript& s) {
    c.camera_move({}, {}, {}, {}, 0.1f);
    c.camera_release();
    s.seen.clear();
    for (int t = 0; t < 10; ++t) {
        f.next_tick();
        c.tick(1.0 / 30);
    }
    CHECK(std::none_of(s.seen.begin(), s.seen.end(), [](const GameEvent& e) {
        return e.kind == EventKind::ScriptSignal && e.text == kSignalCamera;
    }));
}

// Zwei Quadrate nebeneinander, Saatknoten 100 (A, Notiz SS2, Bit 25) und 101 (B, Notiz Plain, ohne Bit 25).
nav::NavMesh two_squares_mesh() {
    nav::NavFile file;
    int line = 1;
    const auto node = [&](int32_t id, uint32_t flags, float x, float y, std::string note = {}) {
        nav::FileNode n;
        n.id = id;
        n.flags = flags;
        n.pos = {x, y, 0.0f};
        n.radius = 0.75f;
        n.note = std::move(note);
        n.line = line++;
        file.nodes.push_back(n);
    };
    const auto get = [&](int32_t id) -> nav::FileNode& {
        for (nav::FileNode& n : file.nodes)
            if (n.id == id) return n;
        REQUIRE(false);
        return file.nodes.front();
    };
    const auto link = [&](int32_t a, int32_t b, uint32_t flags) {
        get(a).links.push_back(nav::FileLink{a, b, flags, 1.0f, 1});
        get(b).links.push_back(nav::FileLink{b, a, flags, 1.0f, 1});
    };
    node(100, MissionController::kTriggerNodeFlag, 5, 5, "SS2");
    node(101, 0, 15, 5, "Plain");
    node(1, 0x10000, 0, 0);
    node(2, 0x10000, 10, 0);
    node(3, 0x10000, 10, 10);
    node(4, 0x10000, 0, 10);
    node(5, 0x10000, 20, 0);
    node(6, 0x10000, 20, 10);
    link(1, 2, 256);  // Ring von A wie tests/nav/test_nav_mesh.cpp (two_squares)
    link(2, 3, 256);
    link(3, 4, 256);
    link(4, 1, 256);
    link(2, 5, 0);
    link(5, 6, 0);
    link(6, 3, 0);
    link(100, 101, 0);
    auto built = nav::NavMesh::build(file);
    REQUIRE(built.ok());
    return built.take();
}

}  // namespace

TEST("mission: Steuerung Einhänger ohne Engine (Vorgaben)") {
    Fixture f;
    MissionController c({f.level, f.units, f.events, f.rng}, f.links());
    ProbeScript* s = attach(c);
    DefaultSpawns spawns;
    s->on_create = [&](ScriptHost& h) { spawns.create(h); };
    c.create();
    check_defaults_after_create(f, c, spawns);
    const UnitId spawned = spawns.spawned;
    // Ereignisse: UnitCreated, ObjectiveChanged, DialogueStarted.
    s->cursor = 0;
    f.next_tick();
    c.tick(1.0 / 30);
    CHECK_EQ(count_kind(s->seen, EventKind::UnitCreated), 2);
    CHECK_EQ(count_kind(s->seen, EventKind::ObjectiveChanged), 1);
    CHECK_EQ(count_kind(s->seen, EventKind::DialogueStarted), 1);
    check_default_endings(f, c, *s);
    // remove ohne Einhänger: aus der Liste, UnitRemoved.
    CHECK(c.remove(spawned));
    CHECK(f.units.find(spawned) == nullptr);
    CHECK(!c.remove(spawned));
    check_release_without_signal(f, c, *s);
}

TEST("mission: Steuerung Einhänger der Engine werden gerufen") {
    Fixture f;
    MissionController::Links l = f.links();
    std::vector<std::string> calls;
    l.spawn = [&](const SpawnRequest& r) {
        calls.push_back("spawn " + r.model);
        return UnitId{77};
    };
    l.remove = [&](UnitId id) {
        calls.push_back("remove " + std::to_string(id));
        return true;
    };
    l.show_objective = [&](int line) { calls.push_back("objective " + std::to_string(line)); };
    l.play_dialogue = [&](int n, std::string_view name, const DialogueDef& d) {
        calls.push_back("dialogue " + std::to_string(n) + " " + std::string(name) + " " + std::to_string(d.speech));
    };
    l.play_music = [&](int t) { calls.push_back("music " + std::to_string(t)); };
    l.play_effect = [&](int e, std::optional<vec3> p) {
        calls.push_back("effect " + std::to_string(e) + (p ? " pos" : ""));
    };
    l.camera_move = [&](vec3, vec3 eye_from, vec3, vec3, double s) {
        calls.push_back("camera " + std::to_string(static_cast<int>(eye_from.x)) + " " +
                        std::to_string(static_cast<int>(s)));
    };
    l.camera_release = [&] { calls.push_back("release"); };
    l.set_hud_enabled = [&](uint32_t b) { calls.push_back("hud " + std::to_string(b)); };
    l.locale_text = [](int line) { return "Zeile " + std::to_string(line); };
    MissionController c({f.level, f.units, f.events, f.rng}, std::move(l));
    SpawnRequest req;
    req.model = "x.pow";
    CHECK_EQ(c.spawn(req), 77u);
    CHECK(c.remove(5));
    c.show_objective(612);
    DialogueDef d;
    d.speech = 0x41;
    c.play_dialogue(1, "SS", d);
    c.play_music(10);
    c.play_effect(2, vec3{});
    c.camera_move({}, {563, 0, 0}, {}, {}, 10.0f);
    c.camera_release();
    c.set_hud_enabled(3);
    CHECK_EQ(c.locale_text(612), std::string("Zeile 612"));
    const std::vector<std::string> want = {"spawn x.pow",      "remove 5", "objective 612",
                                           "dialogue 1 SS 65", "music 10", "effect 2 pos",
                                           "camera 563 10",    "release",  "hud 3"};
    CHECK(calls == want);
    // Mit Einhänger keine Vorgaben: kein Dialogende und keine Kamerameldung von der Steuerung.
    c.create();
    uint64_t cursor = f.events.next_seq();
    int finished = 0;
    for (int t = 0; t < 400; ++t) {
        f.next_tick();
        c.tick(1.0 / 30);
        f.events.read(cursor, [&](const GameEvent& e) {
            finished += e.kind == EventKind::DialogueFinished || e.kind == EventKind::ScriptSignal ? 1 : 0;
        });
    }
    CHECK_EQ(finished, 0);
    CHECK(f.log.empty() || !f.logged("ohne Einhänger"));
}

TEST("mission: Steuerung Knotenauslöser beim Betreten einer Region mit Bit 25") {
    nav::NavMesh mesh = two_squares_mesh();
    REQUIRE(mesh.regions().size() == 2);

    Fixture f;
    Unit u;
    u.side = Side::Human;
    u.place({15, 5, 0}, 0);  // in B
    const UnitId id = f.units.add(u);
    Unit cage;
    cage.kind = game::units::UnitKind::Object;
    cage.place({5, 5, 0}, 0);  // Objekte lösen nichts aus
    f.units.add(cage);
    MissionController c({f.level, f.units, f.events, f.rng}, f.links());
    c.set_nav(&mesh);
    ProbeScript* s = attach(c);
    c.create();
    const auto signals = [&] {
        std::vector<GameEvent> v;
        for (const GameEvent& e : s->seen)
            if (e.kind == EventKind::ScriptSignal) v.push_back(e);
        s->seen.clear();
        return v;
    };
    f.next_tick();
    c.tick(1.0 / 30);
    CHECK(signals().empty());  // B hat kein Bit 25
    f.units.find(id)->position = {5, 5, 0};
    f.next_tick();
    c.tick(1.0 / 30);
    auto v = signals();
    REQUIRE(v.size() == 1);
    CHECK_EQ(v[0].text, std::string("node:SS2"));
    CHECK_EQ(v[0].unit, id);
    CHECK_EQ(v[0].a, 100);
    CHECK_EQ(v[0].pos.x, 5.0f);
    // In der Region bleiben: kein neues Ereignis; hinaus und wieder hinein: neues Ereignis.
    f.next_tick();
    c.tick(1.0 / 30);
    CHECK(signals().empty());
    f.units.find(id)->position = {15, 5, 0};
    f.next_tick();
    c.tick(1.0 / 30);
    CHECK(signals().empty());
    f.units.find(id)->position = {4, 6, 0};
    f.next_tick();
    c.tick(1.0 / 30);
    CHECK_EQ(signals().size(), 1u);
    // node_position über die Notiz (ohne Groß-/Kleinschreibung).
    const auto p = c.node_position("ss2");
    REQUIRE(p.has_value());
    CHECK_EQ(p->x, 5.0f);
    CHECK(!c.node_position("SS9"));
}

TEST("mission: Steuerung Debug-Befehl objectives") {
    debug::Registry reg;  // vor den angemeldeten Objekten: sie melden sich beim Zerstören ab
    Fixture f;
    MissionController c({f.level, f.units, f.events, f.rng}, f.links());
    attach(c);
    c.register_debug(reg);
    c.create();
    c.show_objective(612);
    c.play_dialogue(3, "C1M1A_Dialogue_SS3", DialogueDef{});
    const debug::Handler* h = reg.find("objectives");
    REQUIRE(h != nullptr);
    debug::Output out;
    const debug::Outcome r = (*h)(debug::Args{}, out);
    CHECK(r.kind() == debug::Outcome::Kind::Done);
    const std::vector<std::string> want = {
        "level: C1M1A",   "skript: PROBE", "ziel: 0",    "zielzeile: 612",   "dialog: C1M1A_Dialogue_SS3",
        "ausgang: läuft", "grund: -",      "zeit: 0.00", "strike_team: 0/0", "hud: 0xffffffff",
        "probe_a: 1",     "probe_b: zwei"};
    CHECK(out.lines() == want);
    // Abmelden beim Zerstören: Nach dem Ende einer zweiten Steuerung gilt wieder der Befehl der ersten.
    {
        MissionController d({f.level, f.units, f.events, f.rng}, f.links());
        d.register_debug(reg);
    }
    const debug::Handler* h2 = reg.find("objectives");
    REQUIRE(h2 != nullptr);
    debug::Output out2;
    (*h2)(debug::Args{}, out2);
    CHECK(out2.lines() == want);
    {
        debug::Registry other;
        {
            MissionController e({f.level, f.units, f.events, f.rng}, f.links());
            e.register_debug(other);
            CHECK(other.find("objectives") != nullptr);
        }
        CHECK(other.find("objectives") == nullptr);
    }
}

TEST("mission: retry of the result screen revives the lieutenant and removes the bugs around the team") {
    Fixture f;
    MissionController c({f.level, f.units, f.events, f.rng}, f.links());
    ProbeScript* s = attach(c);
    Unit lt;
    lt.side = Side::Human;
    lt.flags = game::units::UnitLeader | game::units::UnitStrikeTeam | game::units::UnitDead;
    lt.platoon_slot = 0;
    lt.max_health = 3.0f;
    lt.health = 0.0f;
    lt.place({10, 10, 0}, 0);
    const UnitId id = f.units.add(lt);
    const auto bug = [&f](game::units::TypeId type, vec3 at) {
        Unit u;
        u.side = Side::Computer;
        u.type = type;
        u.place(at, 0);
        return f.units.add(u);
    };
    const UnitId near_warrior = bug(26, {24, 10, 0});  // 14 m
    const UnitId far_warrior = bug(26, {26, 10, 0});   // 16 m
    const UnitId near_other = bug(13, {11, 10, 0});    // brain bug: not on the list
    c.create();
    c.finish(MissionOutcome::LieutenantDead, "test");
    c.resume_mission();
    CHECK(c.outcome() == MissionOutcome::Running);
    CHECK_EQ(c.status_view().retries, 1);
    const Unit* u = f.units.find(id);
    REQUIRE(u != nullptr);
    CHECK(u->alive());
    CHECK_NEAR(u->health, 3.0, 1e-6);
    CHECK(f.units.find(near_warrior) == nullptr);
    CHECK(f.units.find(far_warrior) != nullptr);
    CHECK(f.units.find(near_other) != nullptr);
    // A mission that runs has nothing to retry.
    c.resume_mission();
    CHECK_EQ(c.status_view().retries, 1);
    CHECK_EQ(s->resurrects, 1);
}
