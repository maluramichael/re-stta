// Tests for the sniper scope (game/sniper.h): who can open it, aim and zoom, the shot with its interval, rounds and the
// side of the target, the box that closes in, leaving, the debug commands. With RESTTA_DATA the values of the rifle.
#include "test.h"

#include "core/debug_commands.h"
#include "game/sniper.h"
#include "game/units/attr_table.h"
#include "game/units/type_catalog.h"
#include "game/weapon_table.h"
#include "weapon_test_support.h"

#include <cmath>
#include <vector>

using namespace restta;
using namespace restta::game;
using namespace restta::game::units;

namespace {

constexpr TypeId kMist = 124;
constexpr TypeId kSoldier = 122;
constexpr TypeId kRifle = 190;
constexpr TypeId kRifleAmmo = 7;
constexpr TypeId kSniperAmmo = 210;
constexpr TypeId kBug = 13;  // brain bug
constexpr float kDamage = 40.0f;
constexpr int kRounds = 12;
constexpr float kScale = 1.1f;

AttrRecord& row(AttrTable& t, TypeId id, uint32_t flags) {
    t.present[static_cast<size_t>(id)] = true;
    AttrRecord& r = t.rows[static_cast<size_t>(id)];
    r.id = id;
    r.flags = flags;
    return r;
}

void add_weapon(AttrTable& t, TypeId id, TypeId ammo, float rounds) {
    AttrRecord& w = row(t, id, kFlagPlayerItem | kFlagWeapon | kFlagInstantDamage);
    w.stats.hp = w.stats.arm = -kDamage;
    w.stats.range = kScopeRange;
    w.stats.spd = 0.5f;  // every 2 s
    w.stats.ammo = -1;
    w.num_clips = 1;
    w.links = {ammo};
    row(t, ammo, kFlagAmmo).stats.ammo = rounds;
}

AttrTable make_attr() {
    AttrTable t;
    for (const TypeId id : {kMist, kSoldier}) row(t, id, kFlagTerran).stats.hp = 100;
    row(t, kBug, kFlagArachnid).stats.hp = 1000;
    add_weapon(t, kSniperRifleType, kSniperAmmo, kRounds);
    add_weapon(t, kRifle, kRifleAmmo, 150);
    return t;
}

struct World {
    AttrTable attr = make_attr();
    WeaponMods mods;
    TypeCatalog catalog{type_table()};
    MsvcRand rng{1};
    ProjectileSystem proj{attr, mods};
    WeaponSystem weapons{{catalog, attr, mods, rng, proj}};
    SniperSystem sniper{weapons, proj, rng, kScale};
    UnitList units;
    EventQueue events;
    FrameTime time;
    uint64_t tick = 0;
    int sounds = 0;
    int last_sound = 0;

    World() {
        sniper.set_sound([this](int effect, vec3) { ++sounds, last_sound = effect; });
    }
    UnitId soldier(TypeId type, std::vector<TypeId> carried, vec3 pos = {}) {
        const UnitId id = units.add(make_unit({type, UnitKind::Soldier, Side::Human, pos, 100.0f}));
        weapons.equip(*units.find(id), carried);
        return id;
    }
    UnitId bug(vec3 pos) { return units.add(make_unit({kBug, UnitKind::Bug, Side::Computer, pos, 1000.0f, 2.0f})); }
    Unit& at(UnitId id) { return *units.find(id); }
    void step(int n = 1, const ScopeInput& in = {}) {
        for (int i = 0; i < n; ++i) {
            ++tick;
            events.begin_tick(tick);
            sniper.steer(units, in, tick);
            weapons.tick(units, events, time, tick);
            sniper.tick({units, events, time.seconds, tick});
        }
    }
    void wait(double seconds) { step(static_cast<int>(std::lround(seconds / time.seconds))); }
    const SniperSystem::Scope& scope() const { return *sniper.scope(); }
    int rounds() const { return sniper.clip(units).rounds; }
};

ScopeInput moved(int dx, int dy) {
    ScopeInput in;
    in.dx = dx;
    in.dy = dy;
    return in;
}

ScopeInput shot() {
    ScopeInput in;
    in.shoot = true;
    return in;
}

ScopeInput wheel(int notches) {
    ScopeInput in;
    in.wheel = notches;
    return in;
}

bool call(const debug::Registry& reg, const std::string& line) {
    const auto parsed = debug::parse_line(line);
    REQUIRE(parsed.ok());
    const debug::Handler* handler = reg.find(parsed->name);
    REQUIRE(handler != nullptr);
    debug::Output out;
    return (*handler)(parsed->args, out).kind() == debug::Outcome::Kind::Done;
}

}  // namespace

