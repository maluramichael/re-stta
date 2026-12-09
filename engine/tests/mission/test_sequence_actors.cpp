// Darsteller, Türen, Statisten und Kamera der Skriptsequenzen (Paket w9-sequenzen): C1M6 mit Türen und Colonel Owen,
// Kamerafolge mit Freigabe an C1M2 DropShip, C2M3Terran, Binden durch das Skript (C1M4/C1M5), Anhalten, Schritte der
// Klassen am Ende, alle Sequenzen der Installation ohne zurückgelassene Statisten.
#include "test.h"

#include "core/files.h"
#include "game/events.h"
#include "game/units/unit.h"
#include "mission/sequence_player.h"
#include "world/sse_file.h"

#include <algorithm>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

using namespace restta;
using namespace restta::mission;
namespace units = restta::game::units;
using game::EventKind;
using game::GameEvent;

namespace {

constexpr double kTick = 1.0 / 30.0;

// Prüfstand: echte UnitList und EventQueue, Hooks als Lambdas, Lader aus Texten im Speicher oder der Installation.
struct Stage {
    units::UnitList units;
    game::EventQueue q;
    uint64_t cursor = 0;
    uint64_t tick = 0;
    std::vector<GameEvent> got;
    std::vector<std::optional<CameraLook>> cameras;
    std::vector<SpawnRequest> spawned;
    std::vector<units::UnitId> spawned_ids;
    std::vector<units::UnitId> removed;
    std::map<std::string, std::string> texts;
    std::unique_ptr<files::FileSystem> fs;
    std::unique_ptr<SequencePlayer> player;

    explicit Stage(bool installation = false) {
        if (installation) fs = std::make_unique<files::FileSystem>(test::data_dir());
        q.begin_tick(++tick);
        SequencePlayer::Hooks h;
        h.spawn = [this](const SpawnRequest& r) {
            spawned.push_back(r);
            units::Unit u;
            u.type = r.type;
            u.kind =
                r.type == units::kNoType && r.type_name.empty() ? units::UnitKind::Object : units::UnitKind::Soldier;
            u.side = r.side;
            u.flags = r.flags;
            u.label = r.label;
            u.model = r.model;
            const units::UnitId id = units.add(u);
            units.find(id)->place(r.position, r.yaw);
            spawned_ids.push_back(id);
            return id;
        };
        h.remove = [this](units::UnitId id) {
            removed.push_back(id);
            return units.remove(id);
        };
        h.camera = [this](std::optional<CameraLook> l) { cameras.push_back(l); };
        h.ground = [](float, float) { return std::optional<float>(7.0f); };
        player = std::make_unique<SequencePlayer>(
            units, q,
            [this](std::string_view path) -> Result<world::SseFile> {
                if (fs) return world::load_sse(*fs, path);
                const auto it = texts.find(std::string(path));
                if (it == texts.end()) return Error{"fehlt: " + std::string(path)};
                return world::parse_sse(it->second);
            },
            std::move(h));
    }
    void step() {
        player->tick(kTick);
        q.read(cursor, [&](const GameEvent& e) { got.push_back(e); });
        q.begin_tick(++tick);
    }
    void steps(int n) {
        for (int i = 0; i < n; ++i) step();
    }
    std::vector<GameEvent> messages() const {
        std::vector<GameEvent> out;
        for (const GameEvent& e : got)
            if (e.kind == EventKind::SequenceMessage) out.push_back(e);
        return out;
    }
    int count(EventKind k) const {
        return static_cast<int>(std::count_if(got.begin(), got.end(), [k](const GameEvent& e) { return e.kind == k; }));
    }
    units::UnitId actor(const char* label = "", uint32_t flags = 0) {
        units::Unit u;
        u.label = label;
        u.flags = flags;
        return units.add(u);
    }
    void signal(const char* text, int32_t a, int32_t b, units::UnitId unit) {
        GameEvent e;
        e.kind = EventKind::ScriptSignal;
        e.text = text;
        e.a = a;
        e.b = b;
        e.unit = unit;
        q.push(std::move(e));
    }
    void rate(int32_t id, float value) {
        GameEvent e;
        e.kind = EventKind::SequenceRate;
        e.a = id;
        e.value = value;
        q.push(std::move(e));
    }
    void stop(int32_t id) {
        GameEvent e;
        e.kind = EventKind::SequenceStop;
        e.a = id;
        q.push(std::move(e));
    }
};

std::string def(int length, int count) {
    return "[Definition]\nName=\"probe.max\"\nLength=" + std::to_string(length) +
           "\nNumComponents=" + std::to_string(count) + "\n";
}

// Eintrag mit zwei Lageschlüsseln (cm) und ohne Befehle.
std::string line_component(int i, const char* name, int length, int x0, int y0, int x1, int y1) {
    return "[C" + std::to_string(i) + "]\nName=" + name + "\nNPK=2\nP0=0 0 0 0 0 0 0 " + std::to_string(x0) + " " +
           std::to_string(y0) + " 0\nP1=" + std::to_string(length) + " 0 0 0 0 0 0 " + std::to_string(x1) + " " +
           std::to_string(y1) + " 0\n";
}

}  // namespace

