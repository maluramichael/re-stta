// tables/bugs.ini of the mods (mods/mod_bugs.h) in the bug AI, and Lua orders for bugs.
#include "test.h"

#include "ai/bug_ai.h"
#include "core/files.h"
#include "core/random.h"
#include "game/events.h"
#include "mission/commands.h"
#include "mods/mod_scripts.h"
#include "mods/mod_set.h"

#include <algorithm>
#include <string>
#include <vector>

using namespace restta;
using game::units::kNoUnit;
using game::units::OrderKind;
using game::units::Unit;
using game::units::UnitId;
using game::units::UnitKind;
using game::units::UnitList;

namespace {

constexpr game::units::TypeId kBug = 0x1a;

void put(const std::string& root, const std::string& path, const std::string& content) {
    files::FileSystem fs(root);
    REQUIRE(fs.write_text(path, content));
}

struct Field {
    UnitList units;
    MsvcRand rand{1};
    ai::BugAi bugs;
    game::EventQueue events;
    uint64_t tick = 0;

    explicit Field(game::BugRuleMap rules = {}) : bugs(rand, nullptr, {}, still()) {
        ai::BugWorld world;
        world.rules = std::move(rules);
        bugs.set_world(std::move(world));
    }
    static ai::BugAiParams still() {
        ai::BugAiParams p;
        p.wander = false;
        return p;
    }
    UnitId add(UnitKind kind, vec3 pos) {
        Unit u;
        u.kind = kind;
        u.type = kind == UnitKind::Bug ? kBug : 0x5a;
        u.side = kind == UnitKind::Bug ? game::units::Side::Computer : game::units::Side::Human;
        u.radius = 0.5f;
        u.place(pos, 0.0f);
        return units.add(u);
    }
    void run(int ticks) {
        for (int i = 0; i < ticks; ++i) {
            ++tick;
            events.begin_tick(tick);
            FrameTime time;
            time.ms = 33.0;
            time.seconds = 0.033;
            time.total_ms = tick * 33;
            bugs.tick(units, events, time, tick);
        }
    }
    UnitId target(UnitId bug) { return units.find(bug)->target; }
};

mods::ModSet load(const char* name, const std::string& table) {
    const std::string dir = test::temp_dir(name);
    put(dir, "a/tables/bugs.ini", table);
    put(dir, "load_order.txt", "a\r\n");
    return mods::load_mods(dir, "eng");
}

}  // namespace

TEST("mods: tables/bugs.ini takes key by key, the upper mod wins and bad keys are listed") {
    const std::string dir = test::temp_dir("mods_bugs");
    put(dir, "a/tables/bugs.ini", "[bug.26]\r\ndetection = 30 ; twice\r\nattackers = 0\r\nspeed = 2\r\n");
    put(dir, "b/tables/bugs.ini", "[bug.26]\r\ndetection = 99\r\npursuit = 100\r\n[brain]\r\npursuit = 1\r\n");
    put(dir, "load_order.txt", "a\r\nb\r\n");
    const mods::ModSet set = mods::load_mods(dir, "eng");
    REQUIRE(set.bugs.size() == 1);
    const game::BugRules& r = set.bugs.at(kBug);
    CHECK_NEAR(r.detection.value_or(0), 30.0, 1e-6);
    CHECK_NEAR(r.pursuit.value_or(0), 100.0, 1e-6);
    CHECK(!r.attackers.has_value());
    CHECK_EQ(set.conflicts.size(), static_cast<size_t>(1));
    CHECK_EQ(set.skipped.size(), static_cast<size_t>(3));
}

