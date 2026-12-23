// Tests für game/units/unit_draw.h mit den Daten der Installation: Modelle aller Strukturen und alle Typen der 25
// Einsätze mit Modell oder belegt ohne.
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

// Alle Typen der 25 Einsätze (mit Daten)

namespace {

// Art der Einheit wie mission::unit_kind (mission/units.cpp, Paket w7-einsatzstart); nachgebildet, weil der Test diese
// Datei nicht linkt.
UnitKind kind_of(TypeId t) {
    if (t >= 13 && t <= 28) return UnitKind::Bug;
    if ((t >= 92 && t <= 142) || (t >= 211 && t <= 213)) return UnitKind::Soldier;
    if (t == 201 || t == 198 || t == 199) return UnitKind::Vehicle;
    return UnitKind::Structure;
}

// Kartenobjekte mit Einheiten (mission_object_callbacks_register_4f0df0, Klassennamen 0x565b74 ff.; wie
// mission::feature_rules in mission/units.cpp).
struct FeatureType {
    std::string_view class_name;
    TypeId type;
};
constexpr FeatureType kFeatureTypes[] = {
    {"TelePort Gate", 0x3f}, {"Twin50 Base", 0xc6}, {"Twin80 Base", 0xc7}, {"GeoThermalGenerator", 0x47},
    {"Target Red", 44},      {"Target Green", 43},  {"Target Blue", 42}};

// Bugart der bh-Datei zum Typ wie pick_bug_type in mission/bugholes.cpp (weighted_pick_439bd0): Index + 0xd, 0x1b wird
// 0x1c.
TypeId bug_kind_type(int kind) {
    const int v = kind + 0xd;
    return static_cast<TypeId>(v == 0x1b ? 0x1c : v);
}

bool model_has_trace(const assets::PdoModel& m, std::string_view name) {
    for (const assets::PdoAnimation& a : m.animations)
        if (gfx::model_name_equal(a.name, name) && a.name.size() == name.size()) return true;
    return false;
}

}  // namespace

TEST("game: unit_draw Modelle aller Strukturen laden, Spurnamen in den Modellen") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    gfx::ModelLibrary lib(fs, [](std::string_view) -> render::TextureId { return 1; });
    auto load_ok = [&](std::string_view path) -> const assets::PdoModel* {
        auto id = lib.load(path);
        if (!id) {
            test::fail(__FILE__, __LINE__, std::string(path) + ": " + id.error());
            return nullptr;
        }
        return &lib.get(*id)->model;
    };
    for (const StructureModel& s : structure_models()) {
        for (const ModelRef& r : s.models) load_ok(r.path);
        for (const ModelRef& r : s.parts) load_ok(r.path);
        if (!s.damaged.path.empty()) load_ok(s.damaged.path);
    }
    for (const TypeId t : std::initializer_list<TypeId>{129, 130, 131}) load_ok(figure_model(t).path);
    const TraceNames traces = wound_traces();  // a local: GCC 13 reports a dangling reference for the temporary
    for (const TypeId t : std::initializer_list<TypeId>{0x7a, 0x78, 0x7b}) {
        if (const assets::PdoModel* m = load_ok(wounded_model(t).path))
            for (const std::string_view n : traces.names.first(1)) CHECK(model_has_trace(*m, n));
    }
    // Spuren, die die Regeln nach Namen suchen.
    for (const TypeId t : std::initializer_list<TypeId>{42, 43, 44}) {
        const StructureModel& s = *structure_model(t);
        const assets::PdoModel* m = load_ok(s.models[0].path);
        REQUIRE(m);
        CHECK(model_has_trace(*m, "up"));
        CHECK(model_has_trace(*m, "down"));
        const assets::PdoModel* d = load_ok(s.damaged.path);
        REQUIRE(d);
        CHECK(model_has_trace(*d, "Down"));
    }
    const assets::PdoModel* cage = load_ok(kBugCageModel.path);
    REQUIRE(cage);
    CHECK(model_has_trace(*cage, "open"));
    CHECK(model_has_trace(*cage, "close"));
    for (const BugholeModel& b : bughole_models()) {
        const assets::PdoModel* m = load_ok(b.model.path);
        REQUIRE(m);
        CHECK(model_has_trace(*m, "bugholeopen"));
    }
    const assets::PdoModel* dump = load_ok(structure_model(29)->models[0].path);
    REQUIRE(dump);
    CHECK(model_has_trace(*dump, "open"));
}

