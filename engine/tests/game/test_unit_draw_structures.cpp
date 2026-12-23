// Tests für die Strukturen in game/units/unit_draw.h (Paket w7-strukturen): Tabellen gegen die Exe, Klappziel, Käfig,
// Wanzenloch, Licht der Welt je Level, Typen ohne eigenes Modell.
#include "game/units/unit_anim_table.h"
#include "game/units/unit_draw.h"

#include "assets/anim_keys.h"
#include "assets/materials.h"
#include "assets/pdo.h"
#include "core/binary.h"
#include "core/debug_commands.h"
#include "core/files.h"
#include "exe_image.h"
#include "game/anim/animation.h"
#include "game/units/attr_table.h"
#include "game/units/model_names.h"
#include "game/units/soldier.h"
#include "game/units/type_catalog.h"
#include "game_data/platoon_file.h"
#include "gfx/model_library.h"
#include "mission/bughole_file.h"
#include "mission/level_table.h"
#include "mission/mission_files.h"
#include "render/scene_sink.h"
#include "render/scene_state.h"
#include "test.h"
#include "world/camera.h"
#include "world/frustum.h"
#include "world/terrain_file.h"
#include "world/units.h"

#include <bit>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <map>
#include <set>
#include <string>
#include <vector>
#include "unit_draw_test_support.h"

using namespace restta;
using namespace restta::game::units;
using namespace restta::game::units::draw_test;

namespace {

constexpr bool kTurns = true;  // die Animation dreht den Knoten
constexpr bool kStill = false;

// Ein Modell export/pows/<name>.pdo mit einem Dreieck an einem Knoten, dessen Spur in den Animationen mit Schlüssel um
// z dreht (Pools aus test_pools: 0 auf 90 Grad über kAnimLength). keyed: je Animation, ob sie dreht.
void write_model(files::FileSystem& fs, const std::string& name, const std::vector<std::string>& anims,
                 const std::vector<bool>& keyed) {
    const std::vector<NodeSpec> nodes = {
        {"Scene Root", -1, 0, {}, false, false},
        {"Body", 0, 0, {}, true, true},
    };
    REQUIRE(fs.write_all("export/pows/" + name + ".pdo", build_pdo(name.c_str(), anims, nodes, keyed)));
}

// Typen ohne eigenes Modell: Klasse wie im Katalog, Kartenobjekte aus 0x58d190/0x58d4e8.
void check_structures_without_model(const test::ExeImage& exe) {
    for (const StructureWithoutModel& w : structures_without_model()) {
        CHECK_EQ(type_table()[static_cast<size_t>(w.type)].class_id, w.class_id);
        if (w.reason != NoModelReason::MapObject) continue;
        CHECK_EQ(exe.cstring(exe.u32(kMapObjectNames + 4 * static_cast<uint32_t>(w.type))), std::string(w.map_object));
        CHECK_EQ(exe.cstring(exe.u32(kMapObjectDamagedNames + 4 * static_cast<uint32_t>(w.type))),
                 std::string(w.map_object_damaged));
    }
}

// Licht der Level: Name +0x04 und +0x28..+0x30 je Eintrag der Leveltabelle, gleiche Reihenfolge.
void check_level_lights(const test::ExeImage& exe) {
    for (size_t i = 0; i < level_lights().size(); ++i) {
        const uint32_t e = kLevelTableAddress + static_cast<uint32_t>(i) * kLevelEntryBytes;
        const LevelLight& l = level_lights()[i];
        CHECK_EQ(exe.cstring(exe.u32(e + 4)), std::string(l.level));
        CHECK_EQ(exe.f32(e + kLevelLightOffset), l.offset.x);
        CHECK_EQ(exe.f32(e + kLevelLightOffset + 4), l.offset.y);
        CHECK_EQ(exe.f32(e + kLevelLightOffset + 8), l.offset.z);
        CHECK(mission::level_table()[i].name == l.level);
    }
}

}  // namespace