TEST("mods: a mod that doubles detection and pursuit of a bug type changes the simulation") {
    const mods::ModSet set = load("mods_bugs_sim", "[bug.26]\ndetection = 30\npursuit = 100\n");
    for (const bool modded : {false, true}) {
        Field f(modded ? set.bugs : game::BugRuleMap{});
        const UnitId bug = f.add(UnitKind::Bug, {0, 0, 0});
        const UnitId soldier = f.add(UnitKind::Soldier, {25, 0, 0});  // beyond the 15 m a bug sees
        f.run(10);
        CHECK_EQ(f.target(bug), modded ? soldier : kNoUnit);
        f.units.find(soldier)->position = {10, 0, 0};
        f.run(10);
        CHECK_EQ(f.target(bug), soldier);
        f.units.find(soldier)->position = {80, 0, 0};  // gone, without a shot fired
        f.run(30);
        CHECK_EQ(f.target(bug), modded ? soldier : kNoUnit);
        f.units.find(soldier)->position = {150, 0, 0};
        f.run(30);
        CHECK_EQ(f.target(bug), kNoUnit);
    }
}

TEST("mods: \"attackers\" spreads bugs over the targets and leaves none idle") {
    const mods::ModSet set = load("mods_bugs_cap", "[bug.26]\nattackers = 2\n");
    for (const bool modded : {false, true}) {
        Field f(modded ? set.bugs : game::BugRuleMap{});
        std::vector<UnitId> bugs(5);
        for (int i = 0; i < 5; ++i) bugs[static_cast<size_t>(i)] = f.add(UnitKind::Bug, {0, static_cast<float>(i), 0});
        const UnitId near_one = f.add(UnitKind::Soldier, {8, 2, 0});
        const UnitId far_one = f.add(UnitKind::Soldier, {12, 2, 0});
        f.run(60);
        const auto on = [&](UnitId s) {
            return std::count_if(bugs.begin(), bugs.end(), [&](UnitId b) { return f.target(b) == s; });
        };
        CHECK_EQ(on(near_one) + on(far_one), 5);
        // Both full: the fifth bug takes the nearest.
        CHECK_EQ(on(near_one), modded ? 3 : 5);
    }
}

TEST("mods: Lua orders a bug, the AI takes over again when the order is done") {
    Field f;
    const UnitId bug = f.add(UnitKind::Bug, {0, 0, 0});
    const UnitId soldier = f.add(UnitKind::Soldier, {10, 0, 0});
    Unit turret;
    turret.kind = UnitKind::Structure;
    turret.side = game::units::Side::Computer;
    f.units.add(turret);  // id 3: neither a bug nor the player's
    mission::DirectCommandSink commands{f.units, &f.events};
    mods::ModSet set;
    mods::ModInfo info;
    info.name = "test";
    info.script = "main.lua";
    info.script_ok = true;
    info.source = R"lua(
        engine.register_handler("on_tick", function(tick)
            if tick == 1 then
                engine.log(unit.attack_move(1, 0, 40), unit.move(1, 0, 40), unit.move(3, 0, 40))
            elseif tick == 2 then
                engine.log(unit.attack(1, 2))
            end
        end)
    )lua";
    set.mods.push_back(std::move(info));
    mods::ModScripts scripts(set, {f.units, commands, "C1M1A", {}, {}, nullptr, {}}, 1);
    f.run(1);
    CHECK_EQ(f.target(bug), soldier);
    scripts.after_tick(f.events, 1);
    f.run(20);
    // The soldier stands in sight, the bug walks where the mod sent it.
    CHECK(f.units.find(bug)->order.kind == OrderKind::Move);
    CHECK_NEAR(f.units.find(bug)->order.point.y, 40.0, 1e-6);
    CHECK_EQ(f.target(bug), kNoUnit);
    f.units.find(bug)->order.kind = OrderKind::None;  // arrived (mission/move)
    f.run(10);
    CHECK_EQ(f.target(bug), soldier);
    scripts.after_tick(f.events, 2);
    f.run(10);
    CHECK(f.units.find(bug)->order.from_mod);
    CHECK(f.units.find(bug)->order.kind == OrderKind::Attack);
    CHECK_EQ(f.target(bug), soldier);
    CHECK(scripts.messages().empty());
    CHECK_EQ(scripts.output().size(), static_cast<size_t>(2));
    CHECK(scripts.output()[0].find("false\ttrue\tfalse") != std::string::npos);
}
