// Laufzeiteinheiten zeichnen (Belege im Kopf von unit_draw.h).
#include "game/units/unit_draw.h"

#include "game/units/model_names.h"
#include "render/clip.h"
#include "render/scene_sink.h"
#include "render/scene_state.h"
#include "world/frustum.h"
#include "world/units.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace restta::game::units {

namespace {

constexpr float kHalfPi = 1.57079632679489661923f;

// level_by_threshold_535860: Faktor 0x55c9e0 (1 / tan(20°)) und Schwellen der Stufen 1 bis 6 (0x55c9dc, 0x55c740,
// 0x55c9d8, 0x55c9d4, 0x55c9d0, 0x55c9cc), dieselben Werte wie world/map_objects.h für die Kartenobjekte.
constexpr float kLodFovScale = 2.7474775f;
constexpr float kLodThresholds[6] = {800.0f, 3600.0f, 14200.0f, 87600.0f, 150000.0f, 220000.0f};

// Licht der Welt je Level: Leveltabelle 0x596478 + i · 0xc8, +0x34 Grundfarbe, +0x40 Sonnenfarbe, +0x4c Lage der
// Sonne (Datentest gegen die Exe).
constexpr LevelSceneLight kSceneLights[] = {
    {"C1M1A", {109.0f, 111.0f, 101.0f}, {70.0f, 70.0f, 90.0f}, {24610.0977f, 39094.2656f, 16150.8252f}},
    {"C1M1D", {109.0f, 111.0f, 101.0f}, {70.0f, 70.0f, 90.0f}, {24610.0977f, 39094.2656f, 16150.8252f}},
    {"C1M1B", {109.0f, 111.0f, 101.0f}, {100.0f, 80.0f, 100.0f}, {24610.0977f, 39094.2656f, 16150.8252f}},
    {"C1M1C", {109.0f, 111.0f, 101.0f}, {70.0f, 70.0f, 90.0f}, {42460.5469f, 14025.8926f, 17368.2012f}},
    {"C1M2", {75.0f, 100.0f, 109.0f}, {50.0f, 50.0f, 90.0f}, {33290.9805f, 29494.0312f, 16651.2168f}},
    {"C1M3", {75.0f, 100.0f, 109.0f}, {50.0f, 50.0f, 90.0f}, {31016.3262f, 30230.8906f, 17348.709f}},
    {"C1M4", {131.0f, 148.0f, 134.0f}, {140.0f, 140.0f, 100.0f}, {32276.2305f, 26878.3125f, 18586.5f}},
    {"C1M5", {158.0f, 173.0f, 125.0f}, {150.0f, 150.0f, 150.0f}, {36690.6367f, -24315.0742f, 16484.9941f}},
    {"C1M6", {164.0f, 171.0f, 160.0f}, {180.0f, 180.0f, 100.0f}, {32153.9707f, -27680.1992f, 18373.9297f}},
    {"C1M7", {118.0f, 120.0f, 76.0f}, {0.0f, 0.0f, 0.0f}, {100.0f, 100.0f, 100.0f}},
    {"C2M1", {172.0f, 172.0f, 195.0f}, {100.0f, 100.0f, 150.0f}, {26510.2871f, -36354.8242f, 15637.5615f}},
    {"C2M2", {150.0f, 127.0f, 125.0f}, {120.0f, 80.0f, 80.0f}, {100.0f, 100.0f, 100.0f}},
    {"C2M3", {45.0f, 45.0f, 50.0f}, {80.0f, 80.0f, 80.0f}, {100.0f, 100.0f, 100.0f}},
    {"C2M4", {182.0f, 178.0f, 166.0f}, {80.0f, 80.0f, 80.0f}, {35322.3633f, -26190.0938f, 17336.498f}},
    {"C2M5", {160.0f, 175.0f, 176.0f}, {80.0f, 60.0f, 80.0f}, {35712.418f, -27745.4824f, 14662.207f}},
    {"C2M6", {132.0f, 97.0f, 68.0f}, {80.0f, 70.0f, 60.0f}, {32391.166f, 30698.7363f, 16277.915f}},
    {"C2M7", {144.0f, 142.0f, 146.0f}, {60.0f, 60.0f, 60.0f}, {32326.7812f, -26444.8672f, 18941.3906f}},
    {"C3M1", {52.0f, 69.0f, 46.0f}, {0.0f, 0.0f, 0.0f}, {100.0f, 100.0f, 100.0f}},
    {"C3M2", {162.0f, 161.0f, 184.0f}, {0.0f, 0.0f, 0.0f}, {30449.0586f, 32211.7695f, 16176.4385f}},
    {"C3M3", {150.0f, 136.0f, 102.0f}, {100.0f, 100.0f, 90.0f}, {34106.1484f, -24974.332f, 17654.1113f}},
    {"C3M4", {150.0f, 107.0f, 67.0f}, {80.0f, 80.0f, 80.0f}, {32148.3965f, -29735.7734f, 16305.4004f}},
    {"C3M5", {200.0f, 185.0f, 202.0f}, {0.0f, 0.0f, 0.0f}, {100.0f, 100.0f, 100.0f}},
    {"C3M6", {186.0f, 153.0f, 106.0f}, {80.0f, 80.0f, 80.0f}, {100.0f, 100.0f, 100.0f}},
    {"C3M7", {78.0f, 57.0f, 39.0f}, {0.0f, 0.0f, 0.0f}, {100.0f, 100.0f, 100.0f}},
    {"ENDGAME", {217.0f, 153.0f, 106.0f}, {80.0f, 80.0f, 80.0f}, {100.0f, 100.0f, 100.0f}},
};

constexpr TypeId kRockType = 0x33;  // ST_UNIT_TYPE_PE_ROCK (Trümmer der Sequenz C1M7 SS5)

bool equal_nocase(std::string_view a, std::string_view b) {
    if (a.size() != b.size()) return false;
    for (size_t i = 0; i < a.size(); ++i) {
        char x = a[i], y = b[i];
        if (x >= 'A' && x <= 'Z') x = static_cast<char>(x - 'A' + 'a');
        if (y >= 'A' && y <= 'Z') y = static_cast<char>(y - 'A' + 'a');
        if (x != y) return false;
    }
    return true;
}

bool ends_with_fem(std::string_view name) {
    constexpr std::string_view kFem = "_FEM";
    return name.size() >= kFem.size() && equal_nocase(name.substr(name.size() - kFem.size()), kFem);
}

// Flag 2 der Attributzeile: weiblich (unit_hires_view_setup_523f00, model_names.h).
constexpr uint32_t kAttrFemale = 0x2;

std::string_view file_name(std::string_view path) {
    const size_t slash = path.find_last_of("/\\");
    return slash == std::string_view::npos ? path : path.substr(slash + 1);
}

bool dying(const Unit& u) {
    return !u.alive() || u.anim == UnitAnim::Die || u.anim == UnitAnim::Dead;
}

void count_type(std::vector<UnitTypeCount>& list, TypeId type, std::optional<NoModelReason> reason) {
    for (UnitTypeCount& c : list) {
        if (c.type == type) {
            ++c.count;
            return;
        }
    }
    list.push_back(UnitTypeCount{type, 1, reason});
}

}  // namespace