TEST("mission: Sequenz C1M6 legt Türen und Colonel Owen an und meldet sie mit 0x93d") {
    if (test::data_dir().empty()) SKIP("RESTTA_DATA fehlt");
    Stage s(true);
    (void)start_sequence(s.q, 0, "Export/SSE/c1m6/c1m6initialize.SSE");
    s.steps(3);
    CHECK_EQ(s.count(EventKind::SequenceEnded), 1);
    REQUIRE(s.spawned.size() == 2u);
    CHECK_EQ(s.spawned[0].model, std::string("Export/Pows/PodDoor_A.pow"));
    CHECK_EQ(s.spawned[1].model, std::string("Export/Pows/FortDoor_A.pow"));
    const units::UnitId pod = s.spawned_ids[0], fort = s.spawned_ids[1];
    auto m = s.messages();
    REQUIRE(m.size() == 2u);
    CHECK_EQ(m[0].a, 0x93d);
    CHECK_EQ(m[0].b, 0);
    CHECK_EQ(m[0].unit, pod);
    CHECK_EQ(m[1].b, 1);
    CHECK_EQ(m[1].unit, fort);
    // Die Türen bleiben nach der Sequenz, stehen genau auf ihren Einträgen und sind nicht wählbar.
    REQUIRE(s.units.find(pod) != nullptr);
    CHECK_NEAR(s.units.find(pod)->position.x, 539.7, 0.2);
    CHECK_NEAR(s.units.find(pod)->position.y, 1143.4, 0.2);
    CHECK(s.units.find(pod)->kind == units::UnitKind::Object);
    CHECK(s.units.find(pod)->has(units::UnitNoSelect));
    CHECK(s.units.find(fort)->anim == units::UnitAnim::Special);  // 0x23b
    CHECK(s.removed.empty());

    const units::UnitId trooper = s.actor("Leutnant", units::UnitStrikeTeam);
    (void)start_sequence(s.q, 3, "Export/SSE/c1m6/c1m6s4.SSE", game::kSequenceCamera, trooper);
    s.step();
    REQUIRE(s.spawned.size() == 3u);
    CHECK_EQ(static_cast<int>(s.spawned[2].type), 0xd5);  // ST_UNIT_TYPE_TERRAN_MI_OWEN
    CHECK(s.spawned[2].side == units::Side::Human);
    const units::UnitId owen = s.spawned_ids[2];
    m = s.messages();
    REQUIRE(m.size() == 4u);
    CHECK_EQ(m[2].a, 0x93d);
    CHECK_EQ(m[2].b, 2);  // Rolle 2: Owen (c1m6.cpp roles_)
    CHECK_EQ(m[2].unit, owen);
    CHECK_EQ(m[3].a, 0x93f);
    const units::Unit* o = s.units.find(owen);
    REQUIRE(o != nullptr);
    CHECK(o->has(units::UnitStrikeTeam));
    CHECK(o->has(units::UnitScripted));  // hängt an "Col Owen"
    CHECK(!o->has(units::UnitNoSelect));
    CHECK_NEAR(o->position.x, 537.9, 0.2);
    // Owen läuft ab 5,3 s ("running running" an seinem Eintrag).
    s.steps(180);
    CHECK(s.units.find(owen)->anim == units::UnitAnim::Run);
    CHECK(s.units.find(pod)->anim == units::UnitAnim::Special);  // OpenDropPod bei 4,2 s
    s.steps(140);
    CHECK_EQ(s.count(EventKind::SequenceEnded), 2);
    o = s.units.find(owen);
    REQUIRE(o != nullptr);                // bleibt für den Weg zu SS3
    CHECK(!o->has(units::UnitScripted));  // der Spieler führt ihn
    CHECK(o->anim == units::UnitAnim::Idle);
    CHECK(!s.units.find(trooper)->has(units::UnitScripted));
    CHECK(!s.cameras.empty());
    CHECK(!s.cameras.back().has_value());
    CHECK_EQ(s.messages().back().a, 0x93e);  // OwenSpeak
}