namespace {

// Typen der Einsätze mit den Leveln, in denen sie vorkommen, Formen der Wanzenlöcher und Kartenobjekte mit Einheit.
struct MissionCensus {
    std::map<TypeId, std::set<std::string>> where;  // Typ -> Level
    std::set<BugholeShape> shapes;
    int features = 0;
    int twins = 0;
};

void add_bughole_shape(mission::BugholeKey key, std::set<BugholeShape>& shapes) {
    if (key == mission::BugholeKey::Cage) shapes.insert(BugholeShape::Cage);
    if (key == mission::BugholeKey::HopperCage) shapes.insert(BugholeShape::HopperCage);
    if (key == mission::BugholeKey::TrainingCage) shapes.insert(BugholeShape::TrainingCage);
    if (key == mission::BugholeKey::Queen) shapes.insert(BugholeShape::Queen);
}

void add_bugholes(const mission::MissionFiles& mf, const mission::LevelEntry& level, const std::string& lname,
                  MissionCensus& c) {
    if (!mf.bugholes.empty()) {
        c.where[kBugholeType].insert(lname);
        if (level.bughole_workers > 0) c.where[27].insert(lname);
    }
    for (const mission::MissionBughole& b : mf.bugholes) {
        if (!b.file.replaces_bug_types) c.where[26].insert(lname);  // Vorgabe warrior 100 (0x34b(0xd, 100))
        for (const mission::BugholeBugType& t : b.file.bug_types) c.where[bug_kind_type(t.kind)].insert(lname);
        if (b.file.num_workers && *b.file.num_workers > 0) c.where[27].insert(lname);
        for (const mission::BugholeDesignator& d : b.file.designators) add_bughole_shape(d.key, c.shapes);
    }
}

void add_map_features(const world::MapFile& map, const std::string& lname, MissionCensus& c) {
    for (const world::Instance& in : map.instances) {
        std::string cls = in.model < map.models.size() ? map.models[in.model].class_name : std::string();
        if (cls.empty()) cls = in.class_name;
        for (const FeatureType& f : kFeatureTypes) {
            if (cls != f.class_name) continue;
            c.where[f.type].insert(lname);
            ++c.features;
            if (f.type == 0xc6 || f.type == 0xc7) ++c.twins;
        }
    }
}

void add_level(const files::FileSystem& fs, const TypeCatalog& catalog, const mission::LevelEntry& level,
               MissionCensus& c) {
    const std::string lname(level.name);
    Diagnostics diag;
    auto mf = mission::load_mission_files(fs, level, catalog, &diag);
    REQUIRE(mf);
    if (mf->placement)
        for (const mission::PlacementUnit& pu : mf->placement->units)
            if (pu.type >= 0) c.where[static_cast<TypeId>(pu.type)].insert(lname);
    add_bugholes(*mf, level, lname, c);
    auto map = world::load_map_file(fs, level.name, &diag);
    REQUIRE(map);
    add_map_features(*map, lname, c);
}

// Strike-Team: alle Typen, die ein Soldat haben kann (Anzüge, Terraner), und die Typen der beiden Züge.
void add_strike_team(const files::FileSystem& fs, const TypeCatalog& catalog,
                     std::map<TypeId, std::set<std::string>>& where) {
    for (TypeId t = 92; t <= 142; ++t) where[t].insert("strike-team");
    for (TypeId t = 211; t <= 213; ++t) where[t].insert("strike-team");
    for (const int slot : {game_data::kSlotInPlay, game_data::kSlotTraining}) {
        auto plt = game_data::load_platoon(fs, slot);
        if (!plt) continue;
        const PlatoonSoldiers soldiers = soldiers_from_platoon(*plt, catalog);
        for (const auto& s : soldiers)
            if (s) where[s->effective_type()].insert("zug");
    }
}

// Prüft je Einheit Modell oder Beleg ohne Modell; shape ist die Form, die der Einhänger des Zeichners meldet.
struct ModelCheck {
    const files::FileSystem* fs = nullptr;
    gfx::ModelLibrary* lib = nullptr;
    const UnitDrawer* drawer = nullptr;
    BugholeShape* shape = nullptr;
    std::map<TypeId, NoModelReason> without;
    int checked = 0;