// ---------------------------------------------------------------- freie Funktionen

std::span<const LevelSceneLight> level_scene_lights() {
    return kSceneLights;
}

const LevelSceneLight* level_scene_light(std::string_view level) {
    for (const LevelSceneLight& l : kSceneLights)
        if (equal_nocase(l.level, level)) return &l;
    return nullptr;
}

mat4 unit_model_to_world(vec3 position, float yaw) {
    return mat4::translate(position) * mat4::rotate_z(yaw + kHalfPi);
}

uint32_t unit_lod_level(float distance_sq, size_t levels) {
    // fn_540eb0: unter zwei Abschnitten Stufe 0 (Typ +0x20 < 2).
    if (levels < 2) return 0;
    const uint32_t max_level = static_cast<uint32_t>(levels - 1);
    // level_by_threshold_535860 wie world::lod_level (world/map_objects.cpp), hier mit dem Abstand² zum Augpunkt.
    const float f = std::tan(world::kMissionHfov * 0.5f) * kLodFovScale;
    const float v = f * f * distance_sq;
    if (v < kLodThresholds[0]) return 0;
    uint32_t level = 1;
    for (int k = 1; k < 6; ++k) {
        if (!(kLodThresholds[k] <= v)) break;
        ++level;
    }
    return level < max_level ? level : max_level;
}

// ---------------------------------------------------------------- Zustand je Einheit

struct UnitDrawer::Entry {
    UnitId id = kNoUnit;
    TypeId type = kNoType;
    std::string label;
    std::string path;
    float scale = 1.0f;
    gfx::ModelId model = gfx::kNoModel;
    const gfx::LoadedModel* loaded = nullptr;
    AnimClass cls = AnimClass::Object;
    const BugAnimTable* bug = nullptr;
    int group = 0;
    anim::AnimationPlayer player;
    bool chosen = false;
    UnitAnim anim = UnitAnim::Idle;
    uint64_t since = 0;
    AnimChoice choice;

    struct Weapon {
        gfx::ModelId model = gfx::kNoModel;
        const gfx::LoadedModel* loaded = nullptr;
        std::string point;  // Anhängepunkt am Träger
        int parent_node = -1;
        mat4 child_inv;  // Kehrmatrix des Punkts H1..H4 in der Ruhelage der Waffe
        std::vector<mat4> rest;
    };
    bool load_failed = false;  // Laden gescheitert; erst ein neuer Pfad versucht es wieder
    bool weapons_built = false;
    TypeId weapon_type = kNoType;
    std::vector<Weapon> weapons;

    // Strukturen (Welle 7).
    StructureAnims rule = StructureAnims::None;
    bool damaged = false;
    float lift = 0.0f;
    StructureRotation rotation = StructureRotation::UnitYaw;
    std::optional<BugholeDraw> bughole;
    std::optional<NoModelReason> reason;
    struct Part {
        gfx::ModelId model = gfx::kNoModel;
        const gfx::LoadedModel* loaded = nullptr;
        std::vector<mat4> rest;
    };
    std::vector<Part> parts;

    // Licht der Karte: Grundfarbe RGB (object_sample_rgb_4970c0 nach +0x138) bzw. Farbe der Welt für Objekte.
    bool lit = false;
    bool world_colour = false;
    vec3 colour;

    uint32_t level = 0;
    bool drawn = false;
};

UnitDrawer::UnitDrawer(gfx::ModelLibrary& models, std::span<const TypeEntry> types) : models_(models), types_(types) {
    if (debug::Registry* r = debug::active()) register_debug(*r);
}

