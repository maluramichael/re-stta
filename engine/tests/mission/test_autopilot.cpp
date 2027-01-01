// Tests des Autopiloten (mission/autopilot.h, Entscheidung 13.46) mit echter UnitList, EventQueue und
// mission::DirectCommandSink: Auswahl wie das HUD, Befehle wie die Gesten, Lesebefehle, Eingabesperre,
// Entwicklerbefehle nur mit --dev, waitcmd.
#include "../test.h"

#include "core/debug_commands.h"
#include "core/debug_script.h"
#include "game/ground_target.h"
#include "mission/autopilot.h"
#include "mission/units.h"
#include "ui/ingame/hud_table.h"

#include <string>
#include <vector>

using namespace restta;
namespace units = game::units;

static_assert(mission::kAutopilotFormations == ui::ingame::kFormCount,
              "der Autopilot kennt dieselben Formationen wie das HUD");

namespace {

constexpr bool kDevCommands = true;  // Autopilot mit --dev
constexpr bool kLineNumbers = true;  // Runner meldet Zeilennummern

// Was make() von einer Einheit wissen muss.
struct UnitSpec {
    units::UnitKind kind = units::UnitKind::Soldier;
    units::Side side = units::Side::Human;
    float x = 0.0f;
    float y = 0.0f;
    uint32_t flags = 0;
    units::TypeId type = units::kNoType;
};

units::Unit make(const UnitSpec& s) {
    units::Unit u;
    u.kind = s.kind;
    u.side = s.side;
    u.type = s.type;
    u.flags = s.flags;
    u.health = u.max_health = 100.0f;
    u.place({s.x, s.y, 0.0f}, 0.0f);
    return u;
}

units::Unit soldier(float x, float y, uint32_t extra = 0) {
    return make({units::UnitKind::Soldier, units::Side::Human, x, y, units::UnitStrikeTeam | extra});
}

// Ein Einsatz im Kleinen: Strike-Team 1 (Leutnant), 2, 3 (tot), 4 (verborgen); 5 Major (nicht im Team); Gegner 6 nahes
// Wanzenloch, 7 fernes Wanzenloch, 8 Bug, 9 Zielscheibe.
struct World {
    units::UnitList list;
    game::EventQueue events;
    mission::DirectCommandSink sink{list, &events};
    debug::Registry reg;
    mission::Autopilot pilot;
    std::vector<std::string> lines;
    debug::Outcome::Kind kind = debug::Outcome::Kind::Done;

    explicit World(bool dev = false)
        : pilot(
              list, sink, events, nullptr,
              [](float x, float y) -> std::optional<float> {
                  if (x < -500.0f || x > 500.0f || y < -500.0f || y > 500.0f) return std::nullopt;
                  return 2.5f;
              },
              dev) {
        list.add(soldier(0, 0, units::UnitLeader));
        list.add(soldier(2, 0));
        list.add(soldier(4, 0, units::UnitDead));
        list.add(soldier(6, 0, units::UnitHidden));
        units::Unit major = make({units::UnitKind::Soldier, units::Side::Human, 1, 5});
        major.label = "Major";
        major.squads = 1u << 2;
        list.add(major);
        const auto hole = [&](float x) {
            return make(
                {units::UnitKind::Structure, units::Side::Computer, x, 0, units::UnitNoSelect, mission::kTypeBughole});
        };
        list.add(hole(40));
        list.add(hole(90));
        list.add(make({units::UnitKind::Bug, units::Side::Computer, 20, 0, 0, 13}));
        units::Unit target = make({units::UnitKind::Structure, units::Side::Computer, 10, 10, units::UnitNoSelect, 42});
        target.label = "Ziel1";
        list.add(target);
        pilot.register_debug(reg);
    }

    units::Unit& unit(units::UnitId id) { return *list.find(id); }

    bool call(const std::string& line) {
        auto p = debug::parse_line(line);
        REQUIRE(p.ok());
        const debug::Handler* h = reg.find(p->name);
        REQUIRE(h != nullptr);
        debug::Output out;
        const debug::Outcome o = (*h)(p->args, out);
        kind = o.kind();
        lines = out.lines();
        if (kind == debug::Outcome::Kind::Failed) lines.push_back(o.message());
        return kind == debug::Outcome::Kind::Done;
    }
    bool said(const std::string& text) const { return debug::any_line_contains(lines, text); }
    int count(game::EventKind k) const {
        int n = 0;
        for (const game::GameEvent& e : events.events()) n += e.kind == k ? 1 : 0;
        return n;
    }
    std::vector<units::UnitId> selected() const { return list.selected(); }
};

using Ids = std::vector<units::UnitId>;

}  // namespace

