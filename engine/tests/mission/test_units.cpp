// Einheiten des Einsatzes anlegen (mission/units.h; Paket w6-einsatzeinheiten): Typbereiche, Platzierung,
// Kartenobjekte, Wanzenlöcher an Knoten, Strike-Team, Absetzen in Formation, Quelle der Kameragruppen, Debug-Befehle
// und mit RESTTA_DATA C1M1A und alle 25 Einsätze der Installation.
#include "test.h"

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

const units::TypeCatalog& catalog() {
    static const units::TypeCatalog c(units::type_table());
    return c;
}

// Attributtabelle mit wenigen Zeilen: HP, SIZE, Flags.
units::AttrTable small_attr() {
    units::AttrTable t;
    const auto row = [&](int type, float hp, float size, uint32_t flags) {
        units::AttrRecord& r = t.rows[static_cast<size_t>(type)];
        r.id = static_cast<units::TypeId>(type);
        r.stats.hp = hp;
        r.stats.size = size;
        r.stats.str = 30;
        r.flags = flags;
        t.present[static_cast<size_t>(type)] = true;
    };
    row(15, 70.0f, 1.22f, 0xfe680400u);   // BUG_WARRIOR
    row(kTypeBughole, 150.0f, 5.0f, 0);   // PE_BUGHOLE
    row(kTypeTargetRed, 40.0f, 0.0f, 0);  // Klappziele
    row(kTypeTargetBlue, 40.0f, 0.0f, 0);
    row(122, 80.0f, 1.1f, 0xfe680001u);  // TERRAN_MI_0
    row(123, 80.0f, 1.1f, 0xfe680003u);  // TERRAN_MI_FEM_0 (Flag 2 weiblich)
    return t;
}

int count_type(const units::UnitList& list, units::TypeId type) {
    int n = 0;
    list.for_each([&](const units::Unit& u) { n += u.type == type ? 1 : 0; });
    return n;
}

units::Soldier soldier(const char* name, units::TypeId base, int slot) {
    units::Soldier s;
    s.name = name;
    s.base = base;
    s.slot = slot;
    s.stats[static_cast<size_t>(units::SoldierStat::Hp)] = 90.0f;
    s.equipment[units::kWeapon0] = 190;
    return s;
}

}  // namespace

// ---- Ohne Spieldaten -------------------------------------------------------------------------------------------

TEST("mission: Einheiten Typbereiche und Parteien") {
    CHECK(unit_kind(13) == units::UnitKind::Bug);
    CHECK(unit_kind(28) == units::UnitKind::Bug);
    CHECK(unit_kind(29) == units::UnitKind::Structure);
    CHECK(unit_kind(kTypeBughole) == units::UnitKind::Structure);
    CHECK(unit_kind(kTypeTargetRed) == units::UnitKind::Structure);
    CHECK(unit_kind(92) == units::UnitKind::Soldier);  // Anzug als wirksamer Typ
    CHECK(unit_kind(122) == units::UnitKind::Soldier);
    CHECK(unit_kind(142) == units::UnitKind::Soldier);
    CHECK(unit_kind(143) == units::UnitKind::Structure);
    CHECK(unit_kind(198) == units::UnitKind::Vehicle);  // Twin50
    CHECK(unit_kind(201) == units::UnitKind::Vehicle);
    CHECK(unit_kind(202) == units::UnitKind::Structure);
    CHECK(unit_kind(212) == units::UnitKind::Soldier);
    CHECK(side_from_mask(1) == units::Side::Human);
    CHECK(side_from_mask(3) == units::Side::Human);
    CHECK(side_from_mask(2) == units::Side::Computer);
    CHECK(side_from_mask(0) == units::Side::Computer);
    CHECK_NEAR(yaw_from_direction({0.0f, 1.0f, 0.0f}), 1.5707963, 1e-6);
    CHECK_NEAR(yaw_from_direction({}), 0.0, 1e-9);
    // Typen der Kartenobjekte gegen den Typkatalog (Namen aus 0x58e9f0).
    CHECK_EQ(std::string(catalog().name_of(kTypeTargetRed)), std::string("ST_UNIT_TYPE_PE_POPTARGET_RED"));
    CHECK_EQ(std::string(catalog().name_of(kTypeTargetBlue)), std::string("ST_UNIT_TYPE_PE_POPTARGET_BLUE"));
    CHECK_EQ(std::string(catalog().name_of(kTypeBughole)), std::string("ST_UNIT_TYPE_PE_BUGHOLE"));
    CHECK_EQ(feature_rules().size(), 7u);
}

