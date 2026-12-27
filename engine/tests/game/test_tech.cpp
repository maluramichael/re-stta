// Tech items (game/tech.h): one case per item, with the values of st_db_attr.txt typed into an attribute table of their
// own, so the cases run without game data.
#include "test.h"

#include "game/tech.h"
#include "mission/commands.h"

#include <initializer_list>
#include <vector>

using namespace restta;
using namespace restta::game;
using game::units::kNoUnit;
using game::units::TypeId;
using game::units::Unit;
using game::units::UnitId;

namespace {

constexpr TypeId kBooster1 = 0xd0, kBooster2 = 0xd1;

struct Values {
    float acc = 0, arm = 0, hp = 0, range = 0;
};

void row(units::AttrTable& attr, TypeId t, const Values& v) {
    const auto i = static_cast<size_t>(t);
    attr.rows[i].id = t;
    attr.rows[i].stats.acc = v.acc;
    attr.rows[i].stats.arm = v.arm;
    attr.rows[i].stats.hp = v.hp;
    attr.rows[i].stats.range = v.range;
    attr.present[i] = true;
}

units::AttrTable items() {
    units::AttrTable attr;
    row(attr, kNerveGasType, {.arm = 30, .hp = 30, .range = 5});
    row(attr, 0xcc, {.acc = 5});
    row(attr, 0xcd, {.acc = 10});
    row(attr, 0xce, {.range = 5});
    row(attr, 0xcf, {.range = 10});
    row(attr, kBooster1, {.hp = 25});
    row(attr, kBooster2, {.hp = 50});
    return attr;
}

struct Field {
    units::AttrTable attr = items();
    units::UnitList list;
    EventQueue events;
    NovaBombSystem nova;
    TechSystem tech;
    mission::DirectCommandSink commands{list, &events};
    UnitId soldier = kNoUnit, hole = kNoUnit;
    bool hole_open = true;
    uint64_t tick = 0, cursor = 0;
    std::vector<GameEvent> bombs, used;  // NovaBomb, TechUsed
    std::vector<AreaHit> hits;
    std::vector<int> sounds;
    std::vector<UnitId> closed;

    explicit Field(TypeId item)
        : tech(attr, nova,
               {[this](UnitId id) { return id == hole && hole_open; },
                [this](UnitId id, UnitId) {
                    closed.push_back(id);
                    hole_open = false;
                },
                [this](units::UnitList&, EventQueue&, const AreaHit& h, uint64_t) { hits.push_back(h); },
                [this](int effect, vec3) { sounds.push_back(effect); }}) {
        Unit s;
        s.place({0, 0, 0}, 0);
        s.side = units::Side::Human;
        s.health = 40;
        s.max_health = 100;
        s.tech[0].type = item;
        soldier = list.add(s);
        Unit h;
        h.place({30, 0, 0}, 0);
        h.type = units::kBugholeType;
        h.side = units::Side::Computer;
        hole = list.add(h);
    }
    Unit& unit() { return *list.find(soldier); }
    void use(vec3 point = {}, UnitId target = kNoUnit) {
        mission::Command c;
        c.kind = mission::CommandKind::Tech;
        c.units = {soldier};
        c.weapon = 0;
        c.point = point;
        c.target = target;
        commands.issue(c);
    }
    void step(int n = 1) {
        for (int i = 0; i < n; ++i) {
            events.begin_tick(++tick);
            tech.tick(list, events, tick);
            nova.tick(list, events, tick);
            events.read(cursor, [&](const GameEvent& e) {
                if (e.kind == EventKind::NovaBomb) bombs.push_back(e);
                if (e.kind == EventKind::TechUsed) used.push_back(e);
            });
        }
    }
};

}  // namespace

TEST("game: Tech targeting system: ACC of the table, both marks and two slots") {
    const units::AttrTable attr = items();
    CHECK_EQ(tech_bonus(0xcc, units::kNoType, attr).acc, 5.0f);
    CHECK_EQ(tech_bonus(0xcd, units::kNoType, attr).acc, 10.0f);
    CHECK_EQ(tech_bonus(0xcc, 0xcd, attr).acc, 15.0f);
    CHECK_EQ(tech_bonus(0xcd, units::kNoType, attr).range, 0.0f);
    CHECK(!tech_has_use(0xcc));  // no button function, as in the original
}

TEST("game: Tech field binoculars: RANGE of the table, nothing for other items") {
    const units::AttrTable attr = items();
    CHECK_EQ(tech_bonus(0xce, units::kNoType, attr).range, 5.0f);
    CHECK_EQ(tech_bonus(units::kNoType, 0xcf, attr).range, 10.0f);
    CHECK_EQ(tech_bonus(kBooster1, kNerveGasType, attr).range, 0.0f);
    CHECK(!tech_has_use(0xcf));
}

