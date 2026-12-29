// Tests für game/units/unit_draw.h (Paket w6-einheit): UnitDrawer über render::RecordingSceneSink mit erfundenen
// Modellen im Temp-Ordner, Auswahl, Waffen, Debug-Befehl, Licht der Karte und der Welt.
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
namespace anim = restta::game::anim;

namespace {

int marker_polygons(const render::RecordingSceneSink& s) {
    int n = 0;
    for (const auto& p : s.polygons)
        if (!p.vertices.empty() && p.vertices[0].colour == kSelectionColour) ++n;
    return n;
}

// Dead: gleich auf der Länge, auch im Zwischenbild des ersten Ticks (tick: der nächste Tick).
void check_dead_starts_at_end(UnitDrawer& drawer, UnitList& units, const world::CameraView& view, uint64_t tick) {
    Unit dead = make_unit(UnitKind::Bug, kTypeWarrior, {3, 0, 0}, "Tot");
    dead.set_anim(UnitAnim::Dead, 7);
    const UnitId dead_id = units.add(dead);
    drawer.prepare(units);
    drawer.tick(units, tick_time(7), tick);
    const std::optional<UnitDrawInfo> info = drawer.info(dead_id);
    CHECK_EQ(info->animation, std::string("death1"));
    CHECK_EQ(info->time, static_cast<float>(kAnimLength));
    render::RecordingSceneSink sink2;
    drawer.draw(units, sink2, view, DrawTime{tick, 0.0f, 2, 0.0});
    bool found = false;
    for (const auto& p : sink2.polygons) {
        const vec3 c0 = world_of(view, p);
        if (!near3(c0, {3, 0, 0})) continue;
        found = true;
        CHECK(near3(transform_point(inverse(view.world_to_view), p.vertices[1].pos), {2, 0, 0}));
    }
    CHECK(found);
}

// Debug-Ausgabe mit der Welt von C1M6: Farbe der Welt und Sonne.
void check_world_light_debug(debug::Registry& reg, UnitDrawer& drawer, const UnitList& units, MapLight light) {
    light.scene = level_scene_light("C1M6");
    drawer.set_map_light(light);
    drawer.prepare(units);
    debug::Output out;
    (*reg.find("unitdraw"))(debug::Args{}, out);
    std::string all;
    for (const std::string& l : out.lines()) all += l + "\n";
    CHECK(debug::contains_nocase(all, "objekte=164,171,160 sonne=180,180,100 richtung=0.70,-0.60,0.40"));
    CHECK(debug::contains_nocase(all, "farbe=164,171,160(welt)"));
}

// Everything a sink got, as text.
std::string polygon_dump(const render::RecordingSceneSink& s) {
    std::string out;
    for (const auto& p : s.polygons) {
        out += std::to_string(static_cast<int>(p.kind)) + " " + std::to_string(p.texture) + " " +
               std::to_string(p.clip_mask);
        for (const render::PolyVertex& v : p.vertices) {
            char line[128];
            std::snprintf(line, sizeof line, " %a %a %a %08x %a %a", v.pos.x, v.pos.y, v.pos.z, v.colour, v.u, v.v);
            out += line;
        }
        out += "\n";
    }
    return out;
}

}  // namespace

// Zeichnen

TEST("game: unit_draw Lage, Richtung und Detailstufe") {
    // 0x420980: Drehung um yaw + pi/2, das Modell blickt in seinem Raum nach -y.
    CHECK(near3(transform_point(unit_model_to_world({0, 0, 0}, 0.0f), {0, -1, 0}), {1, 0, 0}));
    CHECK(near3(transform_point(unit_model_to_world({5, 6, 7}, 1.5707963f), {0, -1, 0}), {5, 7, 7}));
    CHECK_EQ(unit_lod_level(1e9f, 1), 0u);
    CHECK_EQ(unit_lod_level(799.0f, 8), 0u);
    CHECK_EQ(unit_lod_level(800.0f, 8), 1u);
    CHECK_EQ(unit_lod_level(3600.0f, 8), 2u);
    CHECK_EQ(unit_lod_level(1e9f, 8), 6u);
    CHECK_EQ(unit_lod_level(1e9f, 3), 2u);
}