TEST("mission: Sequenz Kamerafolge C1M2 DropShip: Posen, Freigabe bei Ende und Abbruch, Abbau ohne Rückruf") {
    if (test::data_dir().empty()) SKIP("RESTTA_DATA fehlt");
    const std::string path = "Export/SSE/c1m2/DropShip.SSE";
    // Ende: Posen ab dem ersten Tick, genau eine Freigabe am Schluss der Folge, danach nichts mehr.
    Stage s(true);
    (void)start_sequence(s.q, 0, path, game::kSequenceCamera);
    std::vector<int> poses_per_tick, releases_at;
    int tick = 0;
    for (; tick < 1200 && s.count(EventKind::SequenceEnded) == 0; ++tick) {
        const size_t before = s.cameras.size();
        s.step();
        int poses = 0;
        for (size_t i = before; i < s.cameras.size(); ++i) {
            if (s.cameras[i])
                ++poses;
            else
                releases_at.push_back(tick);
        }
        poses_per_tick.push_back(poses);
    }
    CHECK_EQ(s.count(EventKind::SequenceEnded), 1);
    REQUIRE(!s.cameras.empty());
    CHECK(s.cameras.front().has_value());
    CHECK(!s.cameras.back().has_value());
    // Je Tick mindestens eine Pose, solange keine Freigabe kam.
    REQUIRE(!releases_at.empty());
    for (int i = 1; i < releases_at.front(); ++i) CHECK(poses_per_tick[static_cast<size_t>(i)] >= 1);
    // Nach der letzten Freigabe keine Pose mehr, auch nicht in späteren Ticks.
    const size_t calls = s.cameras.size();
    s.steps(100);
    CHECK_EQ(s.cameras.size(), calls);
    // Die Pose blickt von der Komponente "Camera" auf ihr Ziel (nicht auf sich selbst).
    const CameraLook first = *s.cameras.front();
    CHECK(length(first.target - first.eye) > 1.0f);

    // Abbruch mitten in der Fahrt: sofort frei.
    Stage a(true);
    (void)start_sequence(a.q, 0, path, game::kSequenceCamera);
    a.steps(100);
    REQUIRE(a.cameras.back().has_value());
    a.stop(0);
    a.step();
    CHECK(!a.cameras.back().has_value());
    const size_t after = a.cameras.size();
    a.steps(10);
    CHECK_EQ(a.cameras.size(), after);

    // Abbau der Sequenzen (Ende des Einsatzes) mitten in der Fahrt: kein Rückruf (der Besitzer räumt die Ansicht).
    Stage d(true);
    (void)start_sequence(d.q, 0, path, game::kSequenceCamera);
    d.steps(100);
    const size_t at_end = d.cameras.size();
    d.player.reset();
    CHECK_EQ(d.cameras.size(), at_end);
    CHECK(d.cameras.back().has_value());

    // Ohne kSequenceCamera kommt nie ein Aufruf.
    Stage n(true);
    (void)start_sequence(n.q, 0, path);
    n.steps(1100);
    CHECK(n.cameras.empty());
}