TEST("mission: autopilot meldet seine Befehle an, Entwicklerbefehle nur mit --dev") {
    const World w;
    for (const char* name : {"select", "order", "team", "nearest", "waitcmd"}) CHECK(w.reg.find(name) != nullptr);
    CHECK(w.reg.find("teleport") == nullptr);
    CHECK(w.reg.find("god") == nullptr);
    const World dev(true);
    CHECK(dev.reg.find("teleport") != nullptr);
    CHECK(dev.reg.find("god") != nullptr);
    CHECK(!dev.pilot.dev_used());

    // Mit dem Einsatz verschwinden die Befehle.
    debug::Registry reg;
    {
        units::UnitList list;
        game::EventQueue events;
        mission::DirectCommandSink sink(list, &events);
        mission::Autopilot pilot(list, sink, events, nullptr, nullptr, kDevCommands);
        pilot.register_debug(reg);
        CHECK(!reg.list().empty());
    }
    CHECK(reg.list().empty());
}

TEST("mission: autopilot select team wählt nur das lebende, sichtbare Strike-Team") {
    World w;
    w.unit(5).flags |= units::UnitSelected;  // alte Auswahl fällt weg
    CHECK(w.call("select team"));
    CHECK(w.selected() == (Ids{1, 2}));
    CHECK(w.said("gewählt: 2"));
    CHECK(w.said("übergangen: 3(tot),4(verborgen)"));
    REQUIRE(w.count(game::EventKind::SelectionChanged) == 1);
    CHECK_EQ(w.events.events().back().a, 2);
}

TEST("mission: autopilot select leader, unit, label, squad und Listen") {
    World w;
    CHECK(w.call("select leader"));
    CHECK(w.selected() == (Ids{1}));
    CHECK(w.call("select unit:2,label:major,unit:2"));
    CHECK(w.selected() == (Ids{2, 5}));
    CHECK(w.call("select squad:2"));
    CHECK(w.selected() == (Ids{5}));
    CHECK(w.call("select \"label:Major\""));
    CHECK(w.selected() == (Ids{5}));
    // Was ein Spieler nicht wählen kann, bleibt ungewählt (Gegner, Tote).
    CHECK(w.call("select unit:8"));
    CHECK(w.selected().empty());
    CHECK(w.said("übergangen: 8(fremd)"));
    CHECK(w.call("select unit:3"));
    CHECK(w.said("gewählt: 0"));
    // Schreibfehler scheitern und lassen die Auswahl stehen.
    CHECK(w.call("select team"));
    for (const char* bad : {"select", "select alle", "select unit:99", "select unit:x", "select label:Niemand",
                            "select squad:10", "select team leader", "select team,"}) {
        CHECK(!w.call(bad));
        CHECK(w.selected() == (Ids{1, 2}));
    }
}

TEST("mission: autopilot order move erzeugt Move mit Bodenhöhe und Formation") {
    World w;
    CHECK(w.call("select team"));
    CHECK(w.call("order move 12.5,-3 4"));
    for (const units::UnitId id : {1u, 2u}) {
        const units::UnitOrder& o = w.unit(id).order;
        CHECK(o.kind == units::OrderKind::Move);
        CHECK_NEAR(o.point.x, 12.5f, 1e-5);
        CHECK_NEAR(o.point.y, -3.0f, 1e-5);
        CHECK_NEAR(o.point.z, 2.5f, 1e-5);
        CHECK_EQ(o.formation, 4);
    }
    CHECK(w.unit(5).order.kind == units::OrderKind::None);
    CHECK_EQ(w.count(game::EventKind::OrderIssued), 2);
    CHECK(w.said("an: 1,2"));
    CHECK(w.said("einheiten: 2"));

    // Ohne F und ohne "order formation" keine Formation; "X,Y,Z" wie aus "nodes", Z zählt nicht.
    CHECK(w.call("order move 1,2,99"));
    CHECK_EQ(w.unit(1).order.formation, -1);
    CHECK_NEAR(w.unit(1).order.point.z, 2.5f, 1e-5);

    CHECK(w.call("order formation 7"));
    REQUIRE(w.count(game::EventKind::HudState) == 1);
    CHECK_EQ(w.events.events().back().a, 0x80);
    CHECK(w.call("order move 3,3"));
    CHECK_EQ(w.unit(2).order.formation, 7);
    CHECK(w.call("order move 3,3 0"));  // F gilt nur für diesen Befehl
    CHECK_EQ(w.unit(2).order.formation, 0);
    CHECK(w.call("order move 3,3"));
    CHECK_EQ(w.unit(2).order.formation, 7);

    const uint32_t serial = w.sink.serial();
    for (const char* bad : {"order", "order move", "order move 1", "order move a,b", "order move 1,2 8",
                            "order move 9000,0", "order formation 8", "order formation", "order tanzen"})
        CHECK(!w.call(bad));
    CHECK_EQ(w.sink.serial(), serial);
}

