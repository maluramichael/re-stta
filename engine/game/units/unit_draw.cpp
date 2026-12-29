// Laufzeiteinheiten zeichnen (Belege im Kopf von unit_draw.h).
#include "game/units/unit_draw.h"

#include "game/turrets.h"

#include "game/units/model_names.h"
#include "game/units/unit_draw_state.h"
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

bool dying(const Unit& u) {
    return !u.alive() || u.anim == UnitAnim::Die || u.anim == UnitAnim::Dead;
}

}  // namespace

// freie Funktionen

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

UnitDrawer::UnitDrawer(gfx::ModelLibrary& models, std::span<const TypeEntry> types, bool debug_commands)
    : models_(models), types_(types) {
    if (debug::Registry* r = debug_commands ? debug::active() : nullptr) register_debug(*r);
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
    if (id == kNoUnit || id > entries_.size()) return nullptr;
    return entries_[id - 1].get();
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

std::string UnitDrawer::shown_path(const Unit& u) const {
    if (u.kind == UnitKind::Bug && u.model.empty() && dying(u)) {
        const TypeEntry* t = type_entry(u.type);
        const BugAnimTable* b = t ? bug_anim_table(t->class_id) : nullptr;
        if (b && !b->model_dead.empty()) return std::string(b->model_dead);
    }
    return model_path(u);
}

float UnitDrawer::model_scale(const Unit& u) const {
    if (u.type == kNoType && !u.model.empty()) {
        // Felsen als reines Objekt (Trümmer): Maßstab der Klasse 0xbc (1.4), nicht 1.
        if (const StructureModel* rock = structure_model(kRockType))
            for (const ModelRef& m : rock->models)
                if (equal_nocase(m.path, u.model)) return rock->scale;
    }
    if (u.model.empty()) {
        if (const std::optional<float> s = modelless_scale(u)) return *s;
    }
    return attr_scale(u);
}

// Wanzenlöcher und Strukturen nach ihrer Tabelle; leer für die übrigen Typen.
std::optional<float> UnitDrawer::modelless_scale(const Unit& u) const {
    if (u.type == kBugholeType) {
        const std::optional<BugholeDraw> d = bughole_draw(u);
        return d ? bughole_model(d->shape).scale : 1.0f;
    }
    const StructureModel* s = structure_model(u.type);
    if (!s) return std::nullopt;
    if (!s->scale_by_size) return s->scale;
    const AttrRecord* rec = attrs_ ? attrs_->find(u.type) : nullptr;
    const float size = rec && rec->stats.size > 0.0f ? rec->stats.size : 1.0f;
    return size * s->scale;
}

// SIZE der Attributzeile, bei Bugs mal dem Maßstab der Klasse; 1 ohne Attribute.
float UnitDrawer::attr_scale(const Unit& u) const {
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
    e.path = shown_path(u);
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

void UnitDrawer::sample_colour(Entry& e, const Unit& u, ColourMode mode) {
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
    if (mode != ColourMode::Approach || !e.lit) {
        e.colour = map_light_sample(*ground, map_light_.offset);
    } else {
        e.colour = map_light_approach(e.colour, map_light_target(*ground, map_light_.offset), kMapLightStep);
    }
    e.lit = true;
}

void UnitDrawer::refresh(Entry& e, const Unit& u, Diagnostics* diag) {
    e.label = u.label;
    e.type = u.type;
    e.cls = anim_class(u.kind);
    e.bug = nullptr;
    if (e.cls == AnimClass::Bug) {
        if (const TypeEntry* t = type_entry(u.type)) e.bug = bug_anim_table(t->class_id);
    }
    // Modell neu, wenn sich der Pfad geändert hat oder der Eintrag der Bibliothek nicht mehr gilt.
    const std::string path = shown_path(u);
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
    if (!e.lit) sample_colour(e, u, ColourMode::Sample);
}

void UnitDrawer::prepare(const UnitList& units, Diagnostics* diag) {
    std::vector<bool> seen(entries_.size(), false);
    units.for_each([&](const Unit& u) {
        if (u.id == kNoUnit) return;
        if (u.id > entries_.size()) {
            entries_.resize(u.id);
            seen.resize(u.id);  // neue Plätze false
        }
        seen[u.id - 1] = true;
        std::unique_ptr<Entry>& slot = entries_[u.id - 1];
        if (!slot) {
            slot = std::make_unique<Entry>();
            slot->id = u.id;
        }
        refresh(*slot, u, diag);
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

bool UnitDrawer::shows_dead_model(const Entry& e) {
    return e.bug && !e.bug->model_dead.empty() && e.path == e.bug->model_dead;
}

AnimChoice UnitDrawer::anim_choice(const Entry& e, const Unit& u) {
    const float speed = length(u.velocity);
    const assets::PdoModel& model = e.loaded->model;
    if (e.rule == StructureAnims::Bughole) return bughole_anim(e.bughole ? e.bughole->phase : BugholePhase::Closed);
    if (e.rule != StructureAnims::None) return structure_anim(e.rule, u.anim, u.anim_since_tick > 0, e.damaged);
    switch (e.cls) {
        case AnimClass::Soldier:
            return soldier_anim({u.anim, u.behaviour, e.group, speed}, [&model](std::string_view n) {
                for (const assets::PdoAnimation& a : model.animations)
                    if (equal_nocase(a.name, n)) return true;
                return false;
            });
        case AnimClass::Bug:
            if (shows_dead_model(e)) {
                AnimChoice c;
                c.name = "die";
                c.mode = anim::EndMode::Hold;
                c.start_at_end = u.anim == UnitAnim::Dead;
                return c;
            }
            return e.bug ? bug_anim(*e.bug, u.anim, speed) : object_anim(u.anim);
        case AnimClass::Object:
            return object_anim(u.anim);
    }
    return AnimChoice{};
}

void UnitDrawer::choose(Entry& e, const Unit& u, uint64_t tick) {
    AnimChoice c = anim_choice(e, u);
    if (e.chosen && shows_dead_model(e)) {
        // The clip is longer than the time until Dead: it runs on to its end.
        e.anim = u.anim;
        e.since = u.anim_since_tick;
        return;
    }
    const assets::PdoModel& model = e.loaded->model;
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

// Wanzenloch: Zustand übernehmen; Neustart bei Zustandswechsel, sonst nur vor der ersten Wahl.
bool UnitDrawer::bughole_restart(Entry& e, const Unit& u, bool restart) const {
    const std::optional<BugholeDraw> d = bughole_draw(u);
    const BugholePhase was = e.bughole ? e.bughole->phase : BugholePhase::Closed;
    const BugholePhase now = d ? d->phase : BugholePhase::Closed;
    e.bughole = d;
    // Nach dem Ausbruch geht das Loch in Zustand 2, das Bild bleibt am Ende von "bugholeopen" stehen
    // (event_bug_spawn_439550 startet keine Spur); nur Open ohne Ausbruch zeigt "close".
    if (now != was && (was != BugholePhase::Erupting || now != BugholePhase::Open)) return true;
    if (e.chosen) return false;  // UnitAnim gilt für Wanzenlöcher nicht
    return restart;
}

// Tempo der Bewegung je Tick aus der Geschwindigkeit (0x4216cc, 0x4500b7).
void UnitDrawer::follow_speed(Entry& e, const Unit& u) {
    const float speed = length(u.velocity);
    float s = e.choice.speed;
    if (e.cls == AnimClass::Soldier)
        s = soldier_anim({u.anim, u.behaviour, e.group, speed}).speed;
    else if (e.bug)
        s = bug_anim(*e.bug, u.anim, speed).speed;
    e.player.set_speed(s);
}

void UnitDrawer::tick_unit(Entry& e, const Unit& u, const FrameTime& time, uint64_t tick) {
    // Licht der Karte: Soldaten und Bugs gleichen ihre Farbe je Tick an (obj_fade_497250 aus
    // ramp_timer_update_42a420 bzw. orient_and_glow_4340e0); Strukturen behalten die Farbe vom Anlegen.
    if (map_light_.ground && (e.cls == AnimClass::Soldier || e.cls == AnimClass::Bug))
        sample_colour(e, u, ColourMode::Approach);
    if (!e.loaded) return;
    bool restart = !e.chosen || e.anim != u.anim || e.since != u.anim_since_tick;
    if (e.rule == StructureAnims::Bughole) restart = bughole_restart(e, u, restart);
    if (restart) {
        choose(e, u, tick);
    } else if (e.rule == StructureAnims::None && (u.anim == UnitAnim::Walk || u.anim == UnitAnim::Run) &&
               e.player.speed() > 0.0f) {
        follow_speed(e, u);
    }
    e.player.tick(time, tick);
}

void UnitDrawer::tick(const UnitList& units, const FrameTime& time, uint64_t tick) {
    units.for_each([&](const Unit& u) {
        if (Entry* e = entry(u.id)) tick_unit(*e, u, time, tick);
    });
}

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

}  // namespace restta::game::units
