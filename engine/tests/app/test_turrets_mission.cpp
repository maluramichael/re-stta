// Twin50 and Twin80 in real missions (game/turrets.h), with the data of the installation (RESTTA_DATA). The nodes of
// the models stand in turrets.h as numbers; here they are checked against the .pdo files.
#include "test.h"

#include "app/mission_harness.h"
#include "assets/pdo.h"
#include "core/files.h"
#include "data/blob.h"
#include "game/events.h"
#include "game/projectiles.h"
#include "game/turrets.h"
#include "game/units/attr_table.h"
#include "game/units/type_catalog.h"
#include "game/units/weapon_mods.h"
#include "game_data/platoon_file.h"
#include "mission/level_table.h"
#include "mission/mission_files.h"
#include "mission/units.h"
#include "nav/nav_file.h"
#include "nav/nav_mesh.h"
#include "quiet_log.h"
#include "render/mesh_draw.h"
#include "world/terrain_file.h"

#include <cmath>
#include <cstdio>
#include <string>
#include <string_view>
#include <vector>

using namespace restta;

namespace {

files::FileSystem game_files() {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    return files::FileSystem(dir);
}

// Position of a node of the model in its rest pose, at the given scale.
vec3 node(const files::FileSystem& fs, const char* pow, std::string_view name, float scale) {
    auto bytes = fs.read_all(data::pdo_path_for(pow));
    REQUIRE(static_cast<bool>(bytes));
    auto pdo = assets::parse_pdo(*bytes);
    REQUIRE(pdo.ok());
    const assets::PdoLevel& level = pdo->levels.back();
    const std::vector<mat4> pose = render::rest_pose(level);
    for (size_t i = 0; i < level.nodes.size(); ++i)
        if (level.nodes[i].name == name) return transform_point(pose[i], vec3{}) * scale;
    test::fail(__FILE__, __LINE__, std::string(pow) + ": node missing " + std::string(name));
    return {};
}

bool has_line(const std::vector<std::string>& log, std::string_view part) {
    for (const std::string& l : log)
        if (l.find(part) != std::string::npos) return true;
    return false;
}

// The units of C3M4 as a mission spawns them, with the strike team of the training slot.
void spawn_c3m4(const files::FileSystem& fs, const game::units::AttrTable& attr, game::units::UnitList& units) {
    auto plt = game_data::load_platoon(fs, game_data::kSlotTraining);
    const mission::LevelEntry* level = mission::level_by_name(mission::level_table(), "C3M4");
    REQUIRE(plt.ok() && level);
    const game::units::TypeCatalog types(game::units::type_table());
    auto files = mission::load_mission_files(fs, *level, types, nullptr);
    auto map = world::load_map_file(fs, level->name);
    auto nav_file = nav::load_nav_file(fs, level->name);
    REQUIRE(files.ok() && map.ok() && nav_file.ok());
    auto net = nav::NavMesh::build(*nav_file);
    REQUIRE(net.ok());
    MsvcRand rng(1);
    Diagnostics diag;
    const mission::MissionFiles loaded = files.take();
    const nav::NavMesh mesh = net.take();
    const std::vector<mission::MapFeature> features = mission::map_features(*map);
    mission::SpawnContext ctx{types, attr};
    const game::units::PlatoonSoldiers platoon = game::units::soldiers_from_platoon(*plt, types);  // ctx holds a span
    ctx.platoon = platoon;
    ctx.nav = &mesh;
    ctx.files = &loaded;
    ctx.features = features;
    ctx.rng = &rng;
    ctx.diag = &diag;
    ctx.log = [](std::string_view) {};
    mission::spawn_mission_units(units, ctx);
}

}  // namespace

TEST("turrets: the numbers of turrets.h are the nodes of the models (data)") {
    const files::FileSystem fs = game_files();
    const char* twin50 = "Export/Pows/Twin50.pow";
    const char* canopy = "Export/Pows/twin80canopy.pow";
    CHECK_NEAR(node(fs, twin50, "hold", 1.0f).x, -game::kTwin50Seat, 0.01);
    CHECK_NEAR(node(fs, twin50, "g", 1.0f).x, game::kTwin50Muzzle, 0.01);
    // The models of the Twin80 are drawn four times as large and face -y.
    const vec3 left = node(fs, canopy, "PL", 4.0f);
    CHECK_NEAR(left.x, game::kTwin80GunSide, 0.02);
    CHECK_NEAR(left.y, -game::kTwin80GunForward, 0.02);
    CHECK_NEAR(left.z, -game::kTwin80GunDown, 0.02);
    CHECK_NEAR(node(fs, canopy, "PR", 4.0f).x, -game::kTwin80GunSide, 0.02);
    CHECK_NEAR(node(fs, "Export/Pows/twin80leftgun.pow", "ga", 4.0f).y, -game::kTwin80Muzzle, 0.1);
}