TEST("mission: autopilot order attack auf Wanzenloch, nächsten Gegner und Boden") {
    World w;
    CHECK(w.call("select team"));
    CHECK(w.call("order attack unit:7"));
    CHECK(w.unit(1).order.kind == units::OrderKind::Attack);
    CHECK_EQ(w.unit(1).order.target, 7u);
    CHECK_NEAR(w.unit(1).order.point.x, 90.0f, 1e-5);

    CHECK(w.call("order attack nearest:bughole"));
    CHECK_EQ(w.unit(2).order.target, 6u);
    CHECK(w.call("order attack nearest:bug"));
    CHECK_EQ(w.unit(2).order.target, 8u);
    CHECK(w.call("order attack label:ziel1"));
    CHECK_EQ(w.unit(2).order.target, 9u);
    // The ground: the attack button gives no order there (docs/engine/attack-ground.md), the running one stays.
    CHECK(w.call("order attack 5,-6"));
    CHECK_EQ(w.unit(2).order.target, 9u);
    CHECK(w.call("order attack 21,1"));  // an enemy within 5 m is the target
    CHECK_EQ(w.unit(2).order.target, 8u);
    // Artillery is the shot at a point: the event of the HUD, game::WeaponSystem gives the order.
    CHECK(w.call("order artillery 5,-6"));
    CHECK(w.said("einheiten: 0"));  // nobody has a launcher in hand
    CHECK_EQ(w.count(game::EventKind::SpecialCommand), 0);
    w.unit(2).weapons[0].type = 160;
    CHECK(w.call("order artillery 5,-6"));
    CHECK(w.said("einheiten: 1"));
    REQUIRE(w.count(game::EventKind::SpecialCommand) == 1);
    const game::GameEvent& shot = w.events.events().back();
    CHECK_EQ(shot.a, game::kSpecialArtillery);
    CHECK_EQ(shot.other, units::kNoUnit);
    CHECK_NEAR(shot.pos.y, -6.0f, 1e-5);
    CHECK(w.call("order artillery unit:7"));
    CHECK_EQ(w.events.events().back().other, 7u);
    CHECK(!w.call("order artillery"));

    // Totes oder verborgenes Ziel: wie ein Klick ins Leere, kein Befehl.
    w.unit(6).flags |= units::UnitDead;
    w.unit(7).flags |= units::UnitHidden;
    const uint32_t serial = w.sink.serial();
    CHECK(w.call("order attack unit:6"));
    CHECK(w.said("ziel: - (tot)"));
    CHECK(w.call("order attack unit:7"));
    CHECK(w.said("(verborgen)"));
    CHECK(w.call("order attack nearest:bughole"));
    CHECK(w.said("(keins da)"));
    w.list.remove(8);
    CHECK(w.call("order attack unit:8"));
    CHECK(w.said("(entfernt)"));
    CHECK_EQ(w.sink.serial(), serial);

    CHECK(!w.call("order attack unit:2"));  // eigene Einheit
    CHECK(!w.call("order attack unit:50"));
    CHECK(!w.call("order attack nearest:baum"));
    CHECK(!w.call("order attack label:niemand"));
    CHECK(!w.call("order attack"));
}

