// A bigger strike team in the mission (tables/limits.ini): 28 soldiers spawn and every one of them lands on a place of
// his own in the nav mesh. With game data.
#include "test.h"

#include "mod_test_util.h"
#include "quiet_log.h"

#include "app/mission_harness.h"
#include "app/mission_scene.h"
#include "app/teleport.h"
#include "core/files.h"
#include "game_data/platoon_file.h"
#include "game_data/platoon_layout.h"
#include "mods/mod_set.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

using namespace restta;

namespace {

constexpr int kTeam = 28;

// The platoon of a new game, its first strike team soldier copied to every place of the layout.
game_data::PlatoonFile full_strike_team(const files::FileSystem& fs, const mission::LevelEntry& level,
                                        const game::PlatoonRules& rules) {
    const auto p = app::teleport_platoon(fs, game_data::LocaleTable{}, {level, app::TeleportKit::NewGame, 1, &rules});
    REQUIRE(p.ok());
    game_data::PlatoonFile file = p->file;
    const auto lieutenant = file.units[static_cast<size_t>(game_data::kLieutenantSlot)];
    REQUIRE(lieutenant.has_value());
    for (const int slot : rules.layout.strike_slots()) {
        auto& u = file.units[static_cast<size_t>(slot)];
        if (!u) u = lieutenant;
    }
    return file;
}

struct Soldier {
    vec3 position;
    bool in_nav = false;
};

struct Landing {
    std::vector<Soldier> team;
    int left_over = 0;  // log lines of soldiers without a place
};

Landing land(const files::FileSystem& fs, const std::string& level, const mods::ModSet& mods,
             const std::string& platoon) {
    Landing out;
    app::FightSetup setup;
    setup.level = level;
    // Long enough for the dropship to arrive and for the last soldier to walk to his place.
    setup.ticks = 2400;
    setup.platoon = platoon;
    setup.mods = &mods;
    setup.probe = [&out](app::EngineMissionScene& scene, uint64_t) {
        out.team.clear();
        scene.runtime().units().for_each([&](game::units::Unit& u) {
            // Without the soldiers a mission script adds, they are in no platoon.
            if (!u.has(game::units::UnitStrikeTeam) || u.platoon_slot < 0) return;
            u.flags |= game::units::UnitInvulnerable;  // the landing is tested, not the fight
            if (u.has(game::units::UnitHidden)) return;
            // The leader stands on the start point of the level, in C2M5 next to the net.
            const bool in_nav = u.has(game::units::UnitLeader) || (scene.nav_query() && scene.nav_query()(u.position));
            out.team.push_back({u.position, in_nav});
        });
        return true;
    };
    const auto r = app::run_fight(fs, setup);
    REQUIRE(r.ok());
    for (const std::string& line : r->log)
        if (line.find("Strike-Team: kein freier Platz") != std::string::npos) ++out.left_over;
    return out;
}

}  // namespace