TEST("mission: Sequenz C2M3Terran: Statisten anlegen, animieren, verbergen, entfernen") {
    Stage s;
    s.texts["a.sse"] =
        def(4800, 4) + "[C0]\nName=Scene Root\nNCK=1\nN0=0\nN0C0=7 \"C2M3Terran\" \"T\" \" \"\n" +
        line_component(1, "Troop05", 4800, 0, 0, 3000, 0) +
        "NCK=2\nN0=0\nN0C0=8 \"T\" \"CreateAndBindNewTerran\" \"ST_UNIT_TYPE_TERRAN_MI_0 Troop05\"\n"
        "N0C1=8 \"T\" \"SetTerranState\" \"running running Troop05\"\nN0C2=8 \"T\" \"LockZToTerrain\" \"true "
        "Troop05\"\n"
        "N1=2400\nN1C0=8 \"T\" \"DestroyNewTerran\" \"Troop05\"\n" +
        line_component(2, "Troop06", 4800, 0, 100, 3000, 100) +
        "NCK=1\nN0=0\nN0C0=8 \"T\" \"CreateAndBindNewTerran\" \"ST_UNIT_TYPE_TERRAN_MI_0 Troop06\"\n" +
        line_component(3, "Civ01", 4800, 500, 500, 500, 500) +
        "NCK=2\nN0=0\nN0C0=8 \"T\" \"BindTerran\" \"Civ01\"\nN0C1=8 \"T\" \"HideTerran\" \"true Civ01\"\n"
        // ORIGINAL: ein Wort allein ("false") bleibt ohne Wirkung (0x503800 Fall 5), erst mit Eintrag wird gezeigt.
        "N1=3200\nN1C0=8 \"T\" \"RestoreTerranPos\" \" \"\nN1C1=8 \"T\" \"HideTerran\" \"false\"\n"
        "N1C2=8 \"T\" \"HideTerran\" \"false Civ01\"\n";
    const units::UnitId civ = s.actor("Zivilist");
    s.units.find(civ)->place({80.0f, 90.0f, 1.0f}, 0.0f);
    (void)start_sequence(s.q, 1, "a.sse", 0, civ);
    s.step();
    REQUIRE(s.spawned.size() == 2u);
    CHECK_EQ(s.spawned[0].type_name, std::string("ST_UNIT_TYPE_TERRAN_MI_0"));
    CHECK(s.spawned[0].side == units::Side::Human);
    const units::UnitId first = s.spawned_ids[0], second = s.spawned_ids[1];
    CHECK(s.units.find(first)->has(units::UnitNoSelect));
    CHECK(s.units.find(first)->has(units::UnitInvulnerable));  // Statist: keine Verluste durch die Fahrt
    CHECK(s.units.find(civ)->has(units::UnitHidden));
    s.steps(10);
    CHECK_NEAR(s.units.find(civ)->position.x, 5.0, 1e-4);  // ab dem nächsten Tick am Eintrag Civ01
    const units::Unit* u = s.units.find(first);
    CHECK(u->anim == units::UnitAnim::Run);
    CHECK(u->position.x > 1.0f);
    CHECK_NEAR(u->position.z, 7.0, 1e-4);  // LockZToTerrain: Boden
    CHECK_NEAR(u->yaw, 0.0, 1e-4);         // Blick in die Bewegung (+x)
    CHECK(u->velocity.x > 1.0f);           // Tempo für die Laufbewegung
    // Ein anderes System setzt die Animation zurück: die Sequenz hält sie, ohne sie neu zu beginnen.
    const uint64_t since = u->anim_since_tick;
    s.units.find(first)->set_anim(units::UnitAnim::Idle, s.tick);
    s.step();
    CHECK(s.units.find(first)->anim == units::UnitAnim::Run);
    CHECK_EQ(s.units.find(first)->anim_since_tick, since);
    s.steps(5);  // 2400 erreicht
    CHECK(s.units.find(first) == nullptr);
    CHECK(s.units.find(second) != nullptr);
    s.steps(5);  // 3200: RestoreTerranPos, dann führt der Eintrag ihn wieder
    CHECK(!s.units.find(civ)->has(units::UnitHidden));
    s.steps(20);
    CHECK_EQ(s.count(EventKind::SequenceEnded), 1);
    CHECK(s.units.find(second) == nullptr);  // am Ende alle Statisten weg
    CHECK(!s.units.find(civ)->has(units::UnitScripted));
    CHECK(s.player->running().empty());
}