TEST("mission: autopilot gleiche Labels, nearest vom Ort der Auswahl") {
    World w;
    units::Unit twin = make({units::UnitKind::Structure, units::Side::Computer, 11, 11, 0, 42});
    twin.label = "Ziel1";
    const units::UnitId second = w.list.add(twin);
    w.unit(9).flags |= units::UnitDead;
    CHECK(w.call("select team"));
    CHECK(w.call("order attack label:Ziel1"));
    CHECK_EQ(w.unit(1).order.target, second);
    // Die Auswahl steht beim fernen Wanzenloch.
    w.unit(5).place({85, 0, 0}, 0.0f);
    CHECK(w.call("select label:Major"));
    CHECK(w.call("order attack nearest:bughole"));
    CHECK_EQ(w.unit(5).order.target, 7u);
    // nearest ... sel misst wie der Angriffsbefehl von der Auswahl, ohne sel vom Team.
    CHECK(w.call("nearest bughole sel"));
    CHECK(w.said("kennung: 7"));
    // nearest:ART@X,Y misst vom Punkt: ein Spieler klickt den Gegner dort, nicht den neben der Auswahl.
    CHECK(w.call("order attack nearest:bughole@0,0"));
    CHECK_EQ(w.unit(5).order.target, 6u);
}

TEST("mission: autopilot übergeht Einheiten mit UnitScripted, ohne Auswahl kein Befehl") {
    World w;
    CHECK(w.call("order move 1,1"));
    CHECK_EQ(w.sink.serial(), 0u);
    CHECK(w.said("einheiten: 0"));

    CHECK(w.call("select team"));
    w.unit(2).flags |= units::UnitScripted;
    CHECK(w.call("order move 1,1"));
    CHECK(w.unit(1).order.kind == units::OrderKind::Move);
    CHECK(w.unit(2).order.kind == units::OrderKind::None);
    CHECK(w.said("einheiten: 1"));
    CHECK(w.said("übergangen: 2(skript)"));
}

TEST("mission: autopilot follow, stop, hold und Verhalten") {
    World w;
    CHECK(w.call("select unit:2"));
    CHECK(w.call("order follow label:Major"));
    CHECK(w.unit(2).order.kind == units::OrderKind::Follow);
    CHECK_EQ(w.unit(2).order.target, 5u);
    CHECK(w.call("order stop"));
    CHECK(w.unit(2).order.kind == units::OrderKind::Stop);
    CHECK(w.call("order hold"));
    CHECK(w.unit(2).order.kind == units::OrderKind::Hold);
    CHECK(w.call("order behaviour Stealth"));
    CHECK(w.unit(2).behaviour == units::Behaviour::Stealth);
    CHECK(w.unit(2).order.kind == units::OrderKind::Hold);  // Verhalten ist kein Auftrag
    CHECK(w.call("order behaviour berserk"));
    CHECK(w.unit(2).behaviour == units::Behaviour::Berserk);
    CHECK_EQ(w.count(game::EventKind::ModeChanged), 2);
    CHECK(!w.call("order behaviour wild"));
    CHECK(!w.call("order behaviour"));
    CHECK(!w.call("order stop jetzt"));
}

TEST("mission: autopilot order use klickt ein bedienbares Tor, ohne Auswahl, sonst nichts") {
    World w;
    units::Unit gate = make({units::UnitKind::Object, units::Side::Computer, 30, 30, units::UnitNoSelect});
    gate.label = "DoorPoint1";
    const units::UnitId id = w.list.add(gate);
    CHECK(w.call("order use label:DoorPoint1"));
    CHECK(w.said("nicht bedienbar"));
    CHECK(w.said("einheiten: 0"));
    CHECK_EQ(w.count(game::EventKind::UnitUsed), 0);
    w.unit(id).flags |= units::UnitUsable;
    CHECK(w.selected().empty());
    CHECK(w.call("order use label:DoorPoint1"));
    CHECK(w.said("befehl: bedienen"));
    CHECK_EQ(w.count(game::EventKind::UnitUsed), 1);
    for (const game::GameEvent& e : w.events.events())
        if (e.kind == game::EventKind::UnitUsed) CHECK_EQ(e.unit, id);
    CHECK(w.call("order use unit:" + std::to_string(id)));
    CHECK_EQ(w.count(game::EventKind::UnitUsed), 2);
    // Verborgen (zerstört): nichts zum Anklicken. Unbekanntes Label ist ein Fehler.
    w.unit(id).flags |= units::UnitHidden;
    CHECK(w.call("order use label:DoorPoint1"));
    CHECK(w.said("verborgen"));
    CHECK_EQ(w.count(game::EventKind::UnitUsed), 2);
    CHECK(!w.call("order use label:Nirgends"));
    CHECK(!w.call("order use"));
}