TEST("app: 28 Soldaten eines Mods landen jeder auf einem eigenen Platz im Wegnetz") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const test_app::QuietLog quiet;
    const files::FileSystem fs(dir);

    const std::string mod_dir = test::temp_dir("app_platoon_mod");
    mod_test::put(mod_dir, "fed/tables/limits.ini", "[limits]\nstrike_team = 28\nspecialists = 4\n");
    const mods::ModSet mods = mods::build_mods(mod_dir, mods::parse_load_order("fed\n"), "eng");
    REQUIRE(mods.platoon.layout.strike_slots().size() == static_cast<size_t>(kTeam));

    files::FileSystem temp(mod_dir);
    int levels = 0;
    for (const mission::LevelEntry* level : app::teleport_levels(fs)) {
        if (std::ranges::find(mission::training_levels(), level->name) != mission::training_levels().end()) continue;
        if (level->name == "ENDGAME") continue;  // the credits, nobody lands
        const game_data::PlatoonFile platoon = full_strike_team(fs, *level, mods.platoon);
        const std::vector<uint8_t> bytes = game_data::write_platoon(platoon, "Mon Jan 01 00:00:00 2001\n");
        REQUIRE(temp.write_text("team.plt", std::string(bytes.begin(), bytes.end())));
        const Landing l = land(fs, std::string(level->name), mods, mod_dir + "/team.plt");
        int close = 0, outside = 0;
        for (size_t i = 0; i < l.team.size(); ++i) {
            outside += l.team[i].in_nav ? 0 : 1;
            for (size_t j = i + 1; j < l.team.size(); ++j)
                close += std::hypot(l.team[i].position.x - l.team[j].position.x,
                                    l.team[i].position.y - l.team[j].position.y) < 0.5f
                             ? 1
                             : 0;
        }
        std::printf("  %s: %zu soldiers, %d pairs on one spot, %d outside the net, %d without a place\n",
                    std::string(level->name).c_str(), l.team.size(), close, outside, l.left_over);
        CHECK_EQ(l.team.size(), static_cast<size_t>(kTeam));
        CHECK_EQ(close, 0);
        CHECK_EQ(outside, 0);
        CHECK_EQ(l.left_over, 0);
        ++levels;
    }
    CHECK(levels > 0);
}

TEST("app: the largest strike team (48) lands without stutter, tick times printed") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const test_app::QuietLog quiet;
    const files::FileSystem fs(dir);

    const std::string mod_dir = test::temp_dir("app_platoon_mod_max");
    mod_test::put(mod_dir, "fed/tables/limits.ini",
                  "[limits]\nplatoon = 96\nstrike_team = 48\nspecialists = 4\nsquads = 4\n");
    const mods::ModSet mods = mods::build_mods(mod_dir, mods::parse_load_order("fed\n"), "eng");
    const size_t team = mods.platoon.layout.strike_slots().size();
    REQUIRE(team == 48);
    const auto levels = app::teleport_levels(fs);
    const auto level = std::ranges::find_if(levels, [](const mission::LevelEntry* l) { return l->name == "C1M2"; });
    REQUIRE(level != levels.end());
    files::FileSystem temp(mod_dir);
    const std::vector<uint8_t> bytes =
        game_data::write_platoon(full_strike_team(fs, **level, mods.platoon), "Mon Jan 01 00:00:00 2001\n");
    REQUIRE(temp.write_text("team.plt", std::string(bytes.begin(), bytes.end())));

    using Clock = std::chrono::steady_clock;
    std::vector<double> ms;
    Clock::time_point last;
    size_t deployed = 0;
    app::FightSetup setup;
    setup.level = "C1M2";
    setup.ticks = 2400;
    setup.platoon = mod_dir + "/team.plt";
    setup.mods = &mods;
    setup.probe = [&](app::EngineMissionScene& scene, uint64_t tick) {
        const Clock::time_point now = Clock::now();
        if (tick > 0) ms.push_back(std::chrono::duration<double, std::milli>(now - last).count());
        deployed = 0;
        scene.runtime().units().for_each([&](game::units::Unit& u) {
            if (!u.has(game::units::UnitStrikeTeam) || u.platoon_slot < 0) return;
            u.flags |= game::units::UnitInvulnerable;
            ++deployed;
        });
        last = Clock::now();
        return true;
    };
    REQUIRE(app::run_fight(fs, setup).ok());
    CHECK_EQ(deployed, team);
    REQUIRE(!ms.empty());
    std::ranges::sort(ms);
    const double p50 = ms[ms.size() / 2], p99 = ms[ms.size() * 99 / 100], max = ms.back();
    std::printf("  48 soldiers, %zu ticks: median %.2f ms, p99 %.2f ms, max %.2f ms (a tick has 33.3 ms)\n", ms.size(),
                p50, p99, max);
    CHECK(p99 < 33.3);
}
