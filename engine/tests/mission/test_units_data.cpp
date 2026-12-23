// Einheiten des Einsatzes anlegen (mission/units.h) mit den Daten der Installation (RESTTA_DATA): C1M1A mit
// Strike-Team, Klappzielen, Absetzen und Kamera, Major Reid in C1M1D, alle 25 Einsätze mit Zahl je Typ, Bug-Daten der
// Platzierung in C2M2. Ohne Spieldaten: test_units.cpp.
#include "test.h"
#include "test_units_support.h"

#include "ai/formation_file.h"
#include "core/debug_commands.h"
#include "core/files.h"
#include "core/math.h"
#include "core/random.h"
#include "game/units/attr_table.h"
#include "game/units/loadout.h"
#include "game/units/platoon_presets.h"
#include "game/units/promote_table.h"
#include "game/units/soldier.h"
#include "game/units/type_catalog.h"
#include "game/units/unit.h"
#include "game_data/platoon_file.h"
#include "input/camera_control.h"
#include "mission/level_table.h"
#include "mission/mission_files.h"
#include "mission/units.h"
#include "nav/nav_file.h"
#include "nav/nav_mesh.h"
#include "world/camera.h"
#include "world/heightfield.h"
#include "world/terrain_file.h"

#include <array>
#include <cmath>
#include <cstdio>
#include <ctime>
#include <map>
#include <optional>
#include <string>
#include <vector>

using namespace restta;
using namespace restta::mission;
namespace units = restta::game::units;