UnitDrawer::~UnitDrawer() = default;

void UnitDrawer::set_lighting(const render::MeshLighting& lighting) {
    lighting_ = lighting;
    lights_.assign(lighting.lights.begin(), lighting.lights.end());
    lighting_.lights = lights_;
}

void UnitDrawer::set_map_light(MapLight light) {
    map_light_ = std::move(light);
    for (auto& e : entries_)
        if (e) e->lit = false;  // beim nächsten prepare neu abtasten
}

void UnitDrawer::clear_map_light() {
    map_light_ = MapLight{};
    for (auto& e : entries_)
        if (e) e->lit = false;
}

UnitDrawer::Entry* UnitDrawer::entry(UnitId id) {
    if (id == kNoUnit || id > entries_.size()) return nullptr;
    return entries_[id - 1].get();
}

const UnitDrawer::Entry* UnitDrawer::entry(UnitId id) const {
    return const_cast<UnitDrawer*>(this)->entry(id);
}

const TypeEntry* UnitDrawer::type_entry(TypeId t) const {
    if (t < 0 || static_cast<size_t>(t) >= types_.size()) return nullptr;
    return &types_[static_cast<size_t>(t)];
}

std::optional<BugholeDraw> UnitDrawer::bughole_draw(const Unit& u) const {
    if (u.type != kBugholeType || !bughole_state_) return std::nullopt;
    return bughole_state_(u);
}

std::string UnitDrawer::model_path(const Unit& u) const {
    if (!u.model.empty()) return u.model;
    if (u.type == kBugholeType) {
        // fn_43c3a0 legt das Modell erst beim Ausbruch (erupt_start_43afc0) bzw. für Käfige
        // (entries_reset_if_flags_43cfe0) an; vorher zeichnet ein Wanzenloch nichts.
        const std::optional<BugholeDraw> d = bughole_draw(u);
        if (d && d->phase != BugholePhase::None) return std::string(bughole_model(d->shape).model.path);
        return {};
    }
    if (const StructureModel* s = structure_model(u.type)) {
        // 0x47415a: Gesundheit <= 0 zeigt die zerstörte Fassung.
        if (!s->damaged.path.empty() && dying(u)) return std::string(s->damaged.path);
        // ABWEICHUNG: Wo der Klassencode per rand() unter Varianten wählt (Felsen, Trümmer, abgestellte Fahrzeuge,
        // Pilze; in den 25 Einsätzen nicht platziert), nimmt die Engine Variante 0, damit das Zeichnen den Zufall des
        // Einsatzes nicht verbraucht.
        return s->models.empty() ? std::string() : std::string(s->models.front().path);
    }
    const TypeEntry* t = type_entry(u.type);
    if (!t) return {};
    switch (anim_class(u.kind)) {
        case AnimClass::Soldier: {
            const std::optional<AnimsRule> rule = anims_rule(u.type, t->class_id);
            if (!rule) return std::string(figure_model(u.type).path);  // Klassen 0xe6 bis 0xe8, sonst leer
            bool female = false;
            if (attrs_) {
                const AttrRecord* rec = attrs_->find(rule->model_type);
                female = rec && (rec->flags & kAttrFemale) != 0;
            } else if (const TypeEntry* mt = type_entry(rule->model_type)) {
                female = ends_with_fem(mt->name);  // vermutet, nur ohne Attribute
            }
            return anims_model_path(*rule, types_, female);
        }
        case AnimClass::Bug: {
            const BugAnimTable* b = bug_anim_table(t->class_id);
            return b ? std::string(bug_model_path(*b, u.type)) : std::string();
        }
        case AnimClass::Object:
            break;
    }
    // Übrige Fahrzeuge, Kulisse, Objekte: Modell nur über Unit::model (feste Pfade im Klassencode bzw. Skript).
    return {};
}

float UnitDrawer::model_scale(const Unit& u) const {
    if (u.type == kNoType && !u.model.empty()) {
        // Felsen als reines Objekt (Trümmer): Maßstab der Klasse 0xbc (1.4), nicht 1.
        if (const StructureModel* rock = structure_model(kRockType))
            for (const ModelRef& m : rock->models)
                if (equal_nocase(m.path, u.model)) return rock->scale;
    }
    if (u.model.empty()) {
        if (u.type == kBugholeType) {
            const std::optional<BugholeDraw> d = bughole_draw(u);
            return d ? bughole_model(d->shape).scale : 1.0f;
        }
        if (const StructureModel* s = structure_model(u.type)) {
            if (!s->scale_by_size) return s->scale;
            const AttrRecord* rec = attrs_ ? attrs_->find(u.type) : nullptr;
            const float size = rec && rec->stats.size > 0.0f ? rec->stats.size : 1.0f;
            return size * s->scale;
        }
    }
    if (!attrs_) return 1.0f;
    const AttrRecord* rec = attrs_->find(u.type);
    if (!rec || !(rec->stats.size > 0.0f)) return 1.0f;
    float s = rec->stats.size;
    if (u.kind == UnitKind::Bug) {
        if (const TypeEntry* t = type_entry(u.type))
            if (const BugAnimTable* b = bug_anim_table(t->class_id)) s *= b->model_scale;
    }
    return s;
}

std::optional<NoModelReason> UnitDrawer::no_model_reason(const Unit& u) const {
    if (!u.model.empty()) return std::nullopt;
    if (!model_path(u).empty()) return std::nullopt;
    if (u.type == kBugholeType) return NoModelReason::BugholeState;
    if (const StructureWithoutModel* s = structure_without_model(u.type)) return s->reason;
    return std::nullopt;
}

