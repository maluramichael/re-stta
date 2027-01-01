// Einheiten des Einsatzes anlegen (mission/units.h; Paket w6-einsatzeinheiten): Typbereiche, Platzierung,
// Kartenobjekte, Wanzenlöcher an Knoten, Strike-Team, Absetzen in Formation, Quelle der Kameragruppen, Debug-Befehle
// und Bug-Daten der Platzierung; mit RESTTA_DATA in test_units_data.cpp.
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

units::Soldier soldier(const char* name, units::TypeId base, int slot) {
    units::Soldier s;
    s.name = name;
    s.base = base;
    s.slot = slot;
    s.stats[static_cast<size_t>(units::SoldierStat::Hp)] = 90.0f;
    s.equipment[units::kWeapon0] = 190;
    return s;
}

constexpr bool kUnquoted = false;  // Wort ohne Anführungszeichen (debug::Args::push)

// Platzierung: zwei Bugs, einer mit Datendatei (Label, schläft, unsichtbar, HPScale).
MissionFiles two_bugs_with_data_file() {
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
    return files;
}

// Kartenobjekte: zwei rote, ein blaues Klappziel, ein Haus.
std::vector<MapFeature> four_features() {
    return {{"Target Red", "TR1", {5, 5, 0}, 0},
            {"Building", "H", {6, 6, 0}, 1},
            {"Target Blue", "TB1", {7, 5, 0}, 2},
            {"Target Red", "TR2", {9, 5, 0}, 3}};
}

// Wegnetz: ein Typ-9-Knoten mit Schalter 0x1000000, einer ohne, ein normaler Knoten.
nav::NavMesh typ9_net() {
    const char* net_text =
        "N 1 17367040 (100,100,0) 3\r\n\tA 1 1_1\r\n"
        "N 2 589824 (120,100,0) 3\r\n\tA 2 2_1\r\n"
        "N 3 65536 (140,100,0) 3\r\n";
    auto nf = nav::parse_nav_file(net_text);
    REQUIRE(nf.ok());
    auto net = nav::NavMesh::build(*nf);
    REQUIRE(net.ok());
    return net.take();
}

// Zug: Platz 36 (Leutnant), 40 (weiblich), Platz 10 außerhalb des Strike-Teams.
units::PlatoonSoldiers three_soldiers() {
    units::PlatoonSoldiers platoon{};
    platoon[36] = soldier("Rico", 122, 36);
    platoon[40] = soldier("Dizzy", 123, 40);
    platoon[10] = soldier("Reserve", 122, 10);
    return platoon;
}

void check_spawn_counts(const SpawnReport& r, const units::UnitList& list, const Diagnostics& diag) {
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
}

// Reihenfolge wie fn_4edb00: Platzierung, Kartenobjekte (Regelreihenfolge: rot vor blau), Knoten, Zug.
void check_placed_bugs(const units::UnitList& list) {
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
}

void check_features_and_hole(const units::UnitList& list) {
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
}

void check_spawned_team(const units::UnitList& list, const SpawnReport& r) {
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
}