// The whole way through the engine: the click command, the walk to the seat.
TEST("turrets: a soldier of the strike team mans a Twin50 of C3M4 (data)") {
    const files::FileSystem fs = game_files();
    const test_app::QuietLog quiet;
    app::FightSetup setup;
    setup.level = "C3M4";
    setup.ticks = 2700;
    // The landing sequence locks the input for the first minute.
    setup.commands = {"2400 select unit:68", "2400 order use label:twin50Base02", "2699 turrets", "2699 team"};
    const auto r = app::run_fight(fs, setup);
    REQUIRE(r);
    CHECK(has_line(r->log, "operator 68 seated 1"));
    CHECK(has_line(r->log, "auftrag=geschütz"));
}

// The one mission where the original sends somebody to the turrets by itself (0x27d in c2m7_message_4bffa0).
TEST("turrets: the zombies of C2M7 take their nine Twin50 (data)") {
    const files::FileSystem fs = game_files();
    const test_app::QuietLog quiet;
    app::FightSetup setup;
    setup.level = "C2M7";
    setup.ticks = 900;
    setup.commands = {"899 turrets"};
    const auto r = app::run_fight(fs, setup);
    REQUIRE(r);
    int seated = 0;
    for (const std::string& l : r->log) seated += l.find("seated 1") != std::string::npos ? 1 : 0;
    CHECK_EQ(seated, 9);
}

// Turret, heading and bug of C3M4 with the rows and the weapon table of the installation: the lieutenant at the seat,
// the bug 20 m ahead.
TEST("turrets: a manned Twin50 of C3M4 kills a bug of the mission (data)") {
    const files::FileSystem fs = game_files();
    const test_app::QuietLog quiet;
    auto attr = game::units::load_db_attr(fs);
    auto mods = game::units::load_weapon_mods(fs);
    REQUIRE(attr.ok() && mods.ok());
    game::units::UnitList units;
    spawn_c3m4(fs, *attr, units);

    game::units::UnitId turret = game::units::kNoUnit, soldier = game::units::kNoUnit, bug = game::units::kNoUnit;
    units.for_each([&](const game::units::Unit& u) {
        if (u.label == "twin50Base02") turret = u.id;
        if (u.has(game::units::UnitLeader)) soldier = u.id;
        if (u.kind == game::units::UnitKind::Bug && bug == game::units::kNoUnit) bug = u.id;
    });
    REQUIRE(turret != game::units::kNoUnit);
    REQUIRE(soldier != game::units::kNoUnit);
    REQUIRE(bug != game::units::kNoUnit);
    const game::units::Unit& gun = *units.find(turret);
    // twin50Base02: local x axis (0.64, 0.77), so the gun looks south east.
    CHECK_NEAR(std::cos(gun.yaw), 0.77, 0.01);
    CHECK_NEAR(std::sin(gun.yaw), -0.64, 0.01);
    units.find(bug)->place(gun.position + vec3{std::cos(gun.yaw), std::sin(gun.yaw), 0.0f} * 20.0f, 0.0f);
    game::units::Unit& man = *units.find(soldier);
    man.place(game::turret_seat(gun.type, gun.position, gun.yaw, 0.0f), 0.0f);
    man.order = {};
    man.order.kind = game::units::OrderKind::Man;
    man.order.target = turret;

    game::ProjectileSystem shots(*attr, *mods);
    game::TurretSystem turrets(shots, game::TurretSpecs{}, game::TurretSystem::Hooks{});
    game::EventQueue events;
    uint64_t tick = 0;
    for (; tick < 1800 && units.find(bug)->alive(); ++tick) {
        events.begin_tick(tick + 1);
        turrets.tick({units, events, 1.0 / 30.0, tick + 1});
    }
    CHECK(!units.find(bug)->alive());
    CHECK_EQ(units.find(bug)->killer, soldier);
    std::printf("    C3M4: bug type %d dead after %u shots, %.1f s\n", units.find(bug)->type,
                turrets.find(turret)->shots, static_cast<double>(tick) / 30.0);
}