TEST("game: unit_draw Strukturtabellen gleich der Exe (Modelle, Spuren, Kartenobjekte, Licht der Level)") {
    // Ohne Daten: Aufbau.
    CHECK(structure_model(kTypePopRed) != nullptr);
    CHECK(structure_model(26) == nullptr);
    CHECK(structure_without_model(kTypeGeothermal) != nullptr);
    CHECK_EQ(level_lights().size(), size_t(25));
    for (const StructureModel& s : structure_models()) CHECK(!s.models.empty());
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const test::ExeImage exe(dir);
    if (!exe.is_nvidia()) SKIP("StarshipTroopers.exe fehlt oder ist nicht der Nvidia-Stand");
    // Jede Zeichenkette an ihrer Adresse, und der Befehl im Klassencode übergibt genau diese Adresse.
    int refs = 0;
    auto check_ref = [&](const ModelRef& r) {
        if (r.path.empty()) return;
        ++refs;
        CHECK_EQ(exe.cstring(r.address), std::string(r.path));
        const auto op = exe.bytes(r.site, 1);
        CHECK(!op.empty() && (op[0] == 0x68 || op[0] == 0xbe));
        CHECK_EQ(exe.u32(r.site + 1), r.address);
    };
    for (const StructureModel& s : structure_models()) {
        CHECK_EQ(type_table()[static_cast<size_t>(s.type)].class_id, s.class_id);
        for (const ModelRef& r : s.models) check_ref(r);
        for (const ModelRef& r : s.parts) check_ref(r);
        check_ref(s.damaged);
    }
    for (const BugholeModel& b : bughole_models()) check_ref(b.model);
    check_ref(kBugCageModel);
    for (const TypeId t : std::initializer_list<TypeId>{129, 130, 131}) {
        check_ref(figure_model(t));
        CHECK_EQ(type_table()[static_cast<size_t>(t)].class_id, t == 129 ? 0xe7 : t == 130 ? 0xe6 : 0xe8);
    }
    for (const TypeId t : std::initializer_list<TypeId>{100, 0x78, 0x79, 0x7a, 0x7b, 0x7c}) check_ref(wounded_model(t));
    CHECK(refs >= 40);
    // Typen ohne eigenes Modell: Klasse wie im Katalog, Kartenobjekte aus 0x58d190/0x58d4e8.
    check_structures_without_model(exe);
    // Spurnamen.
    for (const TraceNames& t :
         {pop_target_traces(), bughole_traces(), open_close_traces(), cage_traces(), wound_traces()})
        for (size_t i = 0; i < t.names.size(); ++i)
            CHECK_EQ(exe.cstring(exe.u32(t.address + static_cast<uint32_t>(4 * i))), std::string(t.names[i]));
    // Konstanten: Maßstab der Königin, Felsen, Lagen der Geschütze, Angleichung.
    CHECK_EQ(exe.f32(0x55c514), bughole_model(BugholeShape::Queen).scale);
    CHECK_EQ(exe.f32(0x55c5f0), structure_model(51)->scale);
    CHECK_EQ(exe.f32(0x55c748), structure_model(198)->lift);
    CHECK_EQ(exe.f32(0x55c398), structure_model(199)->lift);
    CHECK_EQ(exe.f32(0x55c51c), 120.0f);
    CHECK_NEAR(exe.f32(0x55ca18), 0.627451f, 1e-6);
    CHECK_EQ(exe.f32(0x55c314), 255.0f);
    // Licht der Level: Name +0x04 und +0x28..+0x30 je Eintrag der Leveltabelle, gleiche Reihenfolge.
    check_level_lights(exe);
}