TEST("game: unit_draw zeichnet sichtbare Einheiten, verbirgt und verwirft, lädt Modelle einmal") {
    Scene sc("unit_draw_basis");
    UnitList units;
    const UnitId soldier = units.add(make_unit(UnitKind::Soldier, kTypeMi0, {0, 0, 0}, "Soldat"));
    Unit hidden = make_unit(UnitKind::Soldier, kTypeMi0, {2, 0, 0}, "Versteckt");
    hidden.flags |= UnitHidden;
    units.add(hidden);
    units.add(make_unit(UnitKind::Soldier, kTypeMi0, {0, -60, 0}, "Hinten"));  // hinter der Kamera
    const UnitId bug = units.add(make_unit(UnitKind::Bug, kTypeWarrior, {-3, 2, 0}, "Bug"));

    UnitDrawer drawer(sc.lib, type_table());
    Diagnostics diag;
    drawer.prepare(units, &diag);
    CHECK(diag.empty());
    CHECK_EQ(drawer.model_loads(), 1u);
    CHECK_EQ(sc.lib.size(), size_t(1));
    CHECK_EQ(drawer.players(), size_t(4));
    drawer.tick(units, tick_time(1), 1);

    const world::CameraView view = make_view({0, -20, 10}, {0, 0, 0});
    render::RecordingSceneSink sink;
    UnitDrawStats st;
    drawer.draw(units, sink, view, DrawTime{1, 1.0f, 1, 0.0});
    st = drawer.last_stats();
    CHECK_EQ(st.units, 4u);
    CHECK_EQ(st.drawn, 2u);
    CHECK_EQ(st.hidden, 1u);
    CHECK_EQ(st.culled, 1u);
    CHECK_EQ(st.no_model, 0u);
    CHECK_EQ(st.polygons, 2u);  // je Einheit ein Dreieck
    CHECK_EQ(sink.polygons.size(), size_t(2));
    CHECK(sink.views.empty());
    CHECK_EQ(sink.flushes, 0);
    CHECK(drawer.info(soldier)->drawn);
    CHECK_EQ(drawer.info(soldier)->animation, std::string("H1_idle_lkaround"));
    CHECK(drawer.info(bug)->anim_class == AnimClass::Bug);
    CHECK_EQ(drawer.info(bug)->animation, std::string("stationary"));

    // Zweites prepare lädt nichts neu.
    drawer.prepare(units);
    CHECK_EQ(drawer.model_loads(), 1u);
    CHECK_EQ(sc.lib.size(), size_t(1));

    // Entfernte Einheit gibt ihren Spieler frei (Abgleich in prepare), forget ebenso.
    units.remove(bug);
    drawer.prepare(units);
    CHECK(!drawer.info(bug));
    CHECK_EQ(drawer.players(), size_t(3));
    drawer.forget(soldier);
    CHECK(!drawer.info(soldier));
    CHECK_EQ(drawer.players(), size_t(2));
}