    void check(const Unit& u, const std::string& what) {
        const std::string path = drawer->model_path(u);
        if (path.empty()) {
            const std::optional<NoModelReason> r = drawer->no_model_reason(u);
            if (!r)
                test::fail(__FILE__, __LINE__, what + ": kein Modell und kein Beleg");
            else
                without[u.type] = *r;
            return;
        }
        ++checked;
        if (!fs->exists(model_file_path(path))) {
            test::fail(__FILE__, __LINE__, what + ": Datei fehlt " + path);
            return;
        }
        auto id = lib->load(path, drawer->model_scale(u));
        if (!id) test::fail(__FILE__, __LINE__, what + ": " + path + " " + id.error());
    }
};

// Wanzenloch: ohne Einhänger kein Modell (Beleg), mit Einhänger jede Form der Daten.
void check_bughole(const Unit& u, const std::string& what, const std::set<BugholeShape>& shapes, ModelCheck& mc) {
    const UnitDrawer plain(*mc.lib, type_table());
    CHECK(plain.model_path(u).empty());
    CHECK(plain.no_model_reason(u) == NoModelReason::BugholeState);
    for (const BugholeShape s : shapes) {
        *mc.shape = s;
        mc.check(u, what + " " + std::string(bughole_shape_name(s)));
    }
}

void check_types(const MissionCensus& c, ModelCheck& mc) {
    for (const auto& [type, levels] : c.where) {
        Unit u = structure_unit(type, {}, kind_of(type));
        const std::string what =
            std::string(type_table()[static_cast<size_t>(type)].name) + " (" + *levels.begin() + ")";
        if (type == kBugholeType) {
            check_bughole(u, what, c.shapes, mc);
            continue;
        }
        mc.check(u, what);
        if (const StructureModel* s = structure_model(type); s && !s->damaged.path.empty()) {
            u.flags |= UnitDead;
            u.anim = UnitAnim::Die;
            mc.check(u, what + " zerstört");
        }
    }
}

// Erwartete Liste ohne eigenes Modell (Typen der Einsätze, Grund aus dem Klassencode, Belege in unit_anim_table.cpp).
// Typ 0x22 läuft über den Einhänger und steht hier nicht.
void check_without(const std::map<TypeId, NoModelReason>& without) {
    const std::map<TypeId, NoModelReason> expected = {
        {TypeId{30}, NoModelReason::MapObject},  // Snow Mound
        {TypeId{33}, NoModelReason::MapObject},  // Egg Fall
        {TypeId{63}, NoModelReason::HiddenEffect}, {TypeId{65}, NoModelReason::HiddenPlaceholder},
        {TypeId{71}, NoModelReason::MapObject},
    };
    for (const auto& [type, reason] : without) {
        const auto it = expected.find(type);
        if (it == expected.end() || it->second != reason)
            test::fail(__FILE__, __LINE__,
                       std::string("ohne Modell unerwartet: ") +
                           std::string(type_table()[static_cast<size_t>(type)].name) + " " +
                           std::string(no_model_reason_name(reason)));
    }
    for (const auto& [type, reason] : expected) {
        if (!without.contains(type))
            test::fail(__FILE__, __LINE__,
                       std::string("erwartet ohne Modell, kommt nicht vor oder hat eins: ") +
                           std::string(type_table()[static_cast<size_t>(type)].name));
    }
}

}  // namespace

TEST("game: unit_draw alle Typen der 25 Einsätze mit Modell oder belegt ohne") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    const TypeCatalog catalog(type_table());
    gfx::ModelLibrary lib(fs, [](std::string_view) -> render::TextureId { return 1; });
    auto attrs = load_db_attr(fs);
    REQUIRE(attrs);
    UnitDrawer drawer(lib, type_table());
    drawer.set_attributes(&*attrs);
    // Wanzenlöcher: Form aus dem Zustand des Einhängers; hier je Form ausgebrochen, damit jedes Modell geprüft wird.
    BugholeShape shape = BugholeShape::Dynamic;
    drawer.set_bughole_state(
        [&shape](const Unit&) { return std::optional<BugholeDraw>(BugholeDraw{shape, BugholePhase::Erupting}); });

    MissionCensus c;
    for (const mission::LevelEntry& level : mission::level_table()) add_level(fs, catalog, level, c);
    c.shapes.insert(BugholeShape::Dynamic);
    add_strike_team(fs, catalog, c.where);
    // Skripte: Käfig C1M1A (c1m1a_create_bugcage_4e84e0).
    std::vector<Unit> probes;
    {
        Unit cage;
        cage.kind = UnitKind::Object;
        cage.model = std::string(kBugCageModel.path);
        probes.push_back(cage);
    }

    ModelCheck mc{.fs = &fs, .lib = &lib, .drawer = &drawer, .shape = &shape};
    check_types(c, mc);
    for (const Unit& u : probes) mc.check(u, u.model);
    CHECK(mc.checked >= 60);
    CHECK(c.features > 0);
    check_without(mc.without);
    std::printf(
        "unit_draw: %zu Typen, %d Modelle geprüft, %zu ohne eigenes Modell, %d Kartenobjekte mit Einheit "
        "(Geschütze %d), %zu Formen der Wanzenlöcher\n",
        c.where.size(), mc.checked, mc.without.size(), c.features, c.twins, c.shapes.size());
}