TEST("game: unit_draw Klappziel auf und ab zeichnet verschieden, zerstört die Fassung damaged") {
    Scene sc("unit_draw_klappziel");
    write_model(sc.fs, "mitargred", {"up", "down"}, {kTurns, kStill});
    write_model(sc.fs, "mitargreddamaged", {"up", "Down"}, {kStill, kStill});
    UnitList units;
    const UnitId id = units.add(structure_unit(kTypePopRed, {0, 0, 0}));
    UnitDrawer drawer(sc.lib, type_table());
    Diagnostics diag;
    drawer.prepare(units, &diag);
    CHECK(diag.empty());
    REQUIRE(drawer.info(id) && drawer.info(id)->loaded);
    CHECK_EQ(drawer.info(id)->model, std::string("Export/Pows/mitargred.pow"));
    CHECK(drawer.info(id)->rule == StructureAnims::PopTarget);
    const world::CameraView view = make_view({0, -20, 10}, {0, 0, 0});
    uint64_t tick = 1;
    // Abgeklappt (Special wie WeaponSystem::set_raised): "down" ohne Drehung.
    units.find(id)->set_anim(UnitAnim::Special, tick);
    for (int i = 0; i < 40; ++i) drawer.tick(units, tick_time(static_cast<uint32_t>(tick)), tick), ++tick;
    CHECK_EQ(drawer.info(id)->animation, std::string("down"));
    const render::RecordingSceneSink down = draw_once(drawer, units, view, tick);
    REQUIRE(down.polygons.size() == 1);
    CHECK(near3(corner1(view, down), transform_point(unit_model_to_world({0, 0, 0}, 0.0f), {1, 0, 0})));
    // Aufgeklappt (Idle nach dem Anlegen): "up" dreht um 90 Grad und hält am Ende.
    units.find(id)->set_anim(UnitAnim::Idle, tick);
    for (int i = 0; i < 40; ++i) drawer.tick(units, tick_time(static_cast<uint32_t>(tick)), tick), ++tick;
    CHECK_EQ(drawer.info(id)->animation, std::string("up"));
    CHECK_EQ(drawer.info(id)->time, static_cast<float>(kAnimLength));
    const render::RecordingSceneSink up = draw_once(drawer, units, view, tick);
    REQUIRE(up.polygons.size() == 1);
    CHECK(near3(corner1(view, up), transform_point(unit_model_to_world({0, 0, 0}, 0.0f), {0, 1, 0})));
    CHECK(!near3(corner1(view, up), corner1(view, down)));
    // Zerstört: andere Fassung mit "Down" auf Bild 0.
    Unit& u = *units.find(id);
    u.flags |= UnitDead;
    u.set_anim(UnitAnim::Die, tick);
    drawer.prepare(units, &diag);
    drawer.tick(units, tick_time(static_cast<uint32_t>(tick)), tick);
    const std::optional<UnitDrawInfo> info = drawer.info(id);
    CHECK(info->damaged);
    CHECK_EQ(info->model, std::string("Export/Pows/mitargreddamaged.pow"));
    CHECK_EQ(info->animation, std::string("Down"));
    CHECK_EQ(info->time, 0.0f);
}