TEST("mission: Einheiten aus Platzierung, Kartenobjekten, Knoten und Zug") {
    const units::AttrTable attr = small_attr();
    // Platzierung: zwei Bugs, einer mit Datendatei (Label, schläft, unsichtbar, HPScale).
    MissionFiles files;
    files.mission = "C9M9";
    Placement pl;
    PlacementUnit a;
    a.type_name = "ST_UNIT_TYPE_BUG_WARRIOR";
    a.type = 15;
    a.owner_mask = 2;
    a.position = {10.0f, 20.0f, 99.0f};
    a.facing = {0.0f, -1.0f, 0.0f};
    a.data_file = 0;
    // b: dieselbe Datendatei, aber am Dateiende angelegt (runs_hp_scale false): ORIGINAL ohne HPScale.
    PlacementUnit b = a;
    b.position = {30.0f, 20.0f, 1.0f};
    b.runs_hp_scale = false;
    pl.units = {a, b};
    files.placement = pl;
    MissionDataFile df;
    df.found = true;
    df.unit.label = "Bossbug";
    df.unit.dormant = true;
    df.unit.visible = false;
    df.unit.hp_scale = 0.5f;
    files.data_files.push_back(df);
    // Kartenobjekte: zwei rote, ein blaues Klappziel, ein Haus.
    std::vector<MapFeature> features = {{"Target Red", "TR1", {5, 5, 0}, 0},
                                        {"Building", "H", {6, 6, 0}, 1},
                                        {"Target Blue", "TB1", {7, 5, 0}, 2},
                                        {"Target Red", "TR2", {9, 5, 0}, 3}};
    // Wegnetz: ein Typ-9-Knoten mit Schalter 0x1000000, einer ohne, ein normaler Knoten.
    const char* net_text =
        "N 1 17367040 (100,100,0) 3\r\n\tA 1 1_1\r\n"
        "N 2 589824 (120,100,0) 3\r\n\tA 2 2_1\r\n"
        "N 3 65536 (140,100,0) 3\r\n";
    auto nf = nav::parse_nav_file(net_text);
    REQUIRE(nf.ok());
    auto net = nav::NavMesh::build(*nf);
    REQUIRE(net.ok());
    // Zug: Platz 36 (Leutnant), 40 (weiblich), Platz 10 außerhalb des Strike-Teams.
    units::PlatoonSoldiers platoon{};
    platoon[36] = soldier("Rico", 122, 36);
    platoon[40] = soldier("Dizzy", 123, 40);
    platoon[10] = soldier("Reserve", 122, 10);

    std::vector<std::string> log;
    Diagnostics diag;
    SpawnContext ctx{catalog(), attr};
    ctx.platoon = platoon;
    ctx.nav = &*net;
    ctx.files = &files;
    ctx.features = features;
    ctx.ground = [](float x, float) -> std::optional<float> {
        if (x < 0.0f) return std::nullopt;
        return 4.0f;
    };
    ctx.diag = &diag;
    ctx.log = [&](std::string_view l) { log.emplace_back(l); };

    units::UnitList list;
    const SpawnReport r = spawn_mission_units(list, ctx);
    CHECK_EQ(r.placement, 2);
    CHECK_EQ(r.features, 3);
    CHECK_EQ(r.bugholes, 1);
    CHECK_EQ(r.strike_team, 2);
    CHECK_EQ(r.failed, 0);
    CHECK_EQ(list.size(), 8u);
    CHECK(diag.empty());
    CHECK_EQ(r.per_type[15], 2);
    CHECK_EQ(r.per_type[kTypeTargetRed], 2);
    CHECK_EQ(r.per_type[kTypeTargetBlue], 1);
    CHECK_EQ(r.per_type[kTypeBughole], 1);
    CHECK_EQ(r.per_type[122] + r.per_type[123], 2);

    // Reihenfolge wie fn_4edb00: Platzierung, Kartenobjekte (Regelreihenfolge: rot vor blau), Knoten, Zug.
    const units::Unit* u1 = list.find(1);
    REQUIRE(u1);
    CHECK(u1->type == 15);
    CHECK(u1->kind == units::UnitKind::Bug);
    CHECK(u1->side == units::Side::Computer);
    CHECK_EQ(u1->label, std::string("Bossbug"));
    CHECK(u1->has(units::UnitAsleep));
    CHECK(u1->has(units::UnitHidden));
    CHECK_NEAR(u1->health, 35.0f, 1e-5);  // HPScale 0.5 auf HP 70
    CHECK_NEAR(u1->max_health, 70.0f, 1e-5);
    CHECK_NEAR(u1->radius, 1.22f, 1e-6);     // SIZE
    CHECK_NEAR(u1->position.z, 4.0f, 1e-6);  // Bodenhöhe statt z der Datei
    CHECK_NEAR(u1->yaw, -1.5707963, 1e-6);
    CHECK_NEAR(u1->draw_position.current().x, 10.0f, 1e-6);
    const units::Unit* u2 = list.find(2);
    REQUIRE(u2);
    CHECK_NEAR(u2->health, 70.0f, 1e-5);          // ORIGINAL: letzte Einheit der Datei ohne plparse_scale_493570
    CHECK_EQ(u2->label, std::string("Bossbug"));  // übrige Schlüssel der Datendatei wirken trotzdem
    CHECK(u2->has(units::UnitAsleep | units::UnitHidden));
    CHECK(list.find(3)->type == kTypeTargetRed);
    CHECK(list.find(4)->type == kTypeTargetRed);
    CHECK(list.find(5)->type == kTypeTargetBlue);
    CHECK(list.find(5)->has(units::UnitNoSelect));
    CHECK(list.find(5)->side == units::Side::Computer);
    const units::Unit* hole = list.find(6);
    REQUIRE(hole);
    CHECK(hole->type == kTypeBughole);
    CHECK_EQ(hole->label, std::string("1_1"));
    CHECK_NEAR(hole->position.x, 100.0f, 1e-6);
    const units::Unit* lt = list.find(7);
    REQUIRE(lt);
    CHECK(lt->type == 122);
    CHECK_EQ(lt->platoon_slot, 36);
    CHECK(lt->has(units::UnitStrikeTeam | units::UnitCameraGroup | units::UnitLeader));
    CHECK_NEAR(lt->health, 90.0f, 1e-5);  // Werteblock des Soldaten (0x233)
    CHECK_EQ(lt->weapons[0].type, 190);
    CHECK_NEAR(lt->position.x, 0.0f, 1e-6);  // Lage (0, 0) wie 0x4f00e0
    CHECK_NEAR(lt->position.z, 4.0f, 1e-6);
    CHECK_NEAR(lt->yaw, 1.5707963, 1e-6);
    const units::Unit* fem = list.find(8);
    REQUIRE(fem);
    CHECK(!fem->has(units::UnitLeader));
    CHECK(fem->has(units::UnitStrikeTeam));
    // Modell aus dem Typkatalog (Animationsmodell, weiblich aus Flag 2).
    CHECK(!lt->model.empty());
    CHECK(fem->model != lt->model);
    REQUIRE(r.names.size() == 2u);
    CHECK_EQ(r.names[0].second, std::string("Rico"));

    // Logzeilen: je Soldat wie 0x5854a0, dann Zählung je Typ und Summe.
    REQUIRE(!log.empty());
    CHECK_EQ(log[0], std::string("MISSCONT: Creating Unit [36]: [Rico],[36]"));
    CHECK_EQ(log[1], std::string("MISSCONT: Creating Unit [40]: [Dizzy],[40]"));
    bool summary = false;
    for (const std::string& l : log) summary |= l.find("MISSCONT: 8 units created") == 0;
    CHECK(summary);
}

