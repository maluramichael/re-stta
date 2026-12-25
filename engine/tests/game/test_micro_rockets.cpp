// Micro rockets of the Marauder suits (game/micro_rockets.h): who fires, the salvo, supply, the flight and the hits.
#include "test.h"
#include "weapon_test_support.h"

#include "game/micro_rockets.h"

#include <algorithm>
#include <cmath>
#include <vector>

using namespace restta;
using game::MicroRocketSystem;
using game::RocketHit;
using game::units::OrderKind;
using game::units::Unit;
using game::units::UnitId;
using game::units::UnitList;
namespace units = game::units;

namespace {

constexpr double kDt = 1.0 / 30.0;

struct Range {
    UnitList list;
    game::EventQueue events;
    MsvcRand rng{7};
    MicroRocketSystem sys{rng, game::MicroRocketSpecs{}};
    uint64_t tick = 0;
    std::vector<RocketHit> hits;
    std::vector<int> sounds;
    bool wall = false;
    UnitId marauder;

    explicit Range(units::TypeId type = 98) : marauder(add({0, 0, 0}, type, units::Side::Human)) {
        MicroRocketSystem::Hooks h;
        h.blocked = [this](vec3, vec3 to) { return wall && to.x > 10.0f; };
        h.damage = [this](UnitList&, game::EventQueue&, const RocketHit& x, uint64_t) { hits.push_back(x); };
        h.sound = [this](int effect, vec3) { sounds.push_back(effect); };
        sys.set_hooks(std::move(h));
        list.select(marauder);
    }
    UnitId add(vec3 at, units::TypeId type = 13, units::Side side = units::Side::Computer) {
        Unit u;
        u.type = type;
        u.side = side;
        u.health = u.max_health = 100.0f;
        u.radius = 1.0f;
        u.place(at, 0.0f);
        return list.add(u);
    }
    void run(double seconds) {
        for (int i = static_cast<int>(std::lround(seconds / kDt)); i > 0; --i) {
            events.begin_tick(++tick);
            sys.tick({list, events, kDt, tick});
        }
    }
    void fire_at(vec3 at, UnitId target = units::kNoUnit) {
        game::GameEvent e;
        e.kind = game::EventKind::SpecialCommand;
        e.a = game::kSpecialMicroRockets;
        e.b = 1;
        e.pos = at;
        e.other = target;
        events.push(std::move(e));
        run(kDt);
    }
    int left() const { return sys.left(*list.find(marauder)); }
    long hits_on(UnitId id) const {
        return std::count_if(hits.begin(), hits.end(), [id](const RocketHit& h) { return h.target == id; });
    }
    long count(int sound) const { return std::count(sounds.begin(), sounds.end(), sound); }
};

}  // namespace

TEST("micro rockets: a Marauder 0 salvo of ten all reaches the unit and hurts what stands close") {
    Range r;
    const UnitId bug = r.add({70, 0, 0});
    const UnitId near_bug = r.add({70, 6, 0});
    const UnitId far_bug = r.add({70, 30, 0});
    r.fire_at({70, 0, 0}, bug);
    REQUIRE(r.sys.salvos().size() == 1);
    CHECK_EQ(r.sys.salvos()[0].rockets.size(), size_t{10});
    CHECK_EQ(r.left(), 1);
    CHECK_EQ(r.count(game::kMicroRocketLaunchSound), 1);
    CHECK_NEAR(r.sys.salvos()[0].duration, 1.0f, 0.02f);  // 70 m at 70 m/s
    r.run(0.5);
    CHECK(r.hits.empty());
    r.run(1.0);
    CHECK(r.sys.salvos().empty());
    CHECK_EQ(r.hits_on(bug), 10);
    CHECK_EQ(r.hits_on(near_bug), 10);
    CHECK_EQ(r.hits_on(far_bug), 0);
    CHECK_EQ(r.hits_on(r.marauder), 0);
    // The aim is half the height of the bug, the damage measures from 2 m above its position.
    const Unit unit;
    CHECK_NEAR(r.hits[0].distance, std::sqrt(2.0f - unit.height * 0.5f), 1e-3f);
}