gfx::ModelId UnitDrawer::load(std::string_view path, float scale, Diagnostics* diag) {
    // Schon geladen: dieselbe Kennung ohne Laden (spw_find_type_by_name_5456e0 in 0x5344a0).
    if (const gfx::ModelId id = models_.find(path); id != gfx::kNoModel) return id;
    ++loads_;
    Result<gfx::ModelId> r = models_.load(path, scale, diag);
    if (!r) {
        if (diag) diag->push_back(Diagnostic{0, "unitdraw.model", std::string(path) + ": " + r.error()});
        return gfx::kNoModel;
    }
    return *r;
}

void UnitDrawer::load_model(Entry& e, const Unit& u, Diagnostics* diag) {
    e.path = model_path(u);
    e.scale = model_scale(u);
    e.model = gfx::kNoModel;
    e.loaded = nullptr;
    e.load_failed = false;
    e.chosen = false;
    e.weapons_built = false;
    e.weapons.clear();
    e.parts.clear();
    e.player = anim::AnimationPlayer();
    // Regel der Spuren: nach dem Typ (Strukturen, Wanzenloch), sonst nach dem Modell (Käfig und andere Pfade der
    // Skripte).
    const StructureModel* s = u.model.empty() ? structure_model(u.type) : nullptr;
    e.rule = StructureAnims::None;
    e.damaged = false;
    e.lift = 0.0f;
    e.rotation = StructureRotation::UnitYaw;
    if (s) {
        e.rule = s->anims;
        e.damaged = !s->damaged.path.empty() && e.path == s->damaged.path;
        e.lift = s->lift;
        e.rotation = s->rotation;
    } else if (u.model.empty() && u.type == kBugholeType) {
        e.rule = StructureAnims::Bughole;
    } else {
        e.rule = model_anim_rule(e.path);
    }
    if (e.path.empty()) return;
    e.model = load(e.path, e.scale, diag);
    e.loaded = models_.get(e.model);
    if (e.loaded)
        e.player.set_model(&e.loaded->model);
    else
        e.load_failed = true;
    if (e.loaded && s && !e.damaged) build_parts(e, u, diag);
}

void UnitDrawer::build_parts(Entry& e, const Unit& u, Diagnostics* diag) {
    const StructureModel* s = structure_model(u.type);
    if (!s) return;
    for (const ModelRef& ref : s->parts) {
        const gfx::ModelId id = load(ref.path, e.scale, diag);
        const gfx::LoadedModel* lm = models_.get(id);
        if (!lm || lm->model.levels.empty()) continue;
        Entry::Part p;
        p.model = id;
        p.loaded = lm;
        p.rest = render::rest_pose(lm->model);
        e.parts.push_back(std::move(p));
    }
}

void UnitDrawer::build_weapons(Entry& e, const Unit& u, Diagnostics* diag) {
    e.weapons.clear();
    e.weapons_built = true;
    e.weapon_type = u.weapons[0].type;
    e.group = 0;
    if (e.cls != AnimClass::Soldier) return;
    const TypeEntry* holder = type_entry(u.type);
    const TypeEntry* weapon = type_entry(e.weapon_type);
    e.group = soldier_anim_group(u.type, weapon);
    if (!holder || !weapon || weapon->model.empty() || !e.loaded) return;
    const int32_t rank = attrs_ ? (*attrs_)[e.weapon_type].rank : 0;
    const uint32_t bits = common_mount_bits(*holder, *weapon);
    struct Part {
        WeaponHand hand;
        std::string_view point;
    };
    std::vector<Part> parts;
    if (bits == 8) {
        parts = {{WeaponHand::Left, kWeaponPointLeft}, {WeaponHand::Right, kWeaponPointRight}};
    } else {
        parts = {{WeaponHand::Single, kWeaponPointSingle}};
    }
    // Punkt der Waffe: Name des Tragepunkts (bit_table_entry_49b7d0), bei zwei Waffen die Bits 8 (0x42d7d0).
    const std::string_view child_point = hardpoint_name(bits == 8 ? 8u : bits);
    for (const Part& part : parts) {
        const std::string path = mission_weapon_path(*holder, *weapon, rank, part.hand);
        if (path.empty()) continue;
        const gfx::ModelId id = load(path, e.scale, diag);
        const gfx::LoadedModel* lm = models_.get(id);
        if (!lm || lm->model.levels.empty()) continue;
        Entry::Weapon w;
        w.model = id;
        w.loaded = lm;
        w.point = std::string(part.point);
        w.parent_node = anim::attach_point(e.loaded->model, part.point);
        w.rest = render::rest_pose(lm->model);
        const int child = anim::attach_point(lm->model, child_point);
        w.child_inv = child >= 0 && static_cast<size_t>(child) < w.rest.size()
                          ? inverse(w.rest[static_cast<size_t>(child)])
                          : mat4::identity();
        if (w.parent_node < 0 && diag)
            diag->push_back(Diagnostic{0, "unitdraw.weapon", e.path + ": kein Anhängepunkt " + w.point});
        e.weapons.push_back(std::move(w));
    }
}