TEST("mission: Sequenz bindet für das Skript (C1M4 Transporter): fahren, Blick zum Lenkpunkt, lösen") {
    Stage s;
    s.texts["t.sse"] = def(4800, 3) + "[C0]\nName=Scene Root\n" +
                       "[C1]\nName=MITransport13\nTarget=Steer\nNPK=2\nP0=0 0 0 0 0 0 0 1000 2000 0\n"
                       "P1=4800 0 0 0 0 0 0 1000 5000 0\n" +
                       line_component(2, "Steer", 4800, 1000, 3000, 1000, 6000);
    units::Unit t;
    t.kind = units::UnitKind::Vehicle;
    const units::UnitId truck = s.units.add(t);
    (void)start_sequence(s.q, 2, "t.sse");
    s.rate(2, 0.0f);
    s.signal("c1m4_sse_attach", 2, 1, truck);  // Index 1: MITransport13
    s.step();
    const units::Unit* u = s.units.find(truck);
    CHECK_NEAR(u->position.x, 10.0, 1e-4);
    CHECK_NEAR(u->position.y, 20.0, 1e-4);
    CHECK_NEAR(u->yaw, 1.5707963, 1e-4);  // zum Lenkpunkt (+y)
    CHECK(u->has(units::UnitScripted));
    s.steps(5);
    CHECK_NEAR(s.units.find(truck)->position.y, 20.0, 1e-4);  // Rate 0: steht
    s.rate(2, 1.0f);
    s.steps(15);
    const float y = s.units.find(truck)->position.y;
    CHECK(y > 25.0f);
    s.signal("c1m4_sse_detach", 2, 1, truck);
    s.step();
    s.steps(5);
    CHECK_NEAR(s.units.find(truck)->position.y, y, 1e-4);
    CHECK(!s.units.find(truck)->has(units::UnitScripted));
    // Unbekannte Marke und falscher Index: ohne Wirkung.
    s.signal("c9m9_sse_attach", 2, 0, truck);
    s.signal("c1m4_sse_attach", 2, 7, truck);
    s.step();
    CHECK(!s.units.find(truck)->has(units::UnitScripted));
}

TEST("mission: Sequenz bindet mit SequenceAttach/SequenceDetach (13.73), auch zusammen mit der alten Marke") {
    Stage s;
    s.texts["t.sse"] = def(9600, 3) + "[C0]\nName=Scene Root\n" +
                       line_component(1, "MITransport13", 9600, 1000, 2000, 1000, 32000) +
                       line_component(2, "Eng02", 9600, 9000, 9000, 9000, 9000);
    units::Unit t;
    t.kind = units::UnitKind::Vehicle;
    const units::UnitId truck = s.units.add(t);
    const units::UnitId eng = s.actor("Pionier");
    (void)start_sequence(s.q, 4, "t.sse");
    const auto send = [&](EventKind kind, int index, units::UnitId unit, int id) {
        GameEvent e;
        e.kind = kind;
        e.a = id;
        e.b = index;
        e.unit = unit;
        s.q.push(std::move(e));
    };
    const auto attach = [&](int index, units::UnitId unit, int id = 4) {
        send(EventKind::SequenceAttach, index, unit, id);
    };
    const auto detach = [&](int index, units::UnitId unit, int id = 4) {
        send(EventKind::SequenceDetach, index, unit, id);
    };
    // Index 1 der Namensliste, die zur Sequenz passt: MITransport13 (C1M4); Index 1 von C1M5 ist "Eng02".
    attach(1, truck);
    s.signal("c1m4_sse_attach", 4, 1, truck);  // alte Marke dazu wie c1m45_attach.h: ändert nichts mehr
    s.step();
    CHECK(s.units.find(truck)->has(units::UnitScripted));
    CHECK_NEAR(s.units.find(truck)->position.x, 10.0, 1e-4);
    CHECK_EQ(s.player->running()[0].objects.size(), size_t{1});
    s.steps(10);
    CHECK(s.units.find(truck)->position.y > 25.0f);
    // Andere Kennung oder falsches Objekt: ohne Wirkung.
    detach(1, truck, 5);
    detach(1, eng);
    s.step();
    CHECK(s.units.find(truck)->has(units::UnitScripted));
    detach(1, truck);
    s.signal("c1m4_sse_detach", 4, 1, truck);
    s.step();
    CHECK(!s.units.find(truck)->has(units::UnitScripted));
    const float y = s.units.find(truck)->position.y;
    s.steps(5);
    CHECK_NEAR(s.units.find(truck)->position.y, y, 1e-4);
    // Eine Sequenz mit "Eng01" bis "Eng03" nimmt die Liste von C1M5.
    s.texts["e.sse"] = def(4800, 2) + "[C0]\nName=Scene Root\n" + line_component(1, "Eng03", 4800, 700, 800, 700, 800);
    (void)start_sequence(s.q, 6, "e.sse");
    attach(2, eng, 6);
    s.step();
    CHECK_NEAR(s.units.find(eng)->position.x, 7.0, 1e-4);
    // C3M3 bindet den Lastwagen mit Index 0 an "Truck" (ohne alte Marke).
    s.texts["l.sse"] = def(4800, 2) + "[C0]\nName=Scene Root\n" + line_component(1, "Truck", 4800, 300, 400, 300, 400);
    units::Unit l;
    l.kind = units::UnitKind::Vehicle;
    const units::UnitId lorry = s.units.add(l);
    (void)start_sequence(s.q, 9, "l.sse");
    attach(0, lorry, 9);
    s.step();
    CHECK(s.units.find(lorry)->has(units::UnitScripted));
    CHECK_NEAR(s.units.find(lorry)->position.x, 3.0, 1e-4);
}

