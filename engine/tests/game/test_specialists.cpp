// Heilen und Reparatur (game/specialists.h, docs/engine.md): Angebot je Typ, Reichweite, Raten, Zielliste, Abbruch
// und das Ereignis SpecialCommand.
#include "test.h"

#include "game/specialists.h"

#include <unordered_map>

using namespace restta;
using game::SpecialistSystem;
using game::units::OrderKind;
using game::units::Unit;
using game::units::UnitAnim;
using game::units::UnitId;
using game::units::UnitList;

namespace {

constexpr game::units::TypeId kRifle = 122, kEngineer = 116, kMedic = 120;

struct World {
    UnitList units;
    game::EventQueue events;
    std::unordered_map<UnitId, float> armor;
    SpecialistSystem sys{SpecialistSystem::Armor{[this](const Unit& u) {
                                                     game::units::Vitals v;
                                                     v.armor_max = 30.0f;
                                                     const auto it = armor.find(u.id);
                                                     v.armor = it == armor.end() ? v.armor_max : it->second;
                                                     return v;
                                                 },
                                                 [this](const Unit& u, float a) { armor[u.id] = a; }}};
    uint64_t tick = 0, cursor = 0;
    std::vector<game::GameEvent> treated;  // UnitHealed and UnitRepaired

    UnitId add(game::units::TypeId type, float x, float health = 50.0f) {
        Unit u;
        u.type = type;
        u.kind = game::units::UnitKind::Soldier;
        u.side = game::units::Side::Human;
        u.health = health;
        u.max_health = 50.0f;
        u.place({x, 0.0f, 0.0f}, 0.0f);
        return units.add(u);
    }
    Unit& at(UnitId id) { return *units.find(id); }
    // n Ticks zu 0,1 s.
    void step(int n) {
        for (int i = 0; i < n; ++i) {
            events.begin_tick(++tick);
            sys.tick(units, events, 0.1f, tick);
            events.read(cursor, [this](const game::GameEvent& e) {
                if (e.kind == game::EventKind::UnitHealed || e.kind == game::EventKind::UnitRepaired)
                    treated.push_back(e);
            });
        }
    }
};

}  // namespace

TEST("specialists: nur Sanitäter heilen und nur Combat Engineers reparieren") {
    CHECK(game::treatment_of(120) == OrderKind::Heal);
    CHECK(game::treatment_of(121) == OrderKind::Heal);
    CHECK(game::treatment_of(116) == OrderKind::Repair);
    CHECK(game::treatment_of(117) == OrderKind::Repair);
    CHECK(!game::treatment_of(kRifle).has_value());
}

TEST("specialists: Heilen füllt 10 Punkte je Sekunde bis zum Höchstwert und endet dann") {
    World w;
    const UnitId medic = w.add(kMedic, 0.0f);
    const UnitId hurt = w.add(kRifle, 4.9f, 35.0f);
    CHECK_EQ(w.sys.command(w.units, OrderKind::Heal, {medic}, hurt), 1);
    CHECK(w.at(medic).order.kind == OrderKind::Heal);
    w.step(10);
    CHECK_NEAR(w.at(hurt).health, 45.0f, 1e-3f);
    CHECK(w.at(medic).anim == UnitAnim::Treat);
    w.step(10);
    CHECK_NEAR(w.at(hurt).health, 50.0f, 0.0f);
    CHECK(w.at(medic).order.kind == OrderKind::None);
    CHECK(w.at(medic).anim == UnitAnim::Idle);
}

TEST("specialists: Reichweite ist weniger als 5 m in der Ebene") {
    World w;
    const UnitId medic = w.add(kMedic, 0.0f);
    const UnitId hurt = w.add(kRifle, 5.0f, 10.0f);
    w.sys.command(w.units, OrderKind::Heal, {medic}, hurt);
    w.step(10);
    CHECK_NEAR(w.at(hurt).health, 10.0f, 0.0f);
    CHECK(w.at(medic).order.kind == OrderKind::Heal);  // geht heran (mission::MovementSystem)
    w.at(hurt).place({4.9f, 0.0f, 20.0f}, 0.0f);       // die Höhe zählt nicht
    w.step(10);
    CHECK_NEAR(w.at(hurt).health, 20.0f, 1e-3f);
}

TEST("specialists: weitere Ziele hängen an, ein anderer Befehl beendet die Behandlung") {
    World w;
    const UnitId medic = w.add(kMedic, 0.0f);
    const UnitId first = w.add(kRifle, 1.0f, 49.0f);
    const UnitId second = w.add(kRifle, 2.0f, 10.0f);
    w.sys.command(w.units, OrderKind::Heal, {medic}, first);
    CHECK_EQ(w.sys.command(w.units, OrderKind::Heal, {medic}, second), 1);
    CHECK_EQ(w.at(medic).order.target, first);
    w.step(11);
    CHECK_NEAR(w.at(first).health, 50.0f, 0.0f);
    CHECK_EQ(w.at(medic).order.target, second);
    const float before = w.at(second).health;
    CHECK(before > 10.0f);
    w.at(medic).order = {};
    w.at(medic).order.kind = OrderKind::Move;
    w.step(10);
    CHECK_NEAR(w.at(second).health, before, 0.0f);
    CHECK(w.at(medic).anim == UnitAnim::Idle);
    CHECK(w.at(medic).order.kind == OrderKind::Move);
}