TEST("game: sniper scope opens by the special command only for a MISt with the rifle, orders end, weapon returns") {
    CHECK(snipes(124) && snipes(125) && !snipes(123) && !snipes(126));
    World w;
    const UnitId plain = w.soldier(kSoldier, {kSniperRifleType});
    const UnitId unarmed = w.soldier(kMist, {kRifle});
    const UnitId mist = w.soldier(kMist, {kRifle, kSniperRifleType});
    CHECK(!w.sniper.open(w.units, plain));
    CHECK(!w.sniper.open(w.units, unarmed));
    (void)w.units.select(plain);
    w.at(mist).order.kind = OrderKind::Move;
    GameEvent e;
    e.kind = EventKind::SpecialCommand;
    e.a = kSpecialSnipe;
    e.b = 1;
    e.unit = mist;
    ++w.tick;
    w.events.begin_tick(w.tick);
    w.events.push(std::move(e));
    w.sniper.tick({w.units, w.events, w.time.seconds, w.tick});
    REQUIRE(w.sniper.scope().has_value());
    CHECK(w.at(mist).selected() && !w.at(plain).selected());
    CHECK(w.at(mist).order.kind == UnitOrder{}.kind);
    CHECK_EQ(w.at(mist).active_weapon, 1);
    CHECK_EQ(w.rounds(), kRounds);
    ScopeInput leave;
    leave.leave = true;
    w.step(1, leave);
    CHECK(!w.sniper.scope().has_value());
    CHECK_EQ(w.at(mist).active_weapon, 0);
}

TEST("game: sniper scope zooms up to 2.25 by itself, then between 1.0 and 3.8 by wheel and keypad") {
    World w;
    REQUIRE(w.sniper.open(w.units, w.soldier(kMist, {kSniperRifleType})));
    CHECK_NEAR(w.scope().zoom, 1.0f, 1e-5f);
    w.step(1, wheel(-1));  // ignored while it runs up
    CHECK(w.scope().zoom > 1.0f);
    w.wait(0.6);
    CHECK_NEAR(w.scope().zoom, 2.25f, 1e-5f);
    w.step(1, wheel(1));
    CHECK_NEAR(w.scope().zoom, 2.45f, 1e-4f);
    ScopeInput keys;
    keys.zoom_in = true;
    w.step(30, keys);
    CHECK_NEAR(w.scope().zoom, 3.8f, 1e-5f);
    w.step(30, wheel(-1));
    CHECK_NEAR(w.scope().zoom, 1.0f, 1e-5f);
    CHECK_NEAR(scope_fov(1.0f), 30.0f * kPi / 180.0f, 1e-5f);
    CHECK_NEAR(scope_fov(3.8f), 2.0f * kPi / 180.0f, 1e-5f);
}

TEST("game: sniper scope turns by counts / (500 zoom), 60 degrees up and down, beyond 60 to the side the body turns") {
    World w;
    const UnitId mist = w.soldier(kMist, {kSniperRifleType});
    REQUIRE(w.sniper.open(w.units, mist));
    w.wait(0.6);
    w.step(1, moved(-450, -225));
    CHECK_NEAR(w.scope().yaw, 0.4f, 1e-4f);
    CHECK_NEAR(w.scope().pitch, 0.2f, 1e-4f);
    CHECK_NEAR(w.at(mist).yaw, 0.0f, 1e-6f);
    w.step(1, moved(-1125, -5000));
    CHECK_NEAR(w.scope().yaw, kScopeMaxAngle, 1e-5f);
    CHECK_NEAR(w.scope().pitch, kScopeMaxAngle, 1e-5f);
    CHECK_NEAR(w.at(mist).yaw, 1.4f - kScopeMaxAngle, 1e-4f);
}

TEST("game: sniper shot of a cloaked soldier has sounds of its own and leaves the cloak on") {
    for (const bool cloaked : {false, true}) {
        World w;
        const UnitId mist = w.soldier(kMist, {kSniperRifleType});
        w.at(mist).cloaked = cloaked;
        REQUIRE(w.sniper.open(w.units, mist));
        w.wait(2.1);
        w.step(1, shot());
        const int first = cloaked ? kScopeCloakedShotSound : kScopeShotSound;
        CHECK(w.last_sound == first || w.last_sound == first + 1);
        CHECK_EQ(w.at(mist).cloaked, cloaked);
    }
}

TEST("game: sniper shot hits what the crosshair meets, every 2 s, until the clip is empty") {
    World w;
    const UnitId mist = w.soldier(kMist, {kSniperRifleType});
    const UnitId bug = w.bug({150, 0, 0});
    REQUIRE(w.sniper.open(w.units, mist));
    w.wait(2.1);
    w.step(1, shot());
    CHECK_NEAR(w.at(bug).health, 1000.0f - kDamage, 1e-3f);
    CHECK_EQ(w.rounds(), kRounds - 1);
    CHECK_EQ(w.sounds, 1);
    w.step(1, shot());  // too early
    CHECK_EQ(w.rounds(), kRounds - 1);
    w.step(1, moved(-450, 0));
    w.wait(2.1);
    w.step(1, shot());  // beside the bug
    CHECK_NEAR(w.at(bug).health, 1000.0f - kDamage, 1e-3f);
    for (int i = 0; i < kRounds; ++i) {
        w.wait(2.1);
        w.step(1, shot());
    }
    CHECK_EQ(w.rounds(), 0);
    CHECK_EQ(w.sounds, kRounds);
}