TEST("mission: Sequenz Anhalten, Türen, Kapsel und Entfernen (C1M5)") {
    Stage s;
    s.texts["ss4.sse"] = def(960, 3) +
                         "[C0]\nName=Scene Root\nNCK=2\nN0=0\nN0C0=7 \"ssc1m5ss4\" \"T\" \" \"\n"
                         "N1=320\nN1C0=8 \"T\" \"Pause\" \" \"\n" +
                         line_component(1, "Eng01", 960, 0, 0, 900, 0) +
                         "NCK=1\nN0=640\nN0C0=8 \"T\" \"DestroyUnit\" \" \"\n" +
                         line_component(2, "Civilian01", 960, 0, 100, 900, 100);
    const units::UnitId eng = s.actor("Pionier"), civ = s.actor("Zivilistin");
    (void)start_sequence(s.q, 3, "ss4.sse");
    s.signal("c1m5_sse_attach", 3, 0, eng);
    s.signal("c1m5_sse_attach", 3, 3, civ);
    s.step();
    s.steps(20);
    REQUIRE(s.player->running().size() == 1u);
    CHECK_EQ(s.player->running()[0].rate, 0.0);  // "Pause": wartet auf die Mission
    CHECK(s.units.find(eng) != nullptr);
    s.rate(3, 1.0f);
    s.steps(2);
    CHECK(s.units.find(eng) == nullptr);  // DestroyUnit bei 640
    CHECK(s.units.find(civ) != nullptr);
    s.steps(2);
    CHECK_EQ(s.count(EventKind::SequenceEnded), 1);
    CHECK(s.units.find(civ) == nullptr);  // am Ende entfernt (Nachricht 2 der Klasse)

    // ss2: der zweite Darsteller ist die Kapseltür, OpenDropPod öffnet sie; ssc1m5Init setzt den ersten an PodDoor_B.
    Stage d;
    d.texts["ss2.sse"] = def(320, 1) +
                         "[C0]\nName=Scene Root\nNCK=2\nN0=0\nN0C0=7 \"ssc1m5ss2\" \"T\" \" \"\n"
                         "N1=160\nN1C0=8 \"T\" \"OpenDropPod\" \" \"\n";
    d.texts["init.sse"] = def(160, 2) + "[C0]\nName=Scene Root\nNCK=1\nN0=0\nN0C0=7 \"ssc1m5Init\" \"T\" \" \"\n" +
                          line_component(1, "PodDoor_B", 160, 20890, 77350, 20890, 77350);
    const units::UnitId pod = d.actor("Kapsel");
    (void)start_sequence(d.q, 0, "init.sse", 0, pod);
    d.step();
    CHECK_NEAR(d.units.find(pod)->position.x, 208.9, 1e-3);
    CHECK(!d.units.find(pod)->has(units::UnitScripted));
    (void)start_sequence(d.q, 1, "ss2.sse", 0, units::kNoUnit, pod);
    d.steps(4);
    CHECK(d.units.find(pod)->anim == units::UnitAnim::Special);
    CHECK(d.messages().empty());
}