void UnitDrawer::sample_colour(Entry& e, const Unit& u, bool approach) {
    if (!map_light_.ground) return;
    // Objekte tastet das Original nicht ab: Farbe der Welt (Kopf "Seit Welle 10"), ohne Tabelle die feste.
    e.world_colour = u.kind == UnitKind::Object && map_light_.scene;
    if (u.kind == UnitKind::Object) {
        if (map_light_.scene) e.colour = map_light_.scene->object_colour;
        e.lit = map_light_.scene != nullptr;
        return;
    }
    // Punkt +0xc0 plus Lage +0x18: Mitte der Hüllkugel in der Welt, Radius +0xcc (object_sample_rgb_4970c0).
    vec3 centre = u.position;
    float radius = 0.0f;
    if (e.loaded) {
        centre = u.position + vec3{0.0f, 0.0f, e.lift} + e.loaded->model.extent;
        radius = e.loaded->model.radius;
        if (e.rotation == StructureRotation::UnitYaw)
            centre = transform_point(unit_model_to_world(u.position + vec3{0.0f, 0.0f, e.lift}, u.yaw),
                                     e.loaded->model.extent);
    }
    const std::optional<uint32_t> ground = map_light_.ground(centre, radius);
    if (!ground) {
        // terrain_color_at_545150 ohne Treffer: die Farbe bleibt (bzw. die Grundfarbe aus set_lighting).
        // ABWEICHUNG: Das Original mittelt dann die Farben der Kartenobjekte im Radius (0x549800); nicht nachgebildet.
        if (!e.lit) e.colour = vec3{lighting_.ambient.x, lighting_.ambient.y, lighting_.ambient.z};
        e.lit = true;
        return;
    }
    if (!approach || !e.lit) {
        e.colour = map_light_sample(*ground, map_light_.offset);
    } else {
        e.colour = map_light_approach(e.colour, map_light_target(*ground, map_light_.offset), kMapLightStep);
    }
    e.lit = true;
}

void UnitDrawer::prepare(const UnitList& units, Diagnostics* diag) {
    std::vector<bool> seen(entries_.size(), false);
    units.for_each([&](const Unit& u) {
        if (u.id == kNoUnit) return;
        if (u.id > entries_.size()) {
            entries_.resize(u.id);
            seen.resize(u.id, false);
        }
        seen[u.id - 1] = true;
        std::unique_ptr<Entry>& slot = entries_[u.id - 1];
        if (!slot) {
            slot = std::make_unique<Entry>();
            slot->id = u.id;
        }
        Entry& e = *slot;
        e.label = u.label;
        e.type = u.type;
        e.cls = anim_class(u.kind);
        e.bug = nullptr;
        if (e.cls == AnimClass::Bug) {
            if (const TypeEntry* t = type_entry(u.type)) e.bug = bug_anim_table(t->class_id);
        }
        // Modell neu, wenn sich der Pfad geändert hat oder der Eintrag der Bibliothek nicht mehr gilt.
        const std::string path = model_path(u);
        if (path != e.path || (e.model != gfx::kNoModel && models_.get(e.model) != e.loaded) ||
            (!e.loaded && !path.empty() && !e.load_failed)) {
            load_model(e, u, diag);
            e.lit = false;
        }
        e.reason = e.path.empty() ? no_model_reason(u) : std::nullopt;
        if (e.rule == StructureAnims::Bughole && !e.chosen) e.bughole = bughole_draw(u);
        if (!e.weapons_built || e.weapon_type != u.weapons[0].type) {
            build_weapons(e, u, diag);
            e.chosen = false;  // Gruppe der Namensliste kann sich geändert haben (0x422f10)
        }
        if (!e.lit) sample_colour(e, u, false);
    });
    // Abgleich: entfernte Einheiten geben ihren Spieler frei.
    for (size_t i = 0; i < entries_.size(); ++i)
        if (entries_[i] && !seen[i]) entries_[i].reset();
}

void UnitDrawer::forget(UnitId id) {
    if (id != kNoUnit && id <= entries_.size()) entries_[id - 1].reset();
}

void UnitDrawer::clear() {
    entries_.clear();
    last_stats_ = {};
    missing_.clear();
    without_.clear();
}

size_t UnitDrawer::players() const {
    size_t n = 0;
    for (const auto& e : entries_)
        if (e && e->loaded) ++n;
    return n;
}

void UnitDrawer::choose(Entry& e, const Unit& u, uint64_t tick) {
    const float speed = length(u.velocity);
    const assets::PdoModel& model = e.loaded->model;
    AnimChoice c;
    if (e.rule == StructureAnims::Bughole) {
        c = bughole_anim(e.bughole ? e.bughole->phase : BugholePhase::Closed);
    } else if (e.rule != StructureAnims::None) {
        c = structure_anim(e.rule, u.anim, u.anim_since_tick > 0, e.damaged);
    } else {
        switch (e.cls) {
            case AnimClass::Soldier:
                c = soldier_anim(u.anim, u.behaviour, e.group, speed, [&model](std::string_view n) {
                    for (const assets::PdoAnimation& a : model.animations)
                        if (equal_nocase(a.name, n)) return true;
                    return false;
                });
                break;
            case AnimClass::Bug:
                c = e.bug ? bug_anim(*e.bug, u.anim, speed) : object_anim(u.anim);
                break;
            case AnimClass::Object:
                c = object_anim(u.anim);
                break;
        }
    }
    if (c.model_index >= 0) {
        const size_t n = model.animations.size();
        const int index = n == 0 ? -1 : static_cast<size_t>(c.model_index) < n ? c.model_index : 0;
        e.player.play(index, c.speed, c.mode);
    } else if (c.name.empty() || !e.player.play(std::string_view(c.name), c.speed, c.mode)) {
        // Das Modell hat die Animation nicht (Platz -1 im Original): Ruhelage.
        e.player.play(-1, c.speed, c.mode);
    }
    if (c.start_at_end && e.player.length() > 0.0f) {
        // Dead: gleich auf der Länge stehen, ohne Überblendung aus Zeit 0. Ein Schritt über die ganze Länge unter
        // einer anderen Tick-Nummer, danach speichert der Tick unten "vorher" und "nachher" gleich (Interpolated).
        FrameTime jump;
        jump.seconds_avg = static_cast<double>(e.player.length()) / anim::kTicksPerSecond + 1.0;
        e.player.tick(jump, tick - 1);
    }
    e.choice = std::move(c);
    e.anim = u.anim;
    e.since = u.anim_since_tick;
    e.chosen = true;
}