TEST("game: unit_draw fehlendes Modell wird einmal versucht, nicht gezeichnet") {
    Scene sc("unit_draw_fehlt");
    UnitList units;
    Unit u = make_unit(UnitKind::Soldier, kTypeMi0, {0, 0, 0}, "Fehlt");
    u.model = "Export/Pows/gibtsnicht.pow";
    const UnitId id = units.add(u);
    UnitDrawer drawer(sc.lib, type_table());
    Diagnostics diag;
    drawer.prepare(units, &diag);
    drawer.prepare(units, &diag);
    drawer.prepare(units, &diag);
    CHECK_EQ(drawer.model_loads(), 1u);
    int model_diags = 0;
    for (const Diagnostic& d : diag) model_diags += d.code == "unitdraw.model" ? 1 : 0;
    CHECK_EQ(model_diags, 1);
    CHECK(!drawer.info(id)->loaded);
    drawer.tick(units, tick_time(1), 1);
    const world::CameraView view = make_view({0, -20, 10}, {0, 0, 0});
    render::RecordingSceneSink sink;
    UnitDrawStats st;
    drawer.draw(units, sink, view, DrawTime{1, 1.0f, 1, 0.0});
    st = drawer.last_stats();
    CHECK_EQ(st.no_model, 1u);
    CHECK(sink.polygons.empty());
    // Neuer Pfad: neuer Versuch.
    units.find(id)->model = "Export/Pows/probe.pow";
    drawer.prepare(units, &diag);
    CHECK(drawer.info(id)->loaded);
    CHECK_EQ(drawer.model_loads(), 2u);
}

TEST("game: unit_draw Lage aus dem Zwischenbild") {
    Scene sc("unit_draw_lage");
    UnitList units;
    const UnitId id = units.add(make_unit(UnitKind::Soldier, kTypeMi0, {7, 7, 7}, "Soldat"));
    Unit& u = *units.find(id);
    u.draw_position.store(4, {0, 0, 0});  // Tick 4: Lage (0,0,0)
    u.position = {2, 0, 0};
    u.draw_position.store(5, u.position);  // Tick 5: vorher (0,0,0), nachher (2,0,0)
    UnitDrawer drawer(sc.lib, type_table());
    drawer.prepare(units);
    drawer.tick(units, tick_time(5), 5);
    const world::CameraView view = make_view({0, -20, 10}, {0, 0, 0});
    for (const float alpha : {0.0f, 0.5f, 1.0f}) {
        render::RecordingSceneSink sink;
        drawer.draw(units, sink, view, DrawTime{5, alpha, 1, 0.0});
        REQUIRE(sink.polygons.size() == 1);
        // Ecke 0 des Dreiecks liegt im Ursprung des Knotens, also auf der Lage der Einheit.
        CHECK(near3(world_of(view, sink.polygons[0]), {2.0f * alpha, 0, 0}));
    }
    // Ohne gespeicherten Wert im gezeichneten Tick gilt der aktuelle Wert.
    render::RecordingSceneSink sink;
    drawer.draw(units, sink, view, DrawTime{6, 0.5f, 2, 0.0});
    REQUIRE(sink.polygons.size() == 1);
    CHECK(near3(world_of(view, sink.polygons[0]), {2, 0, 0}));
}