TEST("mission: autopilot tut bei gesperrter Eingabe nichts") {
    World w;
    CHECK(w.call("select leader"));
    bool open = false;
    w.pilot.set_input_gate([&] { return open; });
    for (const char* line : {"select team", "order move 1,1", "order attack unit:6", "order attack 1,1", "order stop",
                             "order formation 2", "order behaviour stealth"}) {
        CHECK(w.call(line));
        CHECK(w.said("eingabe: gesperrt"));
    }
    CHECK(w.selected() == (Ids{1}));
    CHECK_EQ(w.sink.serial(), 0u);
    CHECK_EQ(w.count(game::EventKind::HudState), 0);
    CHECK(!w.call("order move"));  // Schreibfehler fallen trotzdem auf
    CHECK(w.call("team"));         // Lesen geht
    open = true;
    CHECK(w.call("order stop"));
    CHECK(w.unit(1).order.kind == units::OrderKind::Stop);
}

TEST("mission: autopilot nearest fighter übergeht Arbeiter und Fangbug") {
    World w;
    const units::UnitId worker = w.list.add(make({units::UnitKind::Bug, units::Side::Computer, 5, 0, 0, 27}));
    const units::UnitId capture = w.list.add(make({units::UnitKind::Bug, units::Side::Computer, 6, 0, 0, 16}));
    CHECK(w.call("nearest bug"));
    CHECK(w.said("kennung: " + std::to_string(worker)));  // die Arbeiterin steht am nächsten, kämpft aber nie
    CHECK(w.call("nearest fighter"));
    CHECK(w.said("kennung: 8"));
    CHECK(w.call("nearest fighter 25"));
    CHECK(w.said("innerhalb: ja"));
    CHECK(w.call("nearest fighter 15"));
    CHECK(w.said("innerhalb: nein"));
    // Nach Typ: nur Bugs dieses Typs (der Tanker ist Typ 25), auch als Ziel eines Befehls.
    CHECK(w.call("nearest type:27"));
    CHECK(w.said("kennung: " + std::to_string(worker)));
    CHECK(w.call("nearest type:13"));
    CHECK(w.said("kennung: 8"));
    CHECK(w.call("nearest type:99"));
    CHECK(w.said("kennung: -"));
    CHECK(!w.call("nearest type:x"));
    CHECK(w.call("select leader"));
    CHECK(w.call("order attack nearest:type:13"));
    CHECK(w.unit(1).order.target == 8);
    w.unit(8).flags |= units::UnitDead;
    CHECK(w.call("nearest fighter 100"));
    CHECK(w.said("kennung: -"));  // nur noch Arbeiter und Fangbug
    CHECK(w.call("select leader"));
    CHECK(w.call("order attack nearest:fighter"));
    CHECK(w.said("einheiten: 0"));  // wie beim Klick ohne Ziel
    CHECK(w.call("order attack nearest:bug"));
    CHECK(w.unit(1).order.target == worker);
    CHECK(w.unit(capture).alive());
}