void UnitDrawer::tick(const UnitList& units, const FrameTime& time, uint64_t tick) {
    units.for_each([&](const Unit& u) {
        Entry* e = entry(u.id);
        if (!e) return;
        // Licht der Karte: Soldaten und Bugs gleichen ihre Farbe je Tick an (obj_fade_497250 aus
        // ramp_timer_update_42a420 bzw. orient_and_glow_4340e0); Strukturen behalten die Farbe vom Anlegen.
        if (map_light_.ground && (e->cls == AnimClass::Soldier || e->cls == AnimClass::Bug)) sample_colour(*e, u, true);
        if (!e->loaded) return;
        bool restart = !e->chosen || e->anim != u.anim || e->since != u.anim_since_tick;
        if (e->rule == StructureAnims::Bughole) {
            const std::optional<BugholeDraw> d = bughole_draw(u);
            const BugholePhase was = e->bughole ? e->bughole->phase : BugholePhase::Closed;
            const BugholePhase now = d ? d->phase : BugholePhase::Closed;
            e->bughole = d;
            // Nach dem Ausbruch geht das Loch in Zustand 2, das Bild bleibt am Ende von "bugholeopen" stehen
            // (event_bug_spawn_439550 startet keine Spur); nur Open ohne Ausbruch zeigt "close".
            if (now != was && !(was == BugholePhase::Erupting && now == BugholePhase::Open))
                restart = true;
            else if (e->chosen)
                restart = false;  // UnitAnim gilt für Wanzenlöcher nicht
        }
        if (restart) {
            choose(*e, u, tick);
        } else if (e->rule == StructureAnims::None && (u.anim == UnitAnim::Walk || u.anim == UnitAnim::Run) &&
                   e->player.speed() > 0.0f) {
            // Tempo der Bewegung je Tick aus der Geschwindigkeit (0x4216cc, 0x4500b7).
            const float speed = length(u.velocity);
            float s = e->choice.speed;
            if (e->cls == AnimClass::Soldier)
                s = soldier_anim(u.anim, u.behaviour, e->group, speed).speed;
            else if (e->bug)
                s = bug_anim(*e->bug, u.anim, speed).speed;
            e->player.set_speed(s);
        }
        e->player.tick(time, tick);
    });
}