TEST("mission: Einheit für das Skript (spawn_unit)") {
    const units::AttrTable attr = small_attr();
    SpawnContext ctx{catalog(), attr};
    Diagnostics diag;
    ctx.diag = &diag;
    units::UnitList list;
    SpawnRequest req;
    req.type_name = "ST_UNIT_TYPE_BUG_WARRIOR";
    req.position = {1, 2, 3};
    req.label = "Worker";
    req.flags = units::UnitScripted;
    const units::UnitId id = spawn_unit(list, req, ctx);
    REQUIRE(id != units::kNoUnit);
    CHECK(list.find_label("worker") != nullptr);
    CHECK(list.find(id)->has(units::UnitScripted));
    CHECK_NEAR(list.find(id)->position.z, 3.0f, 1e-6);  // ohne Bodenhöhe z der Anfrage
    // Objekt ohne Typ (Käfig).
    SpawnRequest cage;
    cage.model = "Export/Pows/c1m1_bugcage.pow";
    const units::UnitId cid = spawn_unit(list, cage, ctx);
    REQUIRE(cid != units::kNoUnit);
    CHECK(list.find(cid)->kind == units::UnitKind::Object);
    CHECK_EQ(list.find(cid)->model, cage.model);
    // Unbekannter Typ: kNoUnit mit Diagnose.
    SpawnRequest bad;
    bad.type_name = "ST_UNIT_TYPE_GIBTSNICHT";
    CHECK_EQ(spawn_unit(list, bad, ctx), units::kNoUnit);
    REQUIRE(diag.size() == 1u);
    CHECK_EQ(diag[0].code, std::string("mission.spawn_type"));
}