TEST("micro rockets: Marauder 1 fires six, two salvos, the ammo dump sells a pack again") {
    Range r(100);
    r.fire_at({40, 0, 0});
    REQUIRE(r.sys.salvos().size() == 1);
    CHECK_EQ(r.sys.salvos()[0].rockets.size(), size_t{6});
    r.fire_at({40, 0, 0});
    CHECK_EQ(r.left(), 0);
    r.run(2.0);
    r.fire_at({40, 0, 0});
    CHECK(r.sys.salvos().empty());
    float stock = 5000.0f;
    CHECK_EQ(r.sys.refill(r.marauder, stock), 2);
    CHECK_NEAR(stock, 1000.0f, 1e-3f);
    CHECK_EQ(r.left(), 2);
    CHECK_EQ(r.sys.refill(r.marauder, stock), 0);
}

TEST("micro rockets: only the types 98 to 101 fire, and nothing beyond 150 m") {
    Range m2(102);
    m2.fire_at({40, 0, 0});
    CHECK_EQ(m2.left(), 0);
    CHECK(m2.sys.salvos().empty());

    Range r;
    r.fire_at({151, 0, 0});
    r.run(1.0);
    CHECK(r.sys.salvos().empty());
    CHECK(r.list.find(r.marauder)->order.kind == OrderKind::MicroRockets);  // the movement brings him closer
    r.list.find(r.marauder)->place({2, 0, 0}, 0.0f);
    r.run(kDt);
    CHECK_EQ(r.sys.salvos().size(), size_t{1});
    CHECK(r.list.find(r.marauder)->order.kind == OrderKind::None);
}

TEST("micro rockets: a ground click takes the bug within 5 m, a wall sets the rockets off on the way") {
    Range r;
    const UnitId bug = r.add({60, 0, 0});
    r.fire_at({60, 4, 0});
    REQUIRE(r.sys.salvos().size() == 1);
    CHECK_NEAR(r.sys.salvos()[0].target.y, 0.0f, 1e-3f);

    r.sys.set_hooks([&r] {
        MicroRocketSystem::Hooks h;
        h.blocked = [](vec3, vec3 to) { return to.x > 10.0f; };
        h.damage = [&r](UnitList&, game::EventQueue&, const RocketHit& x, uint64_t) { r.hits.push_back(x); };
        return h;
    }());
    r.run(2.0);
    CHECK(r.sys.salvos().empty());
    CHECK_EQ(r.hits_on(bug), 0);
}

TEST("micro rockets: the installed attribute table gives 2 salvos, 150 m, 10 m blast, and a salvo kills a bug") {
    const units::InstalledWeaponData data = units::load_installed_weapon_data();
    const units::AttrTable& attr = data.attr.value();
    const units::AttrRecord& launcher = attr[game::kMicroRocketType];
    CHECK_EQ(launcher.num_harness_clips, 2);
    CHECK_EQ(launcher.num_clips, 2);
    CHECK_NEAR(launcher.stats.range, 10.0f, 1e-3f);
    CHECK_NEAR(attr[game::kMicroRocketReachType].stats.range, 150.0f, 1e-3f);
    CHECK_NEAR(attr[game::kMicroRocketAmmoType].context_value, 2000.0f, 1e-3f);

    // Damage of row 197 on the warrior bug (type 13), once per rocket as in the game.
    game::ProjectileSystem projectiles(attr, data.mods.value());
    CHECK((attr[13].flags & game::kMicroRocketTargetFlags) != 0);
    Range r;
    const UnitId bug = r.add({70, 0, 0});
    r.fire_at({70, 0, 0}, bug);
    r.run(1.5);
    Unit& u = *r.list.find(bug);
    const float before = u.health = u.max_health = 1000.0f;
    for (const RocketHit& h : r.hits)
        (void)projectiles.apply_damage(r.list, r.events, game::kMicroRocketType, h.owner, h.center, u, h.distance,
                                       u.position, h.direction, 0.0f, r.tick);
    CHECK_EQ(r.hits.size(), size_t{10});
    CHECK(u.health <= before - 100.0f);  // ten rockets: at least a full warrior
}