void UnitDrawer::draw(const UnitList& units, render::SceneSink& sink, const world::CameraView& view,
                      const DrawTime& time, UnitDrawStats* stats) {
    UnitDrawStats st;
    missing_.clear();
    without_.clear();
    render::MeshDrawParams params;
    params.world_to_view = view.world_to_view;
    params.terms = render::derive_terms(view.view);
    params.lighting = lighting_;
    params.texture_alpha = texture_alpha_;
    const uint32_t full_mask = view.frustum.full_mask();
    if (const LevelSceneLight* l = map_light_.scene) {
        // Sonne der Welt für jedes Modell (Kopf "Seit Welle 10"): Richtung zur Sonne im Sichtraum.
        params.lighting.back_direction = transform_dir(view.world_to_view, normalize(l->sun_position));
        params.lighting.back_colour = l->sun_colour;
    }

    units.for_each([&](const Unit& u) {
        ++st.units;
        Entry* e = entry(u.id);
        if (e) e->drawn = false;
        if (u.has(UnitHidden)) {
            ++st.hidden;
            return;
        }
        if (!e || !e->loaded || e->loaded->model.levels.empty()) {
            const std::optional<NoModelReason> reason = e ? e->reason : std::nullopt;
            if (reason) {
                ++st.no_own_model;
                count_type(without_, u.type, reason);
            } else {
                ++st.no_model;
                count_type(missing_, u.type, std::nullopt);
            }
            return;
        }
        const assets::PdoModel& model = e->loaded->model;
        const vec3 pos = u.draw_position.at(time) + vec3{0.0f, 0.0f, e->lift};
        const float yaw = u.draw_yaw.at(time).rad;
        const mat4 to_world =
            e->rotation == StructureRotation::None ? mat4::translate(pos) : unit_model_to_world(pos, yaw);

        // Sichtprüfung über die Hüllkugel des Modells (Kopf +0x38 Mitte, +0x34 Radius).
        uint32_t mask = full_mask;
        const world::Sphere sphere{transform_point(to_world, model.extent), model.radius};
        if (!view.frustum.test_sphere(sphere, mask)) {
            ++st.culled;
            return;
        }

        const vec3 d = view.eye - pos;
        e->level = unit_lod_level(dot(d, d), model.levels.size());
        const assets::PdoLevel& level = model.levels[e->level];
        e->player.pose_at(time, models_.key_pools(), e->level, pose_);

        params.model_to_world = to_world;
        params.clip_mask = mask;
        params.lighting.ambient = lighting_.ambient;
        if (map_light_.ground && e->lit)
            params.lighting.ambient = vec4{e->colour.x, e->colour.y, e->colour.z, lighting_.ambient.w};
        const render::MeshDrawStats ms =
            render::draw_mesh(sink, level, pose_.nodes, e->loaded->material_textures, params);
        st.polygons += ms.submitted;
        st.rejected += ms.rejected;
        st.nodes_hidden += ms.nodes_hidden;
        st.nodes_faded += ms.nodes_faded;
        ++st.drawn;
        e->drawn = true;

        // Weitere Teile an derselben Lage (Twin80), Ruhelage, Detailstufe nach demselben Abstand.
        for (const Entry::Part& p : e->parts) {
            const assets::PdoModel& pm = p.loaded->model;
            const uint32_t pl = unit_lod_level(dot(d, d), pm.levels.size());
            render::MeshDrawParams pp = params;
            pp.clip_mask = full_mask;
            const render::MeshDrawStats ps =
                render::draw_mesh(sink, pm.levels[pl], p.rest, p.loaded->material_textures, pp);
            st.polygons += ps.submitted;
            st.rejected += ps.rejected;
            ++st.parts;
        }

        // Waffen: Punkt H1..H4 der Waffe auf den Anhängepunkt des Trägers (Grundfarbe des Trägers).
        for (const Entry::Weapon& w : e->weapons) {
            if (w.parent_node < 0 || static_cast<size_t>(w.parent_node) >= pose_.nodes.size()) continue;
            const mat4 w_world = to_world * pose_.nodes[static_cast<size_t>(w.parent_node)] * w.child_inv;
            render::MeshDrawParams wp = params;
            wp.model_to_world = w_world;
            wp.clip_mask = full_mask;
            // ABWEICHUNG: Die Waffe zeichnet ihre Ruhelage; ihre eigene Animation (eine je Modell) läuft nicht.
            const render::MeshDrawStats ws =
                render::draw_mesh(sink, w.loaded->model.levels[0], w.rest, w.loaded->material_textures, wp);
            st.polygons += ws.submitted;
            st.rejected += ws.rejected;
            ++st.weapons;
        }

        // Auswahlmarkierung (ABWEICHUNG, siehe kSelectionColour).
        if (markers_ && u.selected()) {
            const vec3 base = u.draw_position.at(time);
            const float r0 = std::max(u.radius, 0.3f);
            const float r1 = r0 + kSelectionWidth;
            const vec3 c = base + vec3{0.0f, 0.0f, kSelectionLift};
            for (int k = 0; k < kSelectionSegments; ++k) {
                const float a0 = 2.0f * kPi * static_cast<float>(k) / kSelectionSegments;
                const float a1 = 2.0f * kPi * static_cast<float>(k + 1) / kSelectionSegments;
                const vec3 pts[4] = {c + vec3{std::cos(a0) * r0, std::sin(a0) * r0, 0.0f},
                                     c + vec3{std::cos(a0) * r1, std::sin(a0) * r1, 0.0f},
                                     c + vec3{std::cos(a1) * r1, std::sin(a1) * r1, 0.0f},
                                     c + vec3{std::cos(a1) * r0, std::sin(a1) * r0, 0.0f}};
                render::PolyVertex v[4];
                for (int i = 0; i < 4; ++i) {
                    v[i].pos = transform_point(view.world_to_view, pts[i]);
                    v[i].colour = kSelectionColour;
                }
                if (sink.submit_polygon(render::PolyKind::WorldNoFog, v, render::kNoTexture, full_mask))
                    ++st.polygons;
                else
                    ++st.rejected;
            }
            ++st.markers;
        }
    });
    const auto by_type = [](const UnitTypeCount& a, const UnitTypeCount& b) { return a.type < b.type; };
    std::sort(missing_.begin(), missing_.end(), by_type);
    std::sort(without_.begin(), without_.end(), by_type);
    last_stats_ = st;
    if (stats) *stats = st;
}

// ---------------------------------------------------------------- Abfragen und Debug

std::optional<UnitDrawInfo> UnitDrawer::info(UnitId id) const {
    const Entry* e = entry(id);
    if (!e) return std::nullopt;
    UnitDrawInfo i;
    i.id = e->id;
    i.label = e->label;
    i.model = e->path;
    i.loaded = e->loaded != nullptr;
    i.anim_class = e->cls;
    i.anim = e->anim;
    i.animation_index = e->player.animation();
    if (e->loaded && i.animation_index >= 0 &&
        static_cast<size_t>(i.animation_index) < e->loaded->model.animations.size())
        i.animation = e->loaded->model.animations[static_cast<size_t>(i.animation_index)].name;
    i.table_index = e->choice.index;
    i.group = e->group;
    i.time = e->player.time();
    i.length = e->player.length();
    i.speed = e->player.speed();
    i.mode = e->player.mode();
    i.level = e->level;
    i.weapons = e->weapons.size();
    i.drawn = e->drawn;
    i.rule = e->rule;
    i.damaged = e->damaged;
    i.parts = e->parts.size();
    i.reason = e->reason;
    i.bughole = e->bughole;
    i.lit = e->lit && static_cast<bool>(map_light_.ground);
    i.world_colour = i.lit && e->world_colour;
    i.colour = i.lit ? e->colour : vec3{lighting_.ambient.x, lighting_.ambient.y, lighting_.ambient.z};
    return i;
}