TEST("mission: Sequenz Klassen von Kapitel 2 und 3: Türen mit 0x93c, Zug an Punkten, Meldungen am Ende") {
    {
        Stage s;
        s.texts["init.sse"] = def(160, 5) + "[C0]\nName=Scene Root\nNCK=1\nN0=0\nN0C0=7 \"SSC2M3INIT\" \"T\" \" \"\n" +
                              line_component(1, "GenericDoor_1", 160, 100, 0, 100, 0) +
                              line_component(2, "GenericDoor_2", 160, 200, 0, 200, 0) +
                              line_component(3, "GenericDoor_3", 160, 300, 0, 300, 0) +
                              line_component(4, "PowerStationDoor_1", 160, 400, 0, 400, 0);
        (void)start_sequence(s.q, 0, "init.sse");
        s.steps(3);
        REQUIRE(s.spawned.size() == 4u);
        CHECK_EQ(s.spawned[0].model, std::string("Export/Pows/c2m3_baseDoor.pow"));
        CHECK_EQ(s.spawned[3].model, std::string("Export/Pows/c2m3powrstatndoor.pow"));
        const auto m = s.messages();
        REQUIRE(m.size() == 4u);
        for (const GameEvent& e : m) CHECK_EQ(e.a, 0x93c);
        CHECK_EQ(m[3].b, 1);
        CHECK_EQ(m[3].unit, s.spawned_ids[3]);
        CHECK(s.removed.empty());
    }
    {
        // SSC3M1SS1: Soldaten nach Platz an Point01.., am Ende frei und 0x93b; SSC2M6SS3 hält an.
        Stage s;
        s.texts["intro.sse"] = def(320, 3) + "[C0]\nName=Scene Root\nNCK=1\nN0=0\nN0C0=7 \"SSC3M1SS1\" \"T\" \" \"\n" +
                               line_component(1, "Point01", 320, 1000, 0, 1000, 0) +
                               line_component(2, "Point03", 320, 3000, 0, 3000, 0);
        units::Unit a;
        a.flags = units::UnitStrikeTeam;
        a.platoon_slot = 38;  // Platz 2 des Zugs
        const units::UnitId id = s.units.add(a);
        (void)start_sequence(s.q, 0, "intro.sse");
        s.step();
        CHECK_NEAR(s.units.find(id)->position.x, 30.0, 1e-4);
        CHECK(s.units.find(id)->has(units::UnitScripted));
        s.steps(4);
        CHECK(!s.units.find(id)->has(units::UnitScripted));
        REQUIRE(s.messages().size() == 1u);
        CHECK_EQ(s.messages()[0].a, 0x93b);

        s.texts["p.sse"] = def(160, 1) + "[C0]\nName=Scene Root\nNCK=1\nN0=0\nN0C0=7 \"SSC2M6SS3\" \"T\" \" \"\n";
        (void)start_sequence(s.q, 1, "p.sse");
        s.steps(10);
        REQUIRE(s.player->running().size() == 1u);
        CHECK_EQ(s.player->running()[0].rate, 0.0);
        s.signal("c2m6_transports", 0, 0, units::kNoUnit);  // a = 0: nichts
        s.step();
        CHECK_EQ(s.player->running()[0].rate, 0.0);
        s.signal("c2m6_transports", 1, 0, units::kNoUnit);  // Marke des Skripts C2M6 (0xc19)
        s.steps(3);
        CHECK(s.player->running().empty());
    }
    {
        // SSC3M1SS2: Peatree zum Ansehen verschwindet am Ende, der Soldat kommt mit 0x93d dazu.
        Stage s;
        s.texts["pea.sse"] = def(320, 3) +
                             "[C0]\nName=Scene Root\nNCK=2\nN0=0\nN0C0=7 \"SSC3M1SS2\" \"T\" \" \"\n"
                             "N1=160\nN1C0=8 \"T\" \"Talk\" \" \"\n" +
                             line_component(1, "Point01", 320, 0, 0, 0, 0) +
                             line_component(2, "Sgt_Peatree", 320, 500, 500, 500, 500);
        const units::UnitId lt = s.actor("Leutnant");
        (void)start_sequence(s.q, 0, "pea.sse", 0, lt);
        s.step();
        REQUIRE(s.spawned.size() == 1u);
        CHECK_EQ(static_cast<int>(s.spawned[0].type), 0x81);
        const units::UnitId shown = s.spawned_ids[0];
        s.steps(4);
        CHECK(s.units.find(shown) == nullptr);
        REQUIRE(s.spawned.size() == 2u);
        CHECK_EQ(static_cast<int>(s.spawned[1].type), 0x7a);
        const units::Unit* real = s.units.find(s.spawned_ids[1]);
        REQUIRE(real != nullptr);
        CHECK(real->has(units::UnitStrikeTeam));
        CHECK(!real->has(units::UnitScripted));
        const auto m = s.messages();
        REQUIRE(m.size() == 2u);
        CHECK_EQ(m[0].a, 0x940);
        CHECK_EQ(m[1].a, 0x93d);
        CHECK_EQ(m[1].unit, real->id);
        // Die Meldung kommt vor dem Ende der Sequenz an (c3m1 legt sonst selbst einen zweiten Sergeant an).
        size_t message_at = 0, ended_at = 0;
        for (size_t i = 0; i < s.got.size(); ++i) {
            if (s.got[i].kind == EventKind::SequenceMessage && s.got[i].a == 0x93d) message_at = i;
            if (s.got[i].kind == EventKind::SequenceEnded) ended_at = i;
        }
        CHECK(message_at < ended_at);
        // Abbruch: keine Meldung und kein neuer Soldat.
        Stage x;
        x.texts["pea.sse"] = s.texts["pea.sse"];
        (void)start_sequence(x.q, 0, "pea.sse");
        x.step();
        x.stop(0);
        x.step();
        CHECK_EQ(x.spawned.size(), size_t{1});
        CHECK_EQ(x.removed.size(), size_t{1});
        for (const GameEvent& e : x.messages()) CHECK_EQ(e.a, 0x940);  // nur Talk aus dem ersten Schritt
    }
    {
        // SSC3M7SS1: Zug an "CAM TARG" absetzen (launch_v), am Ende 0x93a.
        Stage s;
        s.texts["i.sse"] = def(160, 2) + "[C0]\nName=Scene Root\nNCK=1\nN0=0\nN0C0=7 \"SSC3M7SS1\" \"T\" \" \"\n" +
                           line_component(1, "CAM TARG", 160, 700, 800, 700, 800);
        (void)start_sequence(s.q, 0, "i.sse");
        s.steps(3);
        const auto launch = std::find_if(s.got.begin(), s.got.end(), [](const GameEvent& e) {
            return e.kind == EventKind::ScriptSignal && e.text == "launch_v";
        });
        REQUIRE(launch != s.got.end());
        CHECK_NEAR(launch->pos.x, 7.0, 1e-4);
        REQUIRE(s.messages().size() == 1u);
        CHECK_EQ(s.messages()[0].a, 0x93a);
    }
}