TEST("game: unit_draw Animation wechselt nach set_anim, Die hält das letzte Bild, Dead beginnt dort") {
    Scene sc("unit_draw_anim");
    UnitList units;
    const UnitId soldier = units.add(make_unit(UnitKind::Soldier, kTypeMi0, {0, 0, 0}, "Soldat"));
    UnitDrawer drawer(sc.lib, type_table());
    drawer.prepare(units);
    uint64_t tick = 1;
    drawer.tick(units, tick_time(1), tick);
    CHECK_EQ(drawer.info(soldier)->animation, std::string("H1_idle_lkaround"));
    const float t1 = drawer.info(soldier)->time;
    CHECK_NEAR(t1, 160.0f, 1e-3);  // 1/30 s · 4800
    drawer.tick(units, tick_time(2), ++tick);
    CHECK_NEAR(drawer.info(soldier)->time, 320.0f, 1e-3);

    units.find(soldier)->set_anim(UnitAnim::Walk, 3);
    drawer.tick(units, tick_time(3), ++tick);
    CHECK_EQ(drawer.info(soldier)->animation, std::string("H1_run"));
    CHECK_NEAR(drawer.info(soldier)->time, 160.0f, 1e-3);  // neu ab 0

    units.find(soldier)->set_anim(UnitAnim::Fire, 4);
    drawer.tick(units, tick_time(4), ++tick);
    CHECK_EQ(drawer.info(soldier)->animation, std::string("H1_fire1"));
    CHECK_EQ(drawer.info(soldier)->time, 0.0f);  // Tempo 0

    units.find(soldier)->set_anim(UnitAnim::Die, 5);
    for (int i = 0; i < 100; ++i) drawer.tick(units, tick_time(5), ++tick);
    const std::optional<UnitDrawInfo> info = drawer.info(soldier);
    CHECK_EQ(info->animation, std::string("H1_death1"));
    CHECK(info->mode == anim::EndMode::Hold);
    CHECK_EQ(info->time, static_cast<float>(kAnimLength));
    // Letztes Bild: Knoten 1 um 90 Grad gedreht, Ecke 1 (1,0,0) liegt bei Modell (0,1,0), in der Welt (-1,0,0).
    const world::CameraView view = make_view({0, -20, 10}, {0, 0, 0});
    render::RecordingSceneSink sink;
    drawer.draw(units, sink, view, DrawTime{tick, 0.5f, 1, 0.0});
    REQUIRE(sink.polygons.size() == 1);
    const vec3 corner1 = transform_point(inverse(view.world_to_view), sink.polygons[0].vertices[1].pos);
    CHECK(near3(corner1, {-1, 0, 0}));

    // Gleicher Wunsch, neuer Beginn (anim_since_tick): neu ab 0.
    units.find(soldier)->anim_since_tick = 200;
    drawer.tick(units, tick_time(6), ++tick);
    CHECK_NEAR(drawer.info(soldier)->time, 160.0f, 1e-3);

    // Dead: gleich auf der Länge, auch im Zwischenbild des ersten Ticks.
    check_dead_starts_at_end(drawer, units, view, ++tick);
}

TEST("game: unit_draw, a dying tanker turns into its exploding model and plays it to the end") {
    Scene sc("unit_draw_tanker");
    REQUIRE(sc.fs.write_all("export/pows/tanker.pdo", build_pdo("tanker", {"stationary", "death"}, probe_nodes)));
    REQUIRE(sc.fs.write_all("export/pows/tankerexplode.pdo", build_pdo("tankerexplode", {"die"}, probe_nodes)));
    constexpr TypeId kTanker = 25;
    UnitList units;
    Unit u = make_unit(UnitKind::Bug, kTanker, {0, 0, 0}, "Tanker");
    u.model.clear();
    const UnitId id = units.add(u);
    UnitDrawer drawer(sc.lib, type_table());
    uint64_t tick = 0;
    const auto step = [&](uint32_t n) {
        for (uint32_t i = 0; i < n; ++i) {
            drawer.prepare(units);
            drawer.tick(units, tick_time(1), ++tick);
        }
    };
    step(1);
    CHECK_EQ(drawer.info(id)->animation, std::string("stationary"));
    units.find(id)->set_anim(UnitAnim::Die, 2);
    step(3);
    CHECK_EQ(drawer.info(id)->animation, std::string("die"));
    CHECK_NEAR(drawer.info(id)->time, 480.0f, 1e-2);
    // Dead does not jump to the end of the running clip.
    units.find(id)->set_anim(UnitAnim::Dead, 5);
    step(1);
    CHECK_NEAR(drawer.info(id)->time, 640.0f, 1e-2);
    step(100);
    CHECK_EQ(drawer.info(id)->time, static_cast<float>(kAnimLength));
    // The hit volumes keep the model of the living tanker: the simulation must not see the change.
    CHECK_EQ(drawer.model_path(*units.find(id)), std::string("Export/Pows/tanker.pow"));
}