TEST("mission: Strike-Team absetzen in Formation (formation_apply_492390)") {
    const units::AttrTable attr = small_attr();
    units::PlatoonSoldiers platoon{};
    platoon[37] = soldier("B", 122, 37);
    platoon[36] = soldier("A", 122, 36);
    platoon[38] = soldier("C", 122, 38);
    SpawnContext ctx{catalog(), attr};
    ctx.platoon = platoon;
    ctx.log = [](std::string_view) {};
    units::UnitList list;
    REQUIRE(spawn_strike_team(list, ctx) == 3);
    auto ff = ai::parse_formation_file(
        "[ Test ]\nCount = 2\nOffset[ 0] = ( 15, 23,0.0)\nOrientation[ 0] = ( 0, 1,0.0)\n"
        "Offset[ 1] = ( 17, 21,0.0)\nOrientation[ 1] = ( 0, 1,0.0)\n");
    REQUIRE(ff.ok());
    const ai::Formation* f = ff->find("Test");
    REQUIRE(f);
    CHECK(find_formation(*ff, "tEST") == f);
    CHECK(find_formation(*ff, "Tes") == nullptr);
    // Blick -x: Drehung um +90 Grad (von +y auf -x).
    const GroundFn ground = [](float, float) -> std::optional<float> { return 2.0f; };
    CHECK_EQ(land_strike_team(list, {200.0f, 300.0f, 0.0f}, {-1.0f, 0.0f, 0.0f}, f, ground), 2);
    const units::Unit* lead = list.find(1);  // Platz 36 = Leutnant
    REQUIRE(lead->has(units::UnitLeader));
    CHECK_NEAR(lead->position.x, 200.0f, 1e-4);
    CHECK_NEAR(lead->position.y, 300.0f, 1e-4);
    CHECK_NEAR(lead->position.z, 2.0f, 1e-6);
    CHECK_NEAR(lead->yaw, 3.14159265, 1e-4);
    // Platz 1: Versatz (2, -2) relativ zu Platz 0, um 90 Grad gedreht: (2, 2).
    const units::Unit* second = list.find(2);
    CHECK_NEAR(second->position.x, 202.0f, 1e-4);
    CHECK_NEAR(second->position.y, 302.0f, 1e-4);
    // Count 2: die dritte Einheit bleibt stehen.
    CHECK_NEAR(list.find(3)->position.x, 0.0f, 1e-6);
    // Ohne Formation stehen alle am Punkt.
    CHECK_EQ(land_strike_team(list, {50.0f, 60.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, nullptr, ground), 3);
    CHECK_NEAR(list.find(3)->position.x, 50.0f, 1e-6);
    const std::optional<vec2> c = strike_team_centre(list);
    REQUIRE(c.has_value());
    CHECK_NEAR(c->x, 50.0f, 1e-5);
}

TEST("mission: Quelle der Kameragruppen aus der UnitList") {
    units::UnitList list;
    units::Unit a;
    a.flags = units::UnitCameraGroup | units::UnitSelected;
    a.place({10, 20, 0}, 0.0f);
    units::Unit b;  // ohne Flag
    b.place({30, 20, 0}, 0.0f);
    units::Unit c;
    c.flags = units::UnitCameraGroup | units::UnitDead;
    units::Unit d;
    d.flags = units::UnitCameraGroup;
    d.place({50, 20, 0}, 1.5707963f);
    list.add(a);
    list.add(b);
    list.add(c);
    list.add(d);
    std::vector<world::GameCamera::Member> m;
    camera_members(list)(m);
    REQUIRE(m.size() == 2u);
    CHECK_EQ(m[0].unit, 1u);
    CHECK(m[0].selected);
    CHECK_EQ(m[1].unit, 4u);
    CHECK_NEAR(m[1].direction.y, 1.0f, 1e-6);
    CHECK_NEAR(m[1].position.x, 50.0f, 1e-6);
}

TEST("mission: Debug-Befehle units und unit, Klickziel unit:") {
    debug::Registry reg;  // vor den angemeldeten Objekten: sie melden sich beim Zerstören ab
    const units::AttrTable attr = small_attr();
    units::PlatoonSoldiers platoon{};
    platoon[36] = soldier("Johnny", 122, 36);
    SpawnContext ctx{catalog(), attr};
    ctx.platoon = platoon;
    ctx.log = [](std::string_view) {};
    units::UnitList list;
    SpawnReport report;
    spawn_strike_team(list, ctx, &report);
    SpawnRequest req;
    req.type = kTypeTargetRed;
    req.position = {120.0f, 100.0f, 0.0f};
    req.label = "Reid";
    spawn_unit(list, req, ctx);
    land_strike_team(list, {100.0f, 100.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, nullptr, {});

    UnitDebug dbg(list, catalog());
    dbg.set_names(report.names);
    dbg.register_debug(reg);
    REQUIRE(reg.find("units") != nullptr);
    REQUIRE(reg.find("unit") != nullptr);

    debug::Output out;
    const debug::Args none;
    CHECK((*reg.find("units"))(none, out).kind() == debug::Outcome::Kind::Done);
    REQUIRE(out.lines().size() == 5u);
    CHECK(out.lines()[0].find("1 label=- name=Johnny typ=TERRAN_MI_0 art=soldat partei=mensch lage=100.00,100.00") ==
          0);
    CHECK(out.lines()[0].find("flags=striketeam,leutnant,kamera") != std::string::npos);
    CHECK(out.lines()[1].find("2 label=Reid") == 0);
    CHECK(out.lines()[1].find("art=struktur partei=computer") != std::string::npos);
    CHECK_EQ(out.lines()[2], std::string("mensch: 1 lebend, 0 tot"));
    CHECK_EQ(out.lines()[3], std::string("computer: 1 lebend, 0 tot"));
    CHECK_EQ(out.lines()[4], std::string("gesamt: 2"));

    out.clear();
    debug::Args reid;
    reid.push("reid", false);
    CHECK((*reg.find("unit"))(reid, out).kind() == debug::Outcome::Kind::Done);
    bool has_type = false, has_label = false;
    for (const std::string& l : out.lines()) {
        has_type |= l == "typ: PE_POPTARGET_RED (44)";
        has_label |= l == "label: Reid";
    }
    CHECK(has_type);
    CHECK(has_label);
    debug::Args missing;
    missing.push("Gibtsnicht", false);
    CHECK((*reg.find("unit"))(missing, out).kind() == debug::Outcome::Kind::Failed);

    // Klickziel ohne Ansicht: Fehler.
    std::string error;
    bool known = false;
    CHECK(!reg.resolve_target("unit:Reid", error, known).has_value());
    CHECK(known);
    CHECK(!error.empty());
    // Ansicht: Kamera über Johnny, Blick auf ihn.
    world::Heightfield field;
    {
        world::HeightfieldDesc d;
        d.cells_x = d.cells_y = 30;
        d.heights.assign(121u * 121u, 0.0f);
        REQUIRE(field.build(d).ok());
    }
    const world::GameCamera cam(field);
    const input::CameraPose pose = cam.start_pose({100.0f, 100.0f});
    const world::CameraView view = world::make_camera_view(pose, 640, 480);
    dbg.set_view_source([&view]() -> std::optional<world::CameraView> { return view; });
    error.clear();
    const std::optional<debug::Point> p = reg.resolve_target("unit:Johnny", error, known);
    REQUIRE(p.has_value());
    CHECK(std::abs(p->x - 320) <= 2);
    CHECK(p->y < 240);  // Mitte in halber Höhe liegt über dem Bodenpunkt in der Bildmitte
    CHECK(p->y > 200);
    const std::optional<debug::Point> p1 = reg.resolve_target("unit:1", error, known);
    REQUIRE(p1.has_value());
    CHECK(*p1 == *p);
    // Reid liegt 20 m rechts (+x) bei Gieren pi: im Bild links oder rechts, jedenfalls nicht in der Mitte.
    const std::optional<debug::Point> pr = reg.resolve_target("unit:Reid", error, known);
    if (pr) CHECK(std::abs(pr->x - 320) > 20);
    // Hinter der Kamera.
    units::UnitList behind;
    units::Unit far;
    far.label = "Hinten";
    far.place(pose.eye + (pose.eye - pose.target) * 2.0f, 0.0f);
    behind.add(far);
    UnitDebug dbg2(behind, catalog());
    dbg2.set_view_source([&view]() -> std::optional<world::CameraView> { return view; });
    error.clear();
    CHECK(!dbg2.resolve("Hinten", error).has_value());
    CHECK(error.find("hinter der Kamera") != std::string::npos);
}

// ---- Mit Spieldaten ------------------------------------------------------------------------------------------

namespace {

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
    int expected_team = 0;
    for (int s = kStrikeTeamFirstSlot; s < kStrikeTeamFirstSlot + kStrikeTeamSlots; ++s)
        expected_team += soldiers[static_cast<size_t>(s)] ? 1 : 0;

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
    // Klappziele des Schießstands aus den Kartenobjekten (c1m1a_find_special_units_4e81b0 zählt 0x2c, 0x2b, 0x2a).
    int red = 0, green = 0, blue = 0;
    for (const MapFeature& f : m.features) {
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
    // Leutnant.
    const units::Unit* lt = nullptr;
    list.for_each([&](const units::Unit& u) {
        if (u.has(units::UnitLeader)) lt = &u;
    });
    REQUIRE(lt);
    CHECK_EQ(lt->platoon_slot, 36);
    CHECK_EQ(std::string(catalog().name_of(lt->type)), std::string("ST_UNIT_TYPE_TERRAN_MI_0"));
    CHECK(lt->has(units::UnitStrikeTeam | units::UnitCameraGroup));
    CHECK(lt->health > 0.0f);
    REQUIRE(r.names.size() == 1u);
    CHECK_EQ(log[0].substr(0, 29), std::string("MISSCONT: Creating Unit [36]:"));
    // Major Reid gibt es in C1M1A nicht (kein Label "Reid"; c1m1a_special_unit_reid_4e82a0 findet nichts).
    CHECK(list.find_label("Reid") == nullptr);

    // Absetzen am Knoten SS1 mit Launch_V (c1m1a_begin_mission_4e7ab0, 0x915, dispatch_133_497b60).
    const nav::NodeIndex ss1 = m.net->find_by_note("SS1");
    REQUIRE(ss1 != nav::kNoIndex);
    auto ff = ai::load_formation_file(fs);
    REQUIRE(ff.ok());
    // Die Exe übergibt "launch_v", die Datei heißt "Launch_V": genaue Suche findet nichts, find_formation schon.
    CHECK(ff->find(kLandingFormation) == nullptr);
    const ai::Formation* launch = find_formation(*ff, kLandingFormation);
    REQUIRE(launch);
    CHECK_EQ(launch->name, std::string("Launch_V"));
    CHECK_EQ(land_strike_team(list, m.net->node(ss1).pos, {0.0f, 1.0f, 0.0f}, launch, ctx.ground), 1);
    CHECK_NEAR(lt->position.x, m.net->node(ss1).pos.x, 1e-4);
    CHECK_NEAR(lt->position.y, m.net->node(ss1).pos.y, 1e-4);
    CHECK_NEAR(lt->yaw, 1.5707963, 1e-4);
    // Der Knoten liegt 2 m über dem Hallenboden (Messung: Knoten z 9,578, Höhenfeld 7,578); der Leutnant steht auf dem
    // Boden.
    CHECK_NEAR(lt->position.z, m.net->node(ss1).pos.z - 2.0f, 1e-3);

    // Kamera folgt dem Strike-Team: Ziel 2 m über dem Leutnant.
    world::GameCamera cam(field);
    cam.set_members(camera_members(list));
    input::CameraControl control;
    control.tick(1.0 / 30.0, cam);
    CHECK_NEAR(control.pose().target.x, lt->position.x, 1e-3);
    CHECK_NEAR(control.pose().target.y, lt->position.y, 1e-3);
    CHECK_NEAR(control.pose().target.z, lt->position.z + 2.0f, 1e-3);

    // Strike-Team aus Vorlage 0, wenn training.plt fehlt (platoon_new_preset_4af160): Zahl der belegten Plätze 36..56.
    auto promote = units::load_promote(fs);
    REQUIRE(promote.ok());
    const units::LoadoutCatalog loadout = units::loadout_catalog(units::type_table());
    const units::PresetContext pctx{*attr, *promote, loadout, catalog(), {}};
    MsvcRand rng(1);
    const std::tm now{};
    auto preset = units::new_platoon_from_preset(0, pctx, rng, now);
    REQUIRE(preset.ok());
    CHECK_EQ(std::string(preset->current_level), std::string("C1M1A"));
    const units::PlatoonSoldiers preset_soldiers = units::soldiers_from_platoon(*preset, catalog());
    int preset_team = 0;
    for (int s = kStrikeTeamFirstSlot; s < kStrikeTeamFirstSlot + kStrikeTeamSlots; ++s)
        preset_team += preset_soldiers[static_cast<size_t>(s)] ? 1 : 0;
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
        auto p = units::new_platoon_from_preset(w, pctx, r2, now);
        REQUIRE(p.ok());
        CHECK_EQ(units::preset_leader_slot(units::soldiers_from_platoon(*p, catalog())), kLieutenantSlot);
    }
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
        Diagnostics diag;
        Mission m = load_mission(fs, level, &diag);
        REQUIRE(m.files.has_value());
        REQUIRE(m.net.has_value());
        REQUIRE(m.field.has_value());
        MsvcRand rng(1);
        Diagnostics sd;
        SpawnContext ctx{catalog(), *attr};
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
        // Erwartung je Typ aus den Quellen: P-Zeilen, Kartenobjekte der sieben Klassen, Typ-9-Knoten mit 0x1000000,
        // Strike-Team (wirksamer Typ).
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
        int sum = 0;
        for (const auto& [type, n] : expect) {
            CHECK_EQ(name + " Typ " + std::to_string(type) + ": " +
                         std::to_string(count_type(list, static_cast<units::TypeId>(type))),
                     name + " Typ " + std::to_string(type) + ": " + std::to_string(n));
            sum += n;
        }
        CHECK_EQ(static_cast<int>(list.size()), sum);
        CHECK_EQ(r.total(), sum);
        // Bauwerke der Platzierung stehen auf der Höhe der Zeile (Schneehügel von C2M1, Brüstungen auf Objekten).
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
        ++levels;
        total += static_cast<int>(list.size());
    }
    CHECK_EQ(levels, 25);
    CHECK(total > 977);  // mehr als alle P-Zeilen der Installation (ki-missionen.md 2.3)
}

// ---- Seit w7-einsatzstart ------------------------------------------------------------------------------------

TEST("mission: Bug-Daten der Platzierung an die angelegten Bugs (apply_placement_bug_data)") {
    const units::AttrTable attr = small_attr();
    MissionFiles files;
    files.mission = "C9M9";
    Placement pl;
    PlacementUnit bug;
    bug.type_name = "ST_UNIT_TYPE_BUG_WARRIOR";
    bug.type = 15;
    bug.owner_mask = 2;
    bug.position = {10.0f, 20.0f, 0.0f};
    PlacementUnit unknown = bug;  // Typ unbekannt: wird nicht angelegt, der Index zählt trotzdem
    unknown.type = -1;
    PlacementUnit trooper = bug;
    trooper.type_name = "ST_UNIT_TYPE_TERRAN_MI_0";
    trooper.type = 122;
    trooper.owner_mask = 1;
    PlacementUnit bug2 = bug;
    bug2.position = {40.0f, 20.0f, 0.0f};
    pl.units = {bug, unknown, trooper, bug2};
    files.placement = pl;
    BugData d0;
    d0.state = 2;
    d0.groups = {7};
    BugData d3;
    d3.level_54 = 4;
    files.unit_bug_data = {d0, std::nullopt, std::nullopt, d3};
    SpawnContext ctx{catalog(), attr};
    ctx.files = &files;
    Diagnostics diag;
    ctx.diag = &diag;
    units::UnitList list;
    SpawnReport report;
    CHECK_EQ(spawn_placement(list, ctx, &report), 3);
    // Index der Platzierung zu Einheit: 0, 2, 3 (Index 1 übergangen).
    REQUIRE(report.placement_units.size() == 3u);
    CHECK_EQ(report.placement_units[0].first, 0u);
    CHECK_EQ(report.placement_units[1].first, 2u);
    CHECK_EQ(report.placement_units[2].first, 3u);
    std::vector<std::pair<units::UnitId, BugData>> got;
    const int n = apply_placement_bug_data(list, files, report,
                                           [&](units::Unit& u, const BugData& d) { got.emplace_back(u.id, d); });
    CHECK_EQ(n, 2);
    REQUIRE(got.size() == 2u);
    CHECK_EQ(got[0].first, report.placement_units[0].second);
    CHECK_EQ(*got[0].second.state, 2);
    CHECK_EQ(got[0].second.groups.at(0), 7);
    CHECK_EQ(got[1].first, report.placement_units[2].second);
    CHECK_EQ(*got[1].second.level_54, 4);
    CHECK_NEAR(list.find(got[1].first)->position.x, 40.0, 1e-6);
    // Ohne Rückruf nichts.
    CHECK_EQ(apply_placement_bug_data(list, files, report, {}), 0);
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