TEST("game: Tech combat booster heals its percentage once and leaves the order") {
    for (const auto& [type, health] : {std::pair{kBooster1, 65.0f}, std::pair{kBooster2, 90.0f}}) {
        Field f(type);
        f.unit().order.kind = units::OrderKind::Move;
        f.use();
        f.step();
        CHECK_EQ(f.unit().health, health);
        CHECK(f.unit().tech[0].used);
        CHECK(f.unit().order.kind == units::OrderKind::Move);
        f.use();
        f.step();
        CHECK_EQ(f.unit().health, health);
    }
    Field f(kBooster2);
    f.unit().health = 80;
    f.use();
    f.step();
    CHECK_EQ(f.unit().health, 100.0f);  // not above the maximum
}

TEST("game: Tech nerve gas: walk to 15 m, throw, the hole closes and the cloud acts within 5 m") {
    Field f(kNerveGasType);
    f.use({30, 0, 0}, f.hole);
    f.step();
    CHECK(f.unit().order.kind == units::OrderKind::UseTech);
    CHECK_EQ(f.unit().order.target, f.hole);
    CHECK_EQ(tech_reach(f.unit()), kGasReach);
    CHECK(f.tech.gas().empty());  // 30 m away: still walking
    f.unit().position = {16, 0, 0};
    f.step();
    REQUIRE(f.tech.gas().size() == 1);
    CHECK(f.unit().tech[0].used);
    CHECK(f.unit().order.kind == units::OrderKind::None);
    CHECK(f.closed.empty());
    f.step(40);  // 14 m at 15 m/s
    REQUIRE(f.closed.size() == 1);
    CHECK_EQ(f.closed[0], f.hole);
    CHECK(f.tech.gas()[0].landed);
    CHECK(f.tech.gas()[0].position == vec3(30, 0, 0));
    REQUIRE(f.sounds.size() == 1);
    CHECK_EQ(f.sounds[0], kGasSound);
    f.hits.clear();
    f.unit().position = {26, 0, 0};  // 4 m from the hole
    f.step();
    bool hit = false;
    for (const AreaHit& h : f.hits) {
        CHECK_EQ(h.source, kNerveGasType);
        CHECK_EQ(h.distance, 0.0f);
        hit = hit || h.target == f.soldier;
    }
    CHECK(hit);
}

TEST("game: Tech nerve gas is kept when the hole is not open") {
    Field f(kNerveGasType);
    f.hole_open = false;
    f.use({30, 0, 0}, f.hole);
    f.step();
    CHECK(f.unit().order.kind == units::OrderKind::None);
    CHECK(!f.unit().tech[0].used);
    f.use({30, 0, 0}, f.soldier);  // not a hole at all
    f.step();
    CHECK(!f.unit().tech[0].used);
}

TEST("game: Tech nova bomb: walk to 2 m of the point, then it lies at the soldier and goes off") {
    Field f(kNovaBombType);
    f.use({10, 0, 0});
    f.step();
    CHECK(f.unit().order.kind == units::OrderKind::UseTech);
    CHECK_EQ(tech_reach(f.unit()), kNovaPlaceReach);
    CHECK_EQ(f.nova.laid(), 0);
    f.unit().position = {8.5f, 0, 0};
    f.step();
    CHECK_EQ(f.nova.laid(), 1);
    CHECK(f.unit().tech[0].used);
    CHECK(f.unit().order.kind == units::OrderKind::None);
    f.step(static_cast<int>(kNovaBombFuseTicks) + 1);
    CHECK_EQ(f.nova.detonated(), 1);
    REQUIRE(f.bombs.size() == 2);
    CHECK(f.bombs[0].pos == vec3(8.5f, 0, 0));
}

TEST("game: Tech command takes no used or empty slot") {
    Field f(kNovaBombType);
    f.unit().tech[0].used = true;
    f.use({1, 0, 0});
    CHECK_EQ(f.commands.last_count(), 0);
    f.unit().tech[0] = {};
    f.use({1, 0, 0});
    CHECK_EQ(f.commands.last_count(), 0);
}

TEST("game: Tech every item sends one TechUsed with the soldier who used it") {
    for (const TypeId item : {kBooster1, kNerveGasType, kNovaBombType}) {
        Field f(item);
        f.unit().position = {16, 0, 0};  // close enough for the gas, the bomb is laid where he stands
        f.use(item == kNerveGasType ? vec3{30, 0, 0} : vec3{16, 0, 0}, item == kNerveGasType ? f.hole : kNoUnit);
        f.step(5);
        f.use({16, 0, 0}, f.hole);  // the slot is used up
        f.step(5);
        REQUIRE(f.used.size() == 1);
        CHECK_EQ(f.used[0].unit, f.soldier);
        CHECK_EQ(f.used[0].a, static_cast<int32_t>(item));
    }
}