TEST("mission: Sequenz alle .sse der Installation laufen zu Ende, ohne Statisten oder gefesselte Einheiten") {
    if (test::data_dir().empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(test::data_dir());
    std::vector<std::string> paths;
    const auto is_sse = [](const std::string& n) {
        return n.size() > 4 && files::iequals(std::string_view(n).substr(n.size() - 4), ".sse");
    };
    for (const std::string& name : fs.list("export/sse")) {
        if (is_sse(name)) paths.push_back("export/sse/" + name);
        for (const std::string& file : fs.list("export/sse/" + name))
            if (is_sse(file)) paths.push_back("export/sse/" + name + "/" + file);
    }
    CHECK_EQ(paths.size(), size_t{135});
    for (const std::string& path : paths) {
        Stage s(true);
        const units::UnitId a = s.actor("erster"), b = s.actor("zweiter");
        (void)start_sequence(s.q, 1, path, game::kSequenceCamera, a, b);
        s.step();
        int limit = 20000;
        while (!s.player->running().empty() && limit-- > 0) {
            if (s.player->running()[0].rate == 0.0) s.rate(1, 1.0f);
            s.step();
            // Schleifen enden nie: nach einer Länge abbrechen.
            if (!s.player->running().empty() &&
                static_cast<double>(s.tick) * 160.0 > s.player->running()[0].length + 3200.0)
                s.stop(1);
        }
        if (!s.player->running().empty()) test::fail(__FILE__, __LINE__, path + ": läuft weiter");
        if (!s.cameras.empty() && s.cameras.back().has_value()) test::fail(__FILE__, __LINE__, path + ": Kamera");
        s.units.for_each([&](const units::Unit& u) {
            if (u.has(units::UnitScripted)) test::fail(__FILE__, __LINE__, path + ": Einheit bleibt gefesselt");
        });
    }
}
