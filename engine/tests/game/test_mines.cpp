// Mines of the Combat Engineer (game/mines.h): who lays them, the line, contact, detonation, supply.
#include "test.h"

#include "game/mines.h"

#include <algorithm>
#include <cmath>
#include <vector>

using namespace restta;
using game::MineHit;
using game::MineSystem;
using game::units::OrderKind;
using game::units::Unit;
using game::units::UnitId;
using game::units::UnitList;
namespace units = game::units;

namespace {

constexpr double kDt = 1.0 / 30.0;
constexpr float kGround = 5.0f;

struct Field {
    UnitList list;
    game::EventQueue events;
    MsvcRand rng{7};
    MineSystem sys{rng, game::MineSpecs{}};
    uint64_t tick = 0;
    std::vector<MineHit> hits;
    std::vector<int> sounds;
    UnitId engineer;

    Field() : engineer(add({0, 0, kGround}, 116, units::Side::Human)) {
        MineSystem::Hooks h;
        h.below = [](vec3) { return std::optional<float>(kGround); };
        h.targetable = [](const Unit& u) { return u.type != 46; };
        h.damage = [this](UnitList&, game::EventQueue&, const MineHit& x, uint64_t) { hits.push_back(x); };
        h.sound = [this](int effect, vec3) { sounds.push_back(effect); };
        sys.set_hooks(std::move(h));
        list.select(engineer);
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
    void command(int32_t what, vec3 at = {}) {
        game::GameEvent e;
        e.kind = game::EventKind::SpecialCommand;
        e.a = what;
        e.b = 1;
        e.pos = at;
        events.push(std::move(e));
    }
    void lay(vec3 at) {
        command(game::kSpecialLayMines, at);
        run(1.5);
    }
    long count(int sound) const { return std::count(sounds.begin(), sounds.end(), sound); }
    bool hit(UnitId id) const {
        return std::any_of(hits.begin(), hits.end(), [id](const MineHit& h) { return h.target == id; });
    }
};

}  // namespace

TEST("mines: one order lays five mines in a line across the throw") {
    Field f;
    f.lay({20, 0, kGround});
    const auto& mines = f.sys.mines();
    REQUIRE(mines.size() == 5);
    for (size_t i = 0; i < 5; ++i) {
        CHECK(mines[i].armed);
        CHECK_NEAR(mines[i].position.y, 7.5f - 3.0f * static_cast<float>(i), 1e-3);
        CHECK(mines[i].position.x >= 20.0f - 1e-3f);
        CHECK(mines[i].position.x < 23.0f);
        CHECK_NEAR(mines[i].position.z, kGround + 0.25f, 1e-3);
    }
    CHECK_EQ(f.count(game::kMineThrowSound), 5);
    CHECK_EQ(f.count(game::kMineLandSound), 5);
    CHECK(f.list.find(f.engineer)->order.kind == OrderKind::None);
    CHECK_EQ(f.sys.left(f.engineer), 95);
    f.run(5.0);  // nobody near: they stay
    CHECK_EQ(mines.size(), size_t{5});
}

TEST("mines: only a Combat Engineer lays, out of range the order waits") {
    Field f;
    const UnitId trooper = f.add({0, 1, kGround}, 122, units::Side::Human);
    CHECK_EQ(f.sys.order_lay(f.list, {trooper}, {10, 0, kGround}), 0);
    f.lay({40, 0, kGround});
    CHECK(f.sys.mines().empty());
    CHECK(f.list.find(f.engineer)->order.kind == OrderKind::LayMines);
    f.list.find(f.engineer)->place({15, 0, kGround}, 0.0f);
    f.run(0.1);
    CHECK_EQ(f.sys.mines().size(), size_t{5});
}

TEST("mines: contact within 2.5 m sets a mine off, own troopers too, scenery does not") {
    Field f;
    f.lay({20, 0, kGround});
    const vec3 first = f.sys.mines()[0].position;
    const vec3 last = f.sys.mines()[4].position;
    f.add(first, 46);
    const UnitId near_miss = f.add(first + vec3{0, 2.6f, 0});
    f.run(0.5);
    CHECK_EQ(f.sys.mines().size(), size_t{5});
    const UnitId bug = f.add(first + vec3{0, 2.4f, 0});
    f.run(0.1);
    CHECK_EQ(f.sys.mines().size(), size_t{4});
    REQUIRE(f.hits.size() == 1);  // on contact only who is within 2.5 m
    CHECK_EQ(f.hits[0].target, bug);
    CHECK_EQ(f.hits[0].owner, f.engineer);
    CHECK_NEAR(f.hits[0].distance, 2.4f, 1e-3);
    CHECK(!f.hit(near_miss));
    const UnitId own = f.add(last + vec3{0, -1, 0}, 122, units::Side::Human);
    f.run(0.1);
    CHECK(f.hit(own));
}

TEST("mines: detonating blows up all mines of the engineer within 1.1 s and reaches 5 m plus the size") {
    Field f;
    f.lay({20, 0, kGround});
    const vec3 last = f.sys.mines()[4].position;
    const UnitId bug = f.add(last + vec3{0, -5.9f, 0});
    const UnitId outside = f.add(last + vec3{0, -6.1f, 0});
    f.command(game::kSpecialDetonateMines);
    f.run(0.09);
    CHECK_EQ(f.sys.mines().size(), size_t{5});
    f.run(1.1);
    CHECK(f.sys.mines().empty());
    CHECK(f.hit(bug));
    CHECK(!f.hit(outside));
    long blasts = 0;
    for (const int s : game::kMineBlastSounds) blasts += f.count(s);
    CHECK_EQ(blasts, 5);
}

TEST("mines: detonate only touches the mines of the selected engineer") {
    Field f;
    const UnitId other = f.add({0, 50, kGround}, 117, units::Side::Human);
    f.lay({20, 0, kGround});
    CHECK_EQ(f.sys.detonate(f.list, {other}), 0);
    CHECK_EQ(f.sys.detonate(f.list, {f.engineer}), 5);
    CHECK_EQ(f.sys.detonate(f.list, {f.engineer}), 0);  // once per mine
}

TEST("mines: 5 s between two throws, the supply ends after 20") {
    Field f;
    f.lay({20, 0, kGround});
    f.command(game::kSpecialLayMines, {-20, 0, kGround});
    f.run(3.0);
    CHECK_EQ(f.sys.left(f.engineer), 95);
    f.run(1.0);
    CHECK_EQ(f.sys.left(f.engineer), 90);
    for (int i = 0; i < 18; ++i) {
        f.command(game::kSpecialLayMines, {20, 0, kGround});
        f.run(5.1);
    }
    CHECK_EQ(f.sys.left(f.engineer), 0);
    CHECK_EQ(f.sys.order_lay(f.list, {f.engineer}, {20, 0, kGround}), 0);
}

TEST("mines: without the engineer a mine explodes but does no damage") {
    Field f;
    f.lay({20, 0, kGround});
    f.list.remove(f.engineer);
    f.add(f.sys.mines()[0].position);
    f.run(0.1);
    CHECK_EQ(f.sys.mines().size(), size_t{4});
    CHECK(f.hits.empty());
}

TEST("mines: an ammo dump fills the supply by whole magazines of 200, as far as its stock pays") {
    Field f;
    float stock = 10000.0f;
    CHECK_EQ(f.sys.refill(f.engineer, stock), 0);  // full
    f.lay({20, 0, kGround});
    CHECK_EQ(f.sys.refill(f.engineer, stock), 1);  // 95 left: the partly used magazine counts
    CHECK_EQ(f.sys.left(f.engineer), 100);
    CHECK_NEAR(stock, 9800.0f, 1e-3);
    for (int i = 0; i < 5; ++i) {
        f.run(5.1);
        f.command(game::kSpecialLayMines, {20, 0, kGround});
        f.run(1.5);
    }
    CHECK_EQ(f.sys.left(f.engineer), 75);
    float little = 399.0f;  // one magazine
    CHECK_EQ(f.sys.refill(f.engineer, little), 1);
    CHECK_EQ(f.sys.left(f.engineer), 85);
    CHECK_NEAR(little, 199.0f, 1e-3);
    CHECK_EQ(f.sys.refill(f.engineer, stock), 2);
    CHECK_EQ(f.sys.left(f.engineer), 100);
    CHECK_EQ(f.sys.refill(f.add({0, 1, kGround}, 122, units::Side::Human), stock), 0);
}