namespace {

int count_type(const units::UnitList& list, units::TypeId type) {
    int n = 0;
    list.for_each([&](const units::Unit& u) { n += u.type == type ? 1 : 0; });
    return n;
}

struct Mission {
    std::optional<MissionFiles> files;
    std::optional<nav::NavMesh> net;
    std::vector<MapFeature> features;
    std::optional<world::Heightfield> field;
};

Mission load_mission(const files::FileSystem& fs, const LevelEntry& level, Diagnostics* diag) {
    Mission m;
    auto mf = load_mission_files(fs, level, catalog(), diag);
    if (mf.ok()) m.files = mf.take();
    auto nf = nav::load_nav_file(fs, level.name);
    if (nf.ok()) {
        auto net = nav::NavMesh::build(*nf);
        if (net.ok()) m.net = net.take();
    }
    auto map = world::load_map_file(fs, level.name);
    if (map.ok()) {
        m.features = map_features(*map);
        world::Heightfield h;
        if (h.build(world::heightfield_desc(map->terrain)).ok()) m.field = std::move(h);
    }
    return m;
}

// Belegte Plätze des Strike-Teams (36..56).
int strike_team_size(const units::PlatoonSoldiers& soldiers) {
    int n = 0;
    for (int s = kStrikeTeamFirstSlot; s < kStrikeTeamFirstSlot + kStrikeTeamSlots; ++s)
        n += soldiers[static_cast<size_t>(s)] ? 1 : 0;
    return n;
}

// Klappziele des Schießstands aus den Kartenobjekten (c1m1a_find_special_units_4e81b0 zählt 0x2c, 0x2b, 0x2a).
void check_c1m1a_targets(const std::vector<MapFeature>& features, const units::UnitList& list) {
    int red = 0, green = 0, blue = 0;
    for (const MapFeature& f : features) {
        red += f.class_name == "Target Red" ? 1 : 0;
        green += f.class_name == "Target Green" ? 1 : 0;
        blue += f.class_name == "Target Blue" ? 1 : 0;
    }
    CHECK_EQ(red, 6);  // Zahl der Kartenobjekte in c1m1a (Messung 3.12.)
    CHECK_EQ(green, 0);
    CHECK_EQ(blue, 6);
    CHECK_EQ(count_type(list, kTypeTargetRed), red);
    CHECK_EQ(count_type(list, kTypeTargetGreen), green);
    CHECK_EQ(count_type(list, kTypeTargetBlue), blue);
}

// Der Leutnant des Strike-Teams; nullptr ohne.
const units::Unit* leader_of(const units::UnitList& list) {
    const units::Unit* lt = nullptr;
    list.for_each([&](const units::Unit& u) {
        if (u.has(units::UnitLeader)) lt = &u;
    });
    return lt;
}

// Absetzen am Knoten SS1 mit Launch_V (c1m1a_begin_mission_4e7ab0, 0x915, dispatch_133_497b60).
void check_c1m1a_landing(const files::FileSystem& fs, units::UnitList& list, const SpawnContext& ctx,
                         const units::Unit& lt) {
    const nav::NodeIndex ss1 = ctx.nav->find_by_note("SS1");
    REQUIRE(ss1 != nav::kNoIndex);
    auto ff = ai::load_formation_file(fs);
    REQUIRE(ff.ok());
    // Die Exe übergibt "launch_v", die Datei heißt "Launch_V": genaue Suche findet nichts, find_formation schon.
    CHECK(ff->find(kLandingFormation) == nullptr);
    const ai::Formation* launch = find_formation(*ff, kLandingFormation);
    REQUIRE(launch);
    CHECK_EQ(launch->name, std::string("Launch_V"));
    CHECK_EQ(land_strike_team(list, ctx.nav->node(ss1).pos, {0.0f, 1.0f, 0.0f}, launch, ctx.ground), 1);
    CHECK_NEAR(lt.position.x, ctx.nav->node(ss1).pos.x, 1e-4);
    CHECK_NEAR(lt.position.y, ctx.nav->node(ss1).pos.y, 1e-4);
    CHECK_NEAR(lt.yaw, 1.5707963, 1e-4);
    // Der Knoten liegt 2 m über dem Hallenboden (Messung: Knoten z 9,578, Höhenfeld 7,578); der Leutnant steht auf dem
    // Boden.
    CHECK_NEAR(lt.position.z, ctx.nav->node(ss1).pos.z - 2.0f, 1e-3);
}

// Kamera folgt dem Strike-Team: Ziel 2 m über dem Leutnant.
void check_camera_follows(const world::Heightfield& field, const units::UnitList& list, const units::Unit& lt) {
    world::GameCamera cam(field);
    cam.set_members(camera_members(list));
    input::CameraControl control;
    control.tick(1.0 / 30.0, cam);
    CHECK_NEAR(control.pose().target.x, lt.position.x, 1e-3);
    CHECK_NEAR(control.pose().target.y, lt.position.y, 1e-3);
    CHECK_NEAR(control.pose().target.z, lt.position.z + 2.0f, 1e-3);
}

// Strike-Team aus Vorlage 0, wenn training.plt fehlt (platoon_new_preset_4af160): Zahl der belegten Plätze 36..56.
void check_preset_team(const files::FileSystem& fs, const units::AttrTable& attr, const SpawnContext& ctx) {
    auto promote = units::load_promote(fs);
    REQUIRE(promote.ok());
    const units::LoadoutCatalog loadout = units::loadout_catalog(units::type_table());
    const units::PresetContext pctx{attr, *promote, loadout, catalog(), {}};
    MsvcRand rng(1);
    const std::tm now{};
    auto preset = units::new_platoon_from_preset(0, {pctx, rng}, now);
    REQUIRE(preset.ok());
    CHECK_EQ(std::string(preset->current_level), std::string("C1M1A"));
    const units::PlatoonSoldiers preset_soldiers = units::soldiers_from_platoon(*preset, catalog());
    const int preset_team = strike_team_size(preset_soldiers);
    SpawnContext pc = ctx;
    pc.platoon = preset_soldiers;
    units::UnitList plist;
    CHECK_EQ(spawn_strike_team(plist, pc), preset_team);
    CHECK_EQ(preset_team, 1);
    int leaders = 0;
    plist.for_each([&](const units::Unit& u) { leaders += u.has(units::UnitLeader) ? 1 : 0; });
    CHECK_EQ(leaders, 1);
    // Führer aller vier Trainingsvorlagen (best_slot_le6_4affd0) ist Platz 36 = kLieutenantSlot.
    for (int w = 0; w < units::kPresetCount; ++w) {
        MsvcRand r2(1);
        auto p = units::new_platoon_from_preset(w, {pctx, r2}, now);
        REQUIRE(p.ok());
        CHECK_EQ(units::preset_leader_slot(units::soldiers_from_platoon(*p, catalog())), kLieutenantSlot);
    }
}

// Erwartung je Typ aus den Quellen: P-Zeilen, Kartenobjekte der sieben Klassen, Typ-9-Knoten mit 0x1000000,
// Strike-Team (wirksamer Typ).
std::map<int, int> expected_types(const Mission& m, const units::PlatoonSoldiers& soldiers) {
    std::map<int, int> expect;
    if (m.files->placement)
        for (const PlacementUnit& pu : m.files->placement->units) ++expect[pu.type];
    for (const FeatureRule& rule : feature_rules())
        for (const MapFeature& f : m.features)
            if (f.class_name == rule.class_name) ++expect[rule.type];
    m.net->for_each_of_type(nav::kTypeBughole, [&](nav::NodeIndex i) {
        if (m.net->node(i).flags & 0x1000000u) ++expect[kTypeBughole];
        return true;
    });
    for (int s = kStrikeTeamFirstSlot; s < kStrikeTeamFirstSlot + kStrikeTeamSlots; ++s)
        if (soldiers[static_cast<size_t>(s)]) ++expect[soldiers[static_cast<size_t>(s)]->effective_type()];
    return expect;
}

// Bauwerke der Platzierung stehen auf der Höhe der Zeile (Schneehügel von C2M1, Brüstungen auf Objekten).
void check_units_on_ground(const Mission& m, const SpawnReport& r, const units::UnitList& list,
                           const std::string& name) {
    const world::Heightfield& field = *m.field;
    std::map<units::UnitId, float> placed_z;
    for (const auto& [index, id] : r.placement_units) {
        const float z = m.files->placement->units[index].position.z;
        if (z != 0.0f) placed_z[id] = z;
    }
    // Jede übrige Einheit liegt auf dem Boden, wo es einen gibt, und lebt (auch Twin50/80 und Spezialisten).
    list.for_each([&](const units::Unit& u) {
        const std::optional<float> g = field.height_at(u.position.x, u.position.y);
        const auto fixed = placed_z.find(u.id);
        if (fixed != placed_z.end() && u.kind == units::UnitKind::Structure)
            CHECK_NEAR(u.position.z, fixed->second, 1e-4);
        else if (g)
            CHECK_NEAR(u.position.z, *g, 1e-4);
        if (!(u.health > 0.0f))
            CHECK_EQ(name + " ohne Gesundheit: " + std::string(catalog().name_of(u.type)), std::string());
    });
}

// Ein Einsatz: Einheiten anlegen, Zahl je Typ, Höhe und Gesundheit prüfen; liefert die Zahl der Einheiten.
size_t check_level_units(const files::FileSystem& fs, const units::AttrTable& attr,
                         const units::PlatoonSoldiers& soldiers, const LevelEntry& level) {
    Diagnostics diag;
    Mission m = load_mission(fs, level, &diag);
    REQUIRE(m.files.has_value());
    REQUIRE(m.net.has_value());
    REQUIRE(m.field.has_value());
    MsvcRand rng(1);
    Diagnostics sd;
    SpawnContext ctx{catalog(), attr};
    ctx.platoon = soldiers;
    ctx.nav = &*m.net;
    ctx.files = &*m.files;
    ctx.features = m.features;
    const world::Heightfield& field = *m.field;
    ctx.ground = [&field](float x, float y) { return field.height_at(x, y); };
    ctx.rng = &rng;
    ctx.diag = &sd;
    ctx.log = [](std::string_view) {};
    units::UnitList list;
    const SpawnReport r = spawn_mission_units(list, ctx);
    const std::string name(level.name);
    CHECK_EQ(name + " failed " + std::to_string(r.failed), name + " failed 0");
    CHECK_EQ(name + " diag " + std::to_string(sd.size()), name + " diag 0");
    const std::map<int, int> expect = expected_types(m, soldiers);
    int sum = 0;
    for (const auto& [type, n] : expect) {
        CHECK_EQ(name + " Typ " + std::to_string(type) + ": " +
                     std::to_string(count_type(list, static_cast<units::TypeId>(type))),
                 name + " Typ " + std::to_string(type) + ": " + std::to_string(n));
        sum += n;
    }
    CHECK_EQ(static_cast<int>(list.size()), sum);
    CHECK_EQ(r.total(), sum);
    check_units_on_ground(m, r, list, name);
    return list.size();
}

}  // namespace