TEST("game: unit_draw Käfig öffnet mit Special und schließt mit Idle") {
    Scene sc("unit_draw_kaefig");
    write_model(sc.fs, "c1m1_bugcage", {"open", "close"}, {kTurns, kTurns});
    UnitList units;
    Unit cage;
    cage.kind = UnitKind::Object;
    cage.model = std::string(kBugCageModel.path);
    cage.place({0, 0, 0}, 0.0f);
    const UnitId id = units.add(cage);
    UnitDrawer drawer(sc.lib, type_table());
    drawer.prepare(units);
    uint64_t tick = 1;
    drawer.tick(units, tick_time(1), tick++);
    CHECK(drawer.info(id)->rule == StructureAnims::Cage);
    CHECK_EQ(drawer.info(id)->animation, std::string("open"));
    CHECK_EQ(drawer.info(id)->time, 0.0f);  // zu: Bild 0, Tempo 0
    const world::CameraView view = make_view({0, -20, 10}, {0, 0, 0});
    const render::RecordingSceneSink closed = draw_once(drawer, units, view, tick);
    units.find(id)->set_anim(UnitAnim::Special, tick);  // cage_open
    for (int i = 0; i < 40; ++i) drawer.tick(units, tick_time(static_cast<uint32_t>(tick)), tick), ++tick;
    CHECK_EQ(drawer.info(id)->animation, std::string("open"));
    CHECK_EQ(drawer.info(id)->time, static_cast<float>(kAnimLength));
    const render::RecordingSceneSink open = draw_once(drawer, units, view, tick);
    REQUIRE(closed.polygons.size() == 1);
    REQUIRE(open.polygons.size() == 1);
    CHECK(!near3(corner1(view, closed), corner1(view, open)));
    units.find(id)->set_anim(UnitAnim::Idle, tick);  // cage_close
    drawer.tick(units, tick_time(static_cast<uint32_t>(tick)), tick);
    CHECK_EQ(drawer.info(id)->animation, std::string("close"));
}

TEST("game: unit_draw Wanzenloch nach Zustand, ohne Einhänger ohne eigenes Modell") {
    Scene sc("unit_draw_loch");
    write_model(sc.fs, "dynamicbughole", {"bugholeopen", "close"}, {kTurns, kStill});
    UnitList units;
    const UnitId id = units.add(structure_unit(kBugholeType, {0, 0, 0}));
    UnitDrawer drawer(sc.lib, type_table());
    drawer.prepare(units);
    const world::CameraView view = make_view({0, -20, 10}, {0, 0, 0});
    UnitDrawStats st;
    st = draw_stats(drawer, units, view, 1);
    CHECK_EQ(st.no_model, 0u);
    CHECK_EQ(st.no_own_model, 1u);
    REQUIRE(drawer.types_without_own_model().size() == 1);
    CHECK(drawer.types_without_own_model()[0].reason == NoModelReason::BugholeState);
    // Einhänger: zuerst zu (dynamisches Loch vor dem Ausbruch: kein Modell), dann Ausbruch.
    BugholeDraw state{BugholeShape::Dynamic, BugholePhase::None};
    drawer.set_bughole_state([&state](const Unit&) { return std::optional<BugholeDraw>(state); });
    drawer.prepare(units);
    CHECK(!drawer.info(id)->loaded);
    state.phase = BugholePhase::Erupting;
    drawer.prepare(units);
    uint64_t tick = 1;
    drawer.tick(units, tick_time(1), tick++);
    std::optional<UnitDrawInfo> info = drawer.info(id);
    CHECK(info->loaded);
    CHECK_EQ(info->model, std::string("Export/Pows/dynamicbughole.pow"));
    CHECK_EQ(info->animation, std::string("bugholeopen"));
    CHECK_NEAR(info->speed, 0.3f, 1e-6);
    // Nach dem Ausbruch Zustand offen: das Bild bleibt (kein Neustart mit "close").
    for (int i = 0; i < 120; ++i) drawer.tick(units, tick_time(static_cast<uint32_t>(tick)), tick), ++tick;
    state.phase = BugholePhase::Open;
    drawer.tick(units, tick_time(static_cast<uint32_t>(tick)), tick), ++tick;
    CHECK_EQ(drawer.info(id)->animation, std::string("bugholeopen"));
    CHECK_EQ(drawer.info(id)->time, static_cast<float>(kAnimLength));
    st = draw_stats(drawer, units, view, tick);
    CHECK_EQ(st.drawn, 1u);
    CHECK_EQ(st.no_own_model, 0u);
}