TEST("mission: autopilot team und nearest lesen nur") {
    World w;
    CHECK(w.call("select leader"));
    CHECK(w.call("order move 8,8"));
    const uint32_t serial = w.sink.serial();
    const uint64_t seq = w.events.next_seq();
    CHECK(w.call("team"));
    CHECK(w.said("soldat: unit:1 lage=0.00,0.00,0.00 gesundheit=100.0/100.0 auftrag=bewegen ziel=0"));
    CHECK(w.said("soldat: unit:3 lage=4.00,0.00,0.00 gesundheit=0.0/100.0"));
    CHECK(!w.said("unit:5"));  // Major gehört nicht zum Strike-Team
    CHECK(w.said("lebend: 3"));
    CHECK(w.said("tot: 1"));
    CHECK(w.said("gewählt: 1"));
    CHECK(w.said("in_bewegung: 1"));
    CHECK(w.said("schwerpunkt: 2.67,0.00"));
    CHECK(!w.said("dev: ja"));
    // Auch wer ohne Bewegungsauftrag läuft (Anmarsch eines Angriffs), ist unterwegs.
    w.unit(2).order.kind = units::OrderKind::Attack;
    w.unit(2).state = units::UnitState::Moving;
    CHECK(w.call("team"));
    CHECK(w.said("in_bewegung: 2"));

    CHECK(w.call("nearest bughole"));
    CHECK(w.said("kennung: 6"));
    CHECK(w.said("anzahl: 2"));
    CHECK(w.said("typ: 34"));
    CHECK(w.call("nearest bughole 80,0"));
    CHECK(w.said("kennung: 7"));
    CHECK(w.said("abstand: 10.0"));
    // Mit Radius meldet der Befehl, ob der nächste Gegner so nah steht (Abstand 10 reicht bei 10, nicht bei 9,9).
    CHECK(w.call("nearest bughole 80,0 10"));
    CHECK(w.said("innerhalb: ja"));
    CHECK(w.call("nearest bughole 80,0 9.9"));
    CHECK(w.said("innerhalb: nein"));
    CHECK(w.call("nearest bughole 1000"));  // Radius ohne Punkt: vom Schwerpunkt des Teams
    CHECK(w.said("innerhalb: ja"));
    CHECK(w.call("nearest bughole 80,0"));
    CHECK(!w.said("innerhalb:"));  // ohne Radius keine Angabe
    CHECK(!w.call("nearest bughole 80,0 10 5"));
    CHECK(w.call("nearest bug"));
    CHECK(w.said("kennung: 8"));
    CHECK(w.call("nearest structure"));
    CHECK(w.said("kennung: 9"));
    CHECK(w.said("anzahl: 3"));
    w.unit(8).flags |= units::UnitDead;
    CHECK(w.call("nearest bug"));
    CHECK(w.said("kennung: -"));
    CHECK(w.said("anzahl: 0"));
    CHECK(w.call("nearest bug 50"));  // kein Gegner: nie innerhalb
    CHECK(w.said("innerhalb: nein"));
    CHECK(!w.call("nearest"));
    CHECK(!w.call("nearest baum"));
    CHECK(!w.call("team alle"));
    CHECK_EQ(w.sink.serial(), serial);
    CHECK_EQ(w.events.next_seq(), seq);
    CHECK(w.selected() == (Ids{1}));
}

TEST("mission: autopilot teleport und god wirken nur mit --dev und merken sich die Benutzung") {
    World w(true);
    CHECK(!w.call("teleport unit:2"));
    CHECK(!w.call("teleport 2 1,1"));
    CHECK(!w.call("teleport unit:3 1,1"));  // tot
    CHECK(!w.call("god vielleicht"));
    CHECK(!w.pilot.dev_used());

    CHECK(w.call("teleport unit:2 30,40"));
    CHECK(w.pilot.dev_used());
    CHECK_NEAR(w.unit(2).position.x, 30.0f, 1e-5);
    CHECK_NEAR(w.unit(2).position.z, 2.5f, 1e-5);
    CHECK_NEAR(w.unit(2).draw_position.at(DrawTime{}).x, 30.0f, 1e-5);

    w.unit(1).flags |= units::UnitInvulnerable;  // vom Skript
    CHECK(w.call("god on"));
    CHECK(w.said("einheiten: 2"));  // 2 und 4; 3 ist tot, 1 war es schon
    CHECK(w.unit(2).has(units::UnitInvulnerable));
    CHECK(!w.unit(5).has(units::UnitInvulnerable));
    CHECK(w.call("god off"));
    CHECK(!w.unit(2).has(units::UnitInvulnerable));
    CHECK(w.unit(1).has(units::UnitInvulnerable));
    CHECK(w.call("team"));
    CHECK(w.said("dev: ja"));
}

TEST("mission: autopilot waitcmd wartet auf die Ausgabe und läuft ab") {
    World w;
    debug::Runner runner(w.reg, "Skript", kLineNumbers);
    runner.add_text("select team\norder move 20,0\nwaitcmd \"team\" \"in_bewegung: 0\" 100\norder stop\n");
    debug::Output out;
    for (int i = 0; i < 3; ++i) CHECK(runner.step(out) == debug::Runner::State::Waiting);
    w.unit(1).order.kind = units::OrderKind::None;
    CHECK(runner.step(out) == debug::Runner::State::Waiting);
    w.unit(2).order.kind = units::OrderKind::None;
    CHECK(runner.step(out) == debug::Runner::State::Idle);
    CHECK(w.unit(1).order.kind == units::OrderKind::Stop);

    debug::Runner never(w.reg, "Skript", kLineNumbers);
    never.add_line("waitcmd \"nearest bug\" \"kennung: -\" 2");
    debug::Output err;
    (void)never.step(err);
    (void)never.step(err);
    CHECK(never.step(err) == debug::Runner::State::Failed);
    CHECK(debug::any_line_contains(err.lines(), "Zeitüberschreitung"));
}