TEST("game: sniper shot does not happen at all with an own soldier in the line, the scope alone never shoots") {
    World w;
    const UnitId mist = w.soldier(kMist, {kSniperRifleType});
    const UnitId friendly = w.soldier(kSoldier, {}, {20, 0, 0});
    const UnitId bug = w.bug({40, 0, 0});
    w.wait(5);
    CHECK_NEAR(w.at(bug).health, 1000.0f, 1e-3f);  // the rifle never fires by itself
    REQUIRE(w.sniper.open(w.units, mist));
    w.wait(2.1);
    w.step(1, shot());
    CHECK_NEAR(w.at(friendly).health, 100.0f, 1e-3f);
    CHECK_NEAR(w.at(bug).health, 1000.0f, 1e-3f);
    CHECK_EQ(w.rounds(), kRounds);
    CHECK_EQ(w.sounds, 0);
    CHECK(w.scope().crosshair == SniperSystem::Crosshair::Idle);
}

TEST("game: sniper crosshair turns green, after 0.5 s a box closes in for 0.64 s, then the target glows for 0.5 s") {
    World w;
    const UnitId mist = w.soldier(kMist, {kSniperRifleType});
    const UnitId bug = w.bug({100, 0, 0});
    REQUIRE(w.sniper.open(w.units, mist));
    w.step();
    CHECK(w.scope().crosshair == SniperSystem::Crosshair::Idle);  // new target: red for one tick
    w.step();
    CHECK(w.scope().crosshair == SniperSystem::Crosshair::Enemy);
    CHECK_EQ(w.scope().target, bug);
    w.wait(0.6);
    CHECK(w.scope().box.has_value());
    CHECK_EQ(w.sniper.glowing(), kNoUnit);
    w.wait(0.65);
    CHECK(!w.scope().box.has_value());
    CHECK_EQ(w.sniper.glowing(), bug);
    w.wait(0.6);
    CHECK_EQ(w.sniper.glowing(), kNoUnit);
    w.step(1, moved(-900, 0));
    CHECK_EQ(w.scope().target, kNoUnit);
}

TEST("game: sniper scope closes when the soldier dies or a script takes him") {
    World w;
    const UnitId mist = w.soldier(kMist, {kSniperRifleType});
    REQUIRE(w.sniper.open(w.units, mist));
    w.at(mist).flags |= UnitScripted;
    w.step();
    CHECK(!w.sniper.scope().has_value());
    w.at(mist).flags &= ~static_cast<uint32_t>(UnitScripted);
    REQUIRE(w.sniper.open(w.units, mist));
    w.at(mist).health = 0.0f;
    w.at(mist).flags |= UnitDead;
    w.step();
    CHECK(!w.sniper.scope().has_value());
}

TEST("game: sniper debug command look brings a unit into the crosshair") {
    debug::Registry reg;  // outlives the registrations in the world
    World w;
    const UnitId mist = w.soldier(kMist, {kSniperRifleType});
    const UnitId bug = w.bug({12, 20, 0});  // near: the muzzle turns along
    w.sniper.register_debug(reg);
    REQUIRE(w.sniper.open(w.units, mist));
    w.wait(0.6);
    CHECK(call(reg, "look unit:" + std::to_string(bug) + " 5"));
    w.step(8);
    CHECK_EQ(w.scope().target, bug);
    CHECK(!call(reg, "look"));
    CHECK(!call(reg, "look unit:Nobody"));
}

TEST("game: sniper rifle of the installation: 40 damage, every 2 s, 12 rounds, 500 m") {
    const InstalledWeaponData data = load_installed_weapon_data();
    const AttrRecord& r = (*data.attr)[kSniperRifleType];
    CHECK_NEAR(r.stats.hp, -kDamage, 1e-4f);
    CHECK_NEAR(r.stats.arm, -kDamage, 1e-4f);
    CHECK_NEAR(r.stats.spd, 0.5f, 1e-5f);
    CHECK_NEAR(r.stats.range, kScopeRange, 1e-3f);
    CHECK((r.flags & kFlagInstantDamage) != 0);
    REQUIRE(!r.links.empty());
    CHECK_NEAR((*data.attr)[r.links.front()].stats.ammo, static_cast<float>(kRounds), 1e-4f);
    CHECK(weapon_class(0xec).kind == FireKind::Scope);
}