TEST("game: unit_draw Auswahlmarkierung nur für gewählte Einheiten") {
    Scene sc("unit_draw_auswahl");
    UnitList units;
    const UnitId a = units.add(make_unit(UnitKind::Soldier, kTypeMi0, {0, 0, 0}, "A"));
    units.add(make_unit(UnitKind::Soldier, kTypeMi0, {3, 0, 0}, "B"));
    UnitDrawer drawer(sc.lib, type_table());
    drawer.prepare(units);
    drawer.tick(units, tick_time(1), 1);
    const world::CameraView view = make_view({0, -20, 10}, {0, 0, 0});
    render::RecordingSceneSink sink;
    UnitDrawStats st;
    drawer.draw(units, sink, view, DrawTime{1, 1.0f, 1, 0.0});
    st = drawer.last_stats();
    CHECK_EQ(st.markers, 0u);
    CHECK_EQ(marker_polygons(sink), 0);
    CHECK(units.select(a));
    render::RecordingSceneSink sink2;
    drawer.draw(units, sink2, view, DrawTime{1, 1.0f, 2, 0.0});
    st = drawer.last_stats();
    CHECK_EQ(st.markers, 1u);
    CHECK_EQ(marker_polygons(sink2), kSelectionSegments);
    CHECK_EQ(st.polygons, static_cast<uint32_t>(2 + kSelectionSegments));
    // Ring um die gewählte Einheit, flach über dem Boden.
    for (const auto& p : sink2.polygons) {
        if (p.vertices[0].colour != kSelectionColour) continue;
        const vec3 w = world_of(view, p);
        CHECK_NEAR(w.z, kSelectionLift, 1e-3);
        CHECK(std::sqrt(w.x * w.x + w.y * w.y) < 1.0f);
    }
    drawer.set_selection_markers(false);
    render::RecordingSceneSink sink3;
    drawer.draw(units, sink3, view, DrawTime{1, 1.0f, 3, 0.0});
    st = drawer.last_stats();
    CHECK_EQ(marker_polygons(sink3), 0);
}

TEST("game: unit_draw Waffe am Anhängepunkt p") {
    Scene sc("unit_draw_waffe");
    UnitList units;
    Unit s = make_unit(UnitKind::Soldier, kTypeMi0, {4, 1, 0}, "Soldat");
    s.weapons[0].type = kTypeLightRifle;  // Tragepunkt h1: h1_wlr1m
    const UnitId id = units.add(s);
    UnitDrawer drawer(sc.lib, type_table());
    Diagnostics diag;
    drawer.prepare(units, &diag);
    CHECK(diag.empty());
    CHECK_EQ(sc.lib.size(), size_t(2));
    CHECK_EQ(drawer.info(id)->weapons, size_t(1));
    drawer.tick(units, tick_time(1), 1);
    const world::CameraView view = make_view({4, -20, 10}, {4, 1, 0});
    render::RecordingSceneSink sink;
    UnitDrawStats st;
    drawer.draw(units, sink, view, DrawTime{99, 0.0f, 1, 0.0});
    st = drawer.last_stats();
    CHECK_EQ(st.weapons, 1u);
    REQUIRE(sink.polygons.size() == 2);
    // Erwartet: Ecke 0 der Waffe (Körper ohne Verschiebung unter H1) liegt auf dem Punkt p des Trägers.
    const std::optional<UnitDrawInfo> info = drawer.info(id);
    const gfx::LoadedModel* probe = sc.lib.get(sc.lib.find("probe"));
    REQUIRE(probe);
    const anim::Pose pose = anim::sample_pose(probe->model, {0, info->animation_index, info->time}, sc.lib.key_pools());
    const vec3 p_world = transform_point(unit_model_to_world({4, 1, 0}, 0.0f) * pose.nodes[2], {0, 0, 0});
    CHECK(near3(world_of(view, sink.polygons[1]), p_world));
    // Gruppe der Namensliste nach der Waffe (Gewehr: 0).
    CHECK_EQ(info->group, 0);
    // Waffenwechsel baut die Waffe neu.
    units.find(id)->weapons[0].type = kNoType;
    drawer.prepare(units);
    CHECK_EQ(drawer.info(id)->weapons, size_t(0));
}