TEST("mission: C1M1A legt Strike-Team, Klappziele und keine Sonderfigur Reid an (Daten)") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    auto attr = units::load_db_attr(fs);
    REQUIRE(attr.ok());
    const LevelEntry* level = level_by_name(level_table(), "C1M1A");
    REQUIRE(level);
    Diagnostics diag;
    Mission m = load_mission(fs, *level, &diag);
    REQUIRE(m.files.has_value());
    CHECK(!m.files->placement.has_value());  // c1m1a hat keine placement.txt
    REQUIRE(m.net.has_value());
    REQUIRE(m.field.has_value());

    // Strike-Team aus training.plt (Zug des Trainings, CurrentLevel C1M1A).
    auto plt = game_data::load_platoon(fs, game_data::kSlotTraining);
    REQUIRE(plt.ok());
    const units::PlatoonSoldiers soldiers = units::soldiers_from_platoon(*plt, catalog());
    const int expected_team = strike_team_size(soldiers);

    std::vector<std::string> log;
    SpawnContext ctx{catalog(), *attr};
    ctx.platoon = soldiers;
    ctx.nav = &*m.net;
    ctx.files = &*m.files;
    ctx.features = m.features;
    const world::Heightfield& field = *m.field;
    ctx.ground = [&field](float x, float y) { return field.height_at(x, y); };
    ctx.log = [&](std::string_view l) { log.emplace_back(l); };
    units::UnitList list;
    const SpawnReport r = spawn_mission_units(list, ctx);
    CHECK_EQ(r.failed, 0);
    CHECK_EQ(r.placement, 0);
    CHECK_EQ(r.bugholes, 0);  // c1m1a hat keine Typ-9-Knoten
    CHECK_EQ(r.strike_team, expected_team);
    CHECK_EQ(r.strike_team, 1);  // training.plt: nur Unit36, der Leutnant
    check_c1m1a_targets(m.features, list);
    const units::Unit* lt = leader_of(list);
    REQUIRE(lt);
    CHECK_EQ(lt->platoon_slot, 36);
    CHECK_EQ(std::string(catalog().name_of(lt->type)), std::string("ST_UNIT_TYPE_TERRAN_MI_0"));
    CHECK(lt->has(units::UnitStrikeTeam | units::UnitCameraGroup));
    CHECK(lt->health > 0.0f);
    REQUIRE(r.names.size() == 1u);
    CHECK_EQ(log[0].substr(0, 29), std::string("MISSCONT: Creating Unit [36]:"));
    // Major Reid gibt es in C1M1A nicht (kein Label "Reid"; c1m1a_special_unit_reid_4e82a0 findet nichts).
    CHECK(list.find_label("Reid") == nullptr);

    check_c1m1a_landing(fs, list, ctx, *lt);

    check_camera_follows(field, list, *lt);

    check_preset_team(fs, *attr, ctx);
}