TEST("specialists: ohne Bedarf, falscher Typ oder fremde Seite gibt es keinen Auftrag") {
    World w;
    const UnitId medic = w.add(kMedic, 0.0f);
    const UnitId rifle = w.add(kRifle, 1.0f);
    const UnitId full = w.add(kRifle, 2.0f);
    const UnitId enemy = w.add(kRifle, 3.0f, 10.0f);
    w.at(enemy).side = game::units::Side::Computer;
    CHECK_EQ(w.sys.command(w.units, OrderKind::Heal, {medic}, full), 0);
    CHECK_EQ(w.sys.command(w.units, OrderKind::Heal, {medic}, enemy), 0);
    CHECK_EQ(w.sys.command(w.units, OrderKind::Heal, {rifle}, enemy), 0);
    CHECK_EQ(w.sys.command(w.units, OrderKind::Repair, {medic}, full), 0);
    CHECK(w.at(medic).order.kind == OrderKind::None);
}

TEST("specialists: Reparatur füllt die Panzerung um 5 Punkte je Sekunde") {
    World w;
    const UnitId eng = w.add(kEngineer, 0.0f);
    const UnitId hurt = w.add(kRifle, 3.0f);
    w.armor[hurt] = 22.0f;
    CHECK_EQ(w.sys.command(w.units, OrderKind::Repair, {eng}, hurt), 1);
    w.step(10);
    CHECK_NEAR(w.armor[hurt], 27.0f, 1e-3f);
    CHECK(w.at(eng).anim == UnitAnim::Treat);
    w.step(10);
    CHECK_NEAR(w.armor[hurt], 30.0f, 0.0f);
    CHECK(w.at(eng).order.kind == OrderKind::None);
}

TEST("specialists: das Ereignis SpecialCommand geht an die Auswahl") {
    World w;
    const UnitId medic = w.add(kMedic, 0.0f);
    const UnitId other = w.add(121, 1.0f);
    const UnitId hurt = w.add(kRifle, 2.0f, 20.0f);
    w.units.select(medic);
    w.units.select(other);
    game::GameEvent e;
    e.kind = game::EventKind::SpecialCommand;
    e.unit = medic;
    e.other = hurt;
    e.a = game::kSpecialHeal;
    e.b = 1;
    w.events.push(e);
    w.step(1);
    CHECK(w.at(medic).order.kind == OrderKind::Heal);
    CHECK(w.at(other).order.kind == OrderKind::Heal);
    CHECK_NEAR(w.at(hurt).health, 22.0f, 1e-3f);  // beide heilen
}

TEST("specialists: one UnitHealed per finished treatment, with patient, medic and points") {
    World w;
    const UnitId medic = w.add(kMedic, 0.0f);
    const UnitId first = w.add(kRifle, 1.0f, 45.0f);
    const UnitId second = w.add(kRifle, 2.0f, 10.0f);
    w.sys.command(w.units, OrderKind::Heal, {medic}, first);
    w.sys.command(w.units, OrderKind::Heal, {medic}, second);
    w.step(3);
    CHECK(w.treated.empty());  // still treating the first one
    w.step(3);
    REQUIRE(w.treated.size() == 1);
    CHECK(w.treated[0].kind == game::EventKind::UnitHealed);
    CHECK_EQ(w.treated[0].unit, first);
    CHECK_EQ(w.treated[0].other, medic);
    CHECK_NEAR(w.treated[0].value, 5.0f, 1e-3f);
    w.at(medic).order = {};  // interrupted: the second one gets what was restored so far
    w.step(3);
    REQUIRE(w.treated.size() == 2);
    CHECK_EQ(w.treated[1].unit, second);
    CHECK_NEAR(w.treated[1].value, w.at(second).health - 10.0f, 1e-3f);
}

TEST("specialists: one UnitRepaired per finished repair") {
    World w;
    const UnitId eng = w.add(kEngineer, 0.0f);
    const UnitId hurt = w.add(kRifle, 3.0f);
    w.armor[hurt] = 22.0f;
    w.sys.command(w.units, OrderKind::Repair, {eng}, hurt);
    w.step(30);
    REQUIRE(w.treated.size() == 1);
    CHECK(w.treated[0].kind == game::EventKind::UnitRepaired);
    CHECK_EQ(w.treated[0].unit, hurt);
    CHECK_EQ(w.treated[0].other, eng);
    CHECK_NEAR(w.treated[0].value, 8.0f, 1e-3f);
}