TEST("game: unit_draw Debug-Befehl unitdraw") {
    debug::Registry reg;  // vor den angemeldeten Objekten: sie melden sich beim Zerstören ab
    Scene sc("unit_draw_debug");
    UnitList units;
    units.add(make_unit(UnitKind::Soldier, kTypeMi0, {0, 0, 0}, "Reid"));
    units.add(make_unit(UnitKind::Bug, kTypeWorker, {2, 0, 0}, ""));
    UnitDrawer drawer(sc.lib, type_table());
    drawer.register_debug(reg);
    drawer.prepare(units);
    drawer.tick(units, tick_time(1), 1);
    const world::CameraView view = make_view({0, -20, 10}, {0, 0, 0});
    render::RecordingSceneSink sink;
    drawer.draw(units, sink, view, DrawTime{1, 1.0f, 1, 0.0});
    const debug::Handler* h = reg.find("unitdraw");
    REQUIRE(h);
    debug::Output out;
    const debug::Outcome r = (*h)(debug::Args{}, out);
    CHECK(r.kind() == debug::Outcome::Kind::Done);
    std::string all;
    for (const std::string& l : out.lines()) all += l + "\n";
    CHECK(debug::contains_nocase(all, "gezeichnet: 2"));
    CHECK(debug::contains_nocase(all, "verworfen: 0"));
    CHECK(
        debug::contains_nocase(all, "einheit 1: label=Reid modell=probe.pow anim=Idle animation=H1_idle_lkaround(0)"));
    CHECK(debug::contains_nocase(all, "einheit 2: label=- modell=probe.pow anim=Idle animation=stationary(4)"));
    CHECK(debug::contains_nocase(all, "zeit=160/4800"));
    // Abmelden beim Zerstören: danach antwortet wieder der erste Zeichner (zwei Einheiten).
    {
        UnitDrawer other(sc.lib, type_table());
        other.register_debug(reg);
        debug::Output o2;
        (*reg.find("unitdraw"))(debug::Args{}, o2);
        CHECK(!o2.lines().empty() && o2.lines()[0] == "einheiten: 0");
    }
    const debug::Handler* again = reg.find("unitdraw");
    REQUIRE(again);
    debug::Output o3;
    (*again)(debug::Args{}, o3);
    CHECK(!o3.lines().empty() && o3.lines()[0] == "einheiten: 2");
}