TEST("mission: C1M1D hat Major Reid aus der Platzierung (Daten)") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    auto attr = units::load_db_attr(fs);
    REQUIRE(attr.ok());
    const LevelEntry* level = level_by_name(level_table(), "C1M1D");
    REQUIRE(level);
    Mission m = load_mission(fs, *level, nullptr);
    REQUIRE(m.files.has_value());
    SpawnContext ctx{catalog(), *attr};
    ctx.files = &*m.files;
    ctx.log = [](std::string_view) {};
    units::UnitList list;
    spawn_placement(list, ctx);
    const units::Unit* reid = list.find_label("Reid");
    REQUIRE(reid);
    // c1m1a_special_unit_reid_4e82a0 prüft zusätzlich Flag 0x10000 (Terraner) im Attributsatz.
    CHECK((attr->rows[static_cast<size_t>(reid->type)].flags & units::kFlagTerran) != 0);
    CHECK(reid->kind == units::UnitKind::Soldier);
}

TEST("mission: alle 25 Einsätze legen ihre Einheiten an, Zahl je Typ (Daten)") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    auto attr = units::load_db_attr(fs);
    REQUIRE(attr.ok());
    auto plt = game_data::load_platoon(fs, game_data::kSlotTraining);
    REQUIRE(plt.ok());
    const units::PlatoonSoldiers soldiers = units::soldiers_from_platoon(*plt, catalog());
    int levels = 0, total = 0;
    for (const LevelEntry& level : level_table()) {
        const size_t n = check_level_units(fs, *attr, soldiers, level);
        ++levels;
        total += static_cast<int>(n);
    }
    CHECK_EQ(levels, 25);
    CHECK(total > 977);  // mehr als alle P-Zeilen der Installation (ki-missionen.md 2.3)
}

TEST("mission: Bug-Daten der Platzierung in C2M2 (Daten)") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    auto attr = units::load_db_attr(fs);
    REQUIRE(attr.ok());
    const LevelEntry* level = level_by_name(level_table(), "C2M2");
    REQUIRE(level);
    Mission m = load_mission(fs, *level, nullptr);
    REQUIRE(m.files.has_value());
    REQUIRE(m.files->placement.has_value());
    // Erwartung: Einheiten der Platzierung mit Bugdaten (Gehirn brain.txt, Rhinos rhino_*.txt).
    int expected = 0;
    for (const auto& d : m.files->unit_bug_data) expected += d ? 1 : 0;
    CHECK(expected >= 10);  // c2m2/placement.txt: 14 F-Zeilen hinter BUG_-Zeilen (Zählung 3.12.)
    SpawnContext ctx{catalog(), *attr};
    ctx.files = &*m.files;
    ctx.log = [](std::string_view) {};
    units::UnitList list;
    SpawnReport report;
    spawn_placement(list, ctx, &report);
    int brains = 0;
    const int n = apply_placement_bug_data(list, *m.files, report, [&](units::Unit& u, const BugData& d) {
        // Jede versorgte Einheit ist ein Bug; Daten wie die der gleichen Platzierungszeile.
        CHECK(u.kind == units::UnitKind::Bug);
        CHECK(bug_type_reads_bug_data(u.type));
        if (d.brain_bughole_group) ++brains;
    });
    CHECK_EQ(n, expected);
    for (const auto& [index, id] : report.placement_units) {
        const units::Unit* u = list.find(id);
        REQUIRE(u);
        CHECK_EQ(int(u->type), m.files->placement->units[index].type);
    }
    std::printf("             C2M2: %d Bugs mit Daten, davon %d mit brain_bughole_group\n", n, brains);
}