std::vector<UnitDrawInfo> UnitDrawer::infos() const {
    std::vector<UnitDrawInfo> out;
    for (const auto& e : entries_)
        if (e) out.push_back(*info(e->id));
    return out;
}

void UnitDrawer::debug_lines(debug::Output& out) const {
    const UnitDrawStats& s = last_stats_;
    out.print("einheiten: %u", s.units);
    out.print("gezeichnet: %u", s.drawn);
    out.print("verworfen: %u", s.culled);
    out.print("versteckt: %u", s.hidden);
    out.print("ohne_modell: %u", s.no_model);
    out.print("polygone: %u", s.polygons);
    out.print("abgelehnt: %u", s.rejected);
    out.print("waffen: %u", s.weapons);
    out.print("markierungen: %u", s.markers);
    out.print("spieler: %zu", players());
    // Seit Welle 7.
    out.print("ohne_eigenes_modell: %u", s.no_own_model);
    out.print("teile: %u", s.parts);
    if (map_light_.ground) {
        std::string sun;
        if (const LevelSceneLight* l = map_light_.scene) {
            const vec3 dir = normalize(l->sun_position);
            char text[128];
            std::snprintf(text, sizeof text, " objekte=%.0f,%.0f,%.0f sonne=%.0f,%.0f,%.0f richtung=%.2f,%.2f,%.2f",
                          l->object_colour.x, l->object_colour.y, l->object_colour.z, l->sun_colour.x, l->sun_colour.y,
                          l->sun_colour.z, dir.x, dir.y, dir.z);
            sun = text;
        }
        out.print("licht: karte versatz=%.0f,%.0f,%.0f lichter=%zu%s", static_cast<double>(map_light_.offset.x),
                  static_cast<double>(map_light_.offset.y), static_cast<double>(map_light_.offset.z), lights_.size(),
                  sun.c_str());
    } else {
        out.print("licht: fest grund=%.0f,%.0f,%.0f lichter=%zu", static_cast<double>(lighting_.ambient.x),
                  static_cast<double>(lighting_.ambient.y), static_cast<double>(lighting_.ambient.z), lights_.size());
    }
    const auto type_name = [this](TypeId t) {
        const TypeEntry* te = type_entry(t);
        return te ? std::string(te->name) : std::string("-");
    };
    for (const UnitTypeCount& c : missing_)
        out.print("ohne_modell_typ %d %s: %u", c.type, type_name(c.type).c_str(), c.count);
    for (const UnitTypeCount& c : without_) {
        std::string why = c.reason ? std::string(no_model_reason_name(*c.reason)) : std::string("-");
        if (const StructureWithoutModel* w = structure_without_model(c.type); w && !w->map_object.empty())
            why += " " + std::string(w->map_object);
        out.print("ohne_eigenes_modell_typ %d %s: %u grund=%s", c.type, type_name(c.type).c_str(), c.count,
                  why.c_str());
    }
    for (const UnitDrawInfo& i : infos()) {
        const std::string model(file_name(i.model));
        std::string extra;
        if (i.rule != StructureAnims::None) extra += " regel=" + std::string(structure_anims_name(i.rule));
        if (i.damaged) extra += " zerstört";
        if (i.bughole)
            extra += " loch=" + std::string(bughole_shape_name(i.bughole->shape)) + "/" +
                     std::string(bughole_phase_name(i.bughole->phase));
        if (i.reason) extra += " ohne_eigenes_modell=" + std::string(no_model_reason_name(*i.reason));
        char colour[64];
        std::snprintf(colour, sizeof colour, " farbe=%.0f,%.0f,%.0f%s", static_cast<double>(i.colour.x),
                      static_cast<double>(i.colour.y), static_cast<double>(i.colour.z),
                      i.world_colour ? "(welt)" : (i.lit ? "" : "(fest)"));
        extra += colour;
        out.print(
            "einheit %u: label=%s modell=%s anim=%s animation=%s(%d) zeit=%.0f/%.0f tempo=%.3f %s stufe=%u "
            "waffen=%zu gezeichnet=%s%s",
            i.id, i.label.empty() ? "-" : i.label.c_str(), model.empty() ? "-" : model.c_str(),
            std::string(unit_anim_name(i.anim)).c_str(), i.animation.empty() ? "-" : i.animation.c_str(),
            i.animation_index, static_cast<double>(i.time), static_cast<double>(i.length), static_cast<double>(i.speed),
            i.mode == anim::EndMode::Hold ? "halt" : "schleife", i.level, i.weapons, i.drawn ? "ja" : "nein",
            extra.c_str());
    }
}

void UnitDrawer::register_debug(debug::Registry& registry) {
    debug_reg_ = debug::Registration(
        registry, registry.add("unitdraw",
                               "unitdraw: Einheiten im Bild (Zählung des letzten Bildes, Typen ohne Modell mit Grund, "
                               "Licht, je Einheit Modell, Animation, Regel der Strukturen, Grundfarbe)",
                               [this](const debug::Args&, debug::Output& out) {
                                   debug_lines(out);
                                   return debug::Outcome::done();
                               }));
}

}  // namespace restta::game::units