TEST("game: unit_draw Licht der Karte wirkt auf die Farben") {
    Scene sc("unit_draw_licht");
    UnitList units;
    const UnitId id = units.add(make_unit(UnitKind::Soldier, kTypeMi0, {0, 0, 0}, "Soldat"));
    UnitDrawer drawer(sc.lib, type_table());
    drawer.prepare(units);
    drawer.tick(units, tick_time(1), 1);
    const world::CameraView view = make_view({0, -20, 10}, {0, 0, 0});
    // Vorgabe: Grundfarbe 255, kein Licht (Eckpunktfarbe des Testmodells ist Weiß).
    const render::RecordingSceneSink plain = draw_once(drawer, units, view, 1);
    REQUIRE(plain.polygons.size() == 1);
    const render::Argb white = plain.polygons[0].vertices[0].colour;
    // Karte: Boden (128, 128, 128), Versatz wie C1M2 (-28, -34, -129).
    uint32_t ground = 0xff808080u;
    MapLight light;
    light.ground = [&ground](vec3, float) { return std::optional<uint32_t>(ground); };
    light.offset = level_light("C1M2")->offset;
    drawer.set_map_light(light);
    drawer.prepare(units);
    std::optional<UnitDrawInfo> info = drawer.info(id);
    CHECK(info->lit);
    CHECK_EQ(info->colour.x, 100.0f);
    CHECK_EQ(info->colour.y, 94.0f);
    CHECK_EQ(info->colour.z, 0.0f);
    const render::RecordingSceneSink lit = draw_once(drawer, units, view, 2);
    REQUIRE(lit.polygons.size() == 1);
    const render::Argb c = lit.polygons[0].vertices[0].colour;
    CHECK(c != white);
    CHECK_EQ((c >> 16) & 0xffu, 100u);
    CHECK_EQ((c >> 8) & 0xffu, 94u);
    CHECK_EQ(c & 0xffu, 0u);
    // Soldat auf hellerem Boden: Angleichung je Tick um höchstens 10 zum gestauchten Ziel.
    ground = 0xffffffffu;
    drawer.tick(units, tick_time(3), 3);
    info = drawer.info(id);
    CHECK_NEAR(info->colour.x,
               100.0f + 10.0f * (map_light_target(ground, light.offset).x - 100.0f) /
                            (map_light_target(ground, light.offset).z - 0.0f),
               1e-3);
    CHECK_NEAR(info->colour.z, 10.0f, 1e-3);
    for (int i = 0; i < 60; ++i) drawer.tick(units, tick_time(4), 4 + static_cast<uint64_t>(i));
    info = drawer.info(id);
    CHECK_NEAR(info->colour.z, map_light_target(ground, light.offset).z, 1e-3);
    // Zurück zur festen Farbe.
    drawer.clear_map_light();
    const render::RecordingSceneSink again = draw_once(drawer, units, view, 70);
    CHECK_EQ(again.polygons[0].vertices[0].colour, white);
}

TEST("game: unit_draw Objekte mit der Farbe der Welt statt vom Boden, Sonne auf jedes Modell") {
    debug::Registry reg;  // vor den angemeldeten Objekten: sie melden sich beim Zerstören ab
    Scene sc("unit_draw_objektlicht");
    UnitList units;
    const UnitId soldier = units.add(make_unit(UnitKind::Soldier, kTypeMi0, {-3, 0, 0}, "Soldat"));
    Unit boat = make_unit(UnitKind::Object, kNoType, {3, 0, 0}, "RetBoat");
    const UnitId object = units.add(boat);
    UnitDrawer drawer(sc.lib, type_table());
    drawer.register_debug(reg);
    // Dunkler Boden unter dem Versatz von C1M6: vorher war das Rückholboot schwarz.
    MapLight light;
    light.ground = [](vec3, float) { return std::optional<uint32_t>(0xff303030u); };
    light.offset = level_light("C1M6")->offset;
    drawer.set_map_light(light);
    drawer.prepare(units);
    CHECK_EQ(drawer.info(soldier)->colour.x, 0.0f);  // Soldat: Bodenfarbe plus Versatz
    drawer.tick(units, tick_time(1), 1);
    // Ohne Tabelle der Welt: die feste Grundfarbe, nie die Bodenfarbe.
    CHECK(!drawer.info(object)->lit);
    CHECK_EQ(drawer.info(object)->colour.x, 255.0f);
    // Mit der Welt von C1M6: Objekt mit (164, 171, 160).
    light.scene = level_scene_light("c1m6");
    REQUIRE(light.scene != nullptr);
    drawer.set_map_light(light);
    drawer.prepare(units);
    for (int i = 0; i < 3; ++i) drawer.tick(units, tick_time(2), 2);
    const std::optional<UnitDrawInfo> o = drawer.info(object);
    CHECK(o->lit && o->world_colour);
    CHECK_EQ(o->colour.x, 164.0f);
    CHECK_EQ(o->colour.y, 171.0f);
    CHECK_EQ(o->colour.z, 160.0f);
    CHECK(!drawer.info(soldier)->world_colour);

    // Sonne: Fläche mit Normale +z, Grundfarbe plus Normale · Richtung mal Sonnenfarbe; von unten nichts.
    const world::CameraView view = make_view({0, -20, 10}, {0, 0, 0});
    const auto colour_of = [&](const LevelSceneLight& scene) {
        MapLight l = light;
        l.scene = &scene;
        drawer.set_map_light(l);
        drawer.prepare(units);
        UnitList only;
        const UnitId id = only.add(boat);
        UnitDrawer d2(sc.lib, type_table());
        d2.set_map_light(l);
        d2.prepare(only);
        d2.tick(only, tick_time(1), 1);
        const render::RecordingSceneSink s = draw_once(d2, only, view, 1);
        REQUIRE(s.polygons.size() == 1);
        REQUIRE(d2.info(id).has_value());
        return s.polygons[0].vertices[0].colour;
    };
    const LevelSceneLight above{"", {100.0f, 100.0f, 100.0f}, {100.0f, 40.0f, 0.0f}, {0.0f, 0.0f, 5.0f}};
    const LevelSceneLight below{"", {100.0f, 100.0f, 100.0f}, {100.0f, 40.0f, 0.0f}, {0.0f, 0.0f, -5.0f}};
    const LevelSceneLight slant{"", {100.0f, 100.0f, 100.0f}, {100.0f, 40.0f, 0.0f}, {3.0f, 0.0f, 4.0f}};
    CHECK_EQ(colour_of(above) & 0xffffffu, 0xc88c64u);  // (200, 140, 100)
    CHECK_EQ(colour_of(below) & 0xffffffu, 0x646464u);
    CHECK_EQ(colour_of(slant) & 0xffffffu, 0xb48464u);  // 0,8 davon: (180, 132, 100)
    // Debug: Farbe der Welt und Sonne.
    check_world_light_debug(reg, drawer, units, light);
}