// Logzeilen: je Soldat wie 0x5854a0, dann Zählung je Typ und Summe.
void check_spawn_log(const std::vector<std::string>& log) {
    REQUIRE(!log.empty());
    CHECK_EQ(log[0], std::string("MISSCONT: Creating Unit [36]: [Rico],[36]"));
    CHECK_EQ(log[1], std::string("MISSCONT: Creating Unit [40]: [Dizzy],[40]"));
    bool summary = false;
    for (const std::string& l : log) summary |= l.find("MISSCONT: 8 units created") == 0;
    CHECK(summary);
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
    const MissionFiles files = two_bugs_with_data_file();
    const std::vector<MapFeature> features = four_features();
    const nav::NavMesh net = typ9_net();
    const units::PlatoonSoldiers platoon = three_soldiers();

    std::vector<std::string> log;
    Diagnostics diag;
    SpawnContext ctx{catalog(), attr};
    ctx.platoon = platoon;
    ctx.nav = &net;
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
    check_spawn_counts(r, list, diag);
    check_placed_bugs(list);
    check_features_and_hole(list);
    check_spawned_team(list, r);
    check_spawn_log(log);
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

TEST("mission: the keys 1 to 6 select the squads the strike team starts with (progs_assign_units_48f270)") {
    const units::AttrTable attr = small_attr();
    units::PlatoonSoldiers platoon{};
    for (const int slot : {36, 41, 42, 53, 54, 56})
        platoon[static_cast<size_t>(slot)] = soldier("A", 122, slot);
    SpawnContext ctx{catalog(), attr};
    ctx.platoon = platoon;
    ctx.log = [](std::string_view) {};
    units::UnitList list;
    REQUIRE(spawn_strike_team(list, ctx) == 6);
    std::vector<uint32_t> squads;
    list.for_each([&](const units::Unit& u) { squads.push_back(u.squads); });
    CHECK((squads == std::vector<uint32_t>{1u << 1, 1u << 1, 1u << 2, 1u << 3, 1u << 1 | 1u << 4, 1u << 3 | 1u << 6}));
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

namespace {

// Strike-Team (Johnny) und Klappziel "Reid", abgesetzt bei (100, 100).
struct DebugScene {
    units::AttrTable attr = small_attr();
    units::UnitList list;
    SpawnReport report;
};

void spawn_debug_scene(DebugScene& s) {
    units::PlatoonSoldiers platoon{};
    platoon[36] = soldier("Johnny", 122, 36);
    SpawnContext ctx{catalog(), s.attr};
    ctx.platoon = platoon;
    ctx.log = [](std::string_view) {};
    spawn_strike_team(s.list, ctx, &s.report);
    SpawnRequest req;
    req.type = kTypeTargetRed;
    req.position = {120.0f, 100.0f, 0.0f};
    req.label = "Reid";
    spawn_unit(s.list, req, ctx);
    land_strike_team(s.list, {100.0f, 100.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, nullptr, {});
}

void check_units_command(const debug::Registry& reg, debug::Output& out) {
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
}

void check_unit_command(const debug::Registry& reg, debug::Output& out) {
    out.clear();
    debug::Args reid;
    reid.push("reid", kUnquoted);
    CHECK((*reg.find("unit"))(reid, out).kind() == debug::Outcome::Kind::Done);
    bool has_type = false, has_label = false;
    for (const std::string& l : out.lines()) {
        has_type |= l == "typ: PE_POPTARGET_RED (44)";
        has_label |= l == "label: Reid";
    }
    CHECK(has_type);
    CHECK(has_label);
    debug::Args missing;
    missing.push("Gibtsnicht", kUnquoted);
    CHECK((*reg.find("unit"))(missing, out).kind() == debug::Outcome::Kind::Failed);
}

// Hinter der Kamera.
void check_behind_camera(const world::CameraView& view, const input::CameraPose& pose) {
    std::string error;
    units::UnitList behind;
    units::Unit far_unit;
    far_unit.label = "Hinten";
    far_unit.place(pose.eye + (pose.eye - pose.target) * 2.0f, 0.0f);
    behind.add(far_unit);
    UnitDebug dbg2(behind, catalog());
    dbg2.set_view_source([&view]() -> std::optional<world::CameraView> { return view; });
    CHECK(!dbg2.resolve("Hinten", error).has_value());
    CHECK(error.find("hinter der Kamera") != std::string::npos);
}

}  // namespace

TEST("mission: Debug-Befehle units und unit, Klickziel unit:") {
    debug::Registry reg;  // vor den angemeldeten Objekten: sie melden sich beim Zerstören ab
    DebugScene s;
    spawn_debug_scene(s);

    UnitDebug dbg(s.list, catalog());
    dbg.set_names(s.report.names);
    dbg.register_debug(reg);
    REQUIRE(reg.find("units") != nullptr);
    REQUIRE(reg.find("unit") != nullptr);

    debug::Output out;
    check_units_command(reg, out);
    check_unit_command(reg, out);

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
    check_behind_camera(view, pose);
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