TEST("game: unit_draw Licht der Welt je Level gleich der Exe (+0x34, +0x40, +0x4c)") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const test::ExeImage exe(dir);
    if (!exe.is_nvidia()) SKIP("StarshipTroopers.exe fehlt oder ist nicht der Nvidia-Stand");
    REQUIRE(level_scene_lights().size() == 25u);
    for (size_t i = 0; i < level_scene_lights().size(); ++i) {
        const LevelSceneLight& l = level_scene_lights()[i];
        const uint32_t e = kLevelTableAddress + static_cast<uint32_t>(i) * kLevelEntryBytes;
        CHECK_EQ(exe.cstring(exe.u32(e + 4)), std::string(l.level));
        CHECK_EQ(l.level, level_lights()[i].level);
        const std::pair<vec3, uint32_t> fields[] = {{l.object_colour, kLevelObjectColourOffset},
                                                    {l.sun_colour, kLevelSunColourOffset},
                                                    {l.sun_position, kLevelSunPositionOffset}};
        for (const auto& [v, off] : fields) {
            CHECK_NEAR(v.x, exe.f32(e + off), 1e-2);
            CHECK_NEAR(v.y, exe.f32(e + off + 4), 1e-2);
            CHECK_NEAR(v.z, exe.f32(e + off + 8), 1e-2);
        }
    }
    CHECK(level_scene_light("endgame") != nullptr);
    CHECK(level_scene_light("C9M9") == nullptr);
}

TEST("game: unit_draw Typen ohne eigenes Modell zählen getrennt, Debug nennt Typ, Grund und Licht") {
    debug::Registry reg;  // vor den angemeldeten Objekten: sie melden sich beim Zerstören ab
    Scene sc("unit_draw_ohne");
    UnitList units;
    units.add(structure_unit(kTypeGeothermal, {0, 0, 0}));
    units.add(structure_unit(kTypePopRed, {2, 0, 0}));  // Modelldatei fehlt im Temp-Ordner: fehlt wirklich
    units.add(make_unit(UnitKind::Soldier, kTypeMi0, {-2, 0, 0}, "Reid"));
    UnitDrawer drawer(sc.lib, type_table());
    drawer.register_debug(reg);
    Diagnostics diag;
    drawer.prepare(units, &diag);
    drawer.tick(units, tick_time(1), 1);
    const world::CameraView view = make_view({0, -20, 10}, {0, 0, 0});
    UnitDrawStats st;
    st = draw_stats(drawer, units, view, 1);
    CHECK_EQ(st.drawn, 1u);
    CHECK_EQ(st.no_own_model, 1u);
    CHECK_EQ(st.no_model, 1u);
    REQUIRE(drawer.missing_types().size() == 1);
    CHECK_EQ(drawer.missing_types()[0].type, kTypePopRed);
    debug::Output out;
    (*reg.find("unitdraw"))(debug::Args{}, out);
    std::string all;
    for (const std::string& l : out.lines()) all += l + "\n";
    CHECK(debug::contains_nocase(all, "ohne_modell: 1\n"));
    CHECK(debug::contains_nocase(all, "ohne_eigenes_modell: 1\n"));
    CHECK(debug::contains_nocase(all, "ohne_modell_typ 44 ST_UNIT_TYPE_PE_POPTARGET_RED: 1"));
    CHECK(debug::contains_nocase(
        all,
        "ohne_eigenes_modell_typ 71 ST_UNIT_TYPE_PE_GEOTHERMAL_GENERATOR: 1 grund=kartenobjekt GeoThermalGenerator"));
    CHECK(debug::contains_nocase(all, "licht: fest grund=255,255,255 lichter=0"));
    CHECK(debug::contains_nocase(all, "regel=klappziel"));
    MapLight light;
    light.ground = [](vec3, float) { return std::optional<uint32_t>(0xff6d6f65u); };
    light.offset = {-28.0f, -34.0f, -129.0f};
    drawer.set_map_light(light);
    debug::Output out2;
    (*reg.find("unitdraw"))(debug::Args{}, out2);
    all.clear();
    for (const std::string& l : out2.lines()) all += l + "\n";
    CHECK(debug::contains_nocase(all, "licht: karte versatz=-28,-34,-129 lichter=0"));
}