TEST("mission: autopilot heal und repair melden SpecialCommand für den passenden Spezialisten") {
    World w;
    w.unit(2).type = 120;  // Sanitäter
    CHECK(w.call("select unit:2"));
    CHECK(w.call("order heal unit:1"));
    CHECK(w.said("einheiten: 1"));
    CHECK_EQ(w.count(game::EventKind::SpecialCommand), 1);
    CHECK(w.call("order repair unit:1"));  // kein Combat Engineer in der Auswahl
    CHECK(w.said("einheiten: 0"));
    CHECK_EQ(w.count(game::EventKind::SpecialCommand), 1);
    CHECK(!w.call("order heal"));
}

TEST("mission: autopilot airstrike meldet SpecialCommand nur für den gewählten Leutnant") {
    World w;
    w.unit(1).flags |= units::UnitLeader;
    w.unit(2).flags &= ~static_cast<uint32_t>(units::UnitLeader);
    CHECK(w.call("select unit:2"));
    CHECK(w.call("order airstrike 20,30"));
    CHECK(w.said("einheiten: 0"));
    CHECK_EQ(w.count(game::EventKind::SpecialCommand), 0);
    CHECK(w.call("select unit:1"));
    CHECK(w.call("order airstrike 20,30"));
    CHECK(w.said("einheiten: 1"));
    CHECK(w.call("order airstrike unit:2"));
    CHECK_EQ(w.count(game::EventKind::SpecialCommand), 2);
    CHECK(!w.call("order airstrike"));
}

TEST("mission: autopilot mines and detonate only for a selected Combat Engineer") {
    World w;
    CHECK(w.call("select unit:2"));
    CHECK(w.call("order mines 20,30"));
    CHECK(w.said("einheiten: 0"));
    CHECK(w.call("order detonate"));
    CHECK_EQ(w.count(game::EventKind::SpecialCommand), 0);
    w.unit(2).type = 116;
    CHECK(w.call("order mines 20,30"));
    CHECK(w.said("einheiten: 1"));
    CHECK(w.call("order detonate"));
    CHECK_EQ(w.count(game::EventKind::SpecialCommand), 2);
    CHECK(!w.call("order mines"));
    CHECK(!w.call("order detonate 1,2"));
}

TEST("mission: autopilot cloak only for selected MISt soldiers") {
    World w;
    CHECK(w.call("select unit:2"));
    CHECK(w.call("order cloak"));
    CHECK(w.said("einheiten: 0"));
    CHECK_EQ(w.count(game::EventKind::SpecialCommand), 0);
    w.unit(2).type = units::TypeId{124};
    CHECK(w.call("order cloak"));
    CHECK(w.said("einheiten: 1"));
    CHECK_EQ(w.count(game::EventKind::SpecialCommand), 1);
    CHECK(!w.call("order cloak unit:3"));
}

TEST("mission: autopilot medevac only for a selected medic and a fallen soldier") {
    World w;
    CHECK(w.call("select unit:2"));
    w.unit(2).type = units::TypeId{120};
    w.unit(3).flags &= ~static_cast<uint32_t>(units::UnitDead);
    CHECK(w.call("order medevac unit:3"));
    CHECK(w.said("einheiten: 0"));
    w.unit(3).flags |= units::UnitDead;
    CHECK(w.call("order medevac unit:3"));
    CHECK(w.said("einheiten: 1"));
    CHECK_EQ(w.count(game::EventKind::SpecialCommand), 1);
    w.unit(2).type = units::TypeId{122};
    CHECK(w.call("order medevac unit:3"));
    CHECK_EQ(w.count(game::EventKind::SpecialCommand), 1);
    CHECK(!w.call("order medevac"));
}

TEST("mission: autopilot snipe only for a selected MISt") {
    World w;
    CHECK(w.call("select unit:2"));
    CHECK(w.call("order snipe"));
    CHECK(w.said("einheiten: 0"));
    CHECK_EQ(w.count(game::EventKind::SpecialCommand), 0);
    for (const units::TypeId mist : {units::TypeId{124}, units::TypeId{125}}) {
        w.unit(2).type = mist;
        CHECK(w.call("order snipe"));
        CHECK(w.said("einheiten: 1"));
    }
    CHECK_EQ(w.count(game::EventKind::SpecialCommand), 2);
    CHECK(!w.call("order snipe unit:3"));
}