TEST("game: unit_draw Felsen der Trümmer als Objekt mit dem Maßstab der Klasse 0xbc") {
    Scene sc("unit_draw_fels");
    const UnitDrawer drawer(sc.lib, type_table());
    Unit rock;
    rock.kind = UnitKind::Object;
    rock.model = "export/pows/ROCK02.pow";
    CHECK_NEAR(drawer.model_scale(rock), 1.4f, 1e-6);
    rock.model = "Export/Pows/Dropship.pow";
    CHECK_EQ(drawer.model_scale(rock), 1.0f);
}

TEST("game: unit_draw with several threads hands in the polygons of one thread, in its order") {
    Scene sc("unit_draw_threads");
    UnitList units;
    for (int i = 0; i < 100; ++i) {
        // Rows in front of the camera, some of them outside the view.
        const int column = i % 10, row = i / 10;
        const vec3 at{static_cast<float>(column) * 3.0f - 14.0f, static_cast<float>(row) * 4.0f - 8.0f, 0.0f};
        Unit u = make_unit(UnitKind::Soldier, kTypeMi0, at, "Soldat");
        if (i % 7 == 0) u.flags |= UnitSelected;
        if (i % 13 == 0) u.flags |= UnitHidden;
        units.add(u);
    }
    UnitDrawer drawer(sc.lib, type_table());
    drawer.prepare(units);
    drawer.tick(units, tick_time(1), 1);
    const world::CameraView view = make_view({0, -20, 10}, {0, 0, 0});
    const auto draw = [&](unsigned threads) {
        render::RecordingSceneSink sink;
        sink.takes_threads = threads;
        drawer.draw(units, sink, view, DrawTime{1, 1.0f, 1, 0.0});
        return polygon_dump(sink);
    };
    const std::string one = draw(1);
    const UnitDrawStats st = drawer.last_stats();
    CHECK(st.drawn > 32u);
    CHECK(st.culled > 0u);
    CHECK_EQ(draw(4), one);
    CHECK_EQ(drawer.last_stats().drawn, st.drawn);
    CHECK_EQ(drawer.last_stats().culled, st.culled);
    CHECK_EQ(drawer.last_stats().polygons, st.polygons);
    CHECK_EQ(drawer.last_stats().markers, st.markers);
}
