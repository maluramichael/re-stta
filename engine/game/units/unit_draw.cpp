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

}  // namespace

// ---------------------------------------------------------------- freie Funktionen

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
        mat4 child_inv;     // Kehrmatrix des Punkts H1..H4 in der Ruhelage der Waffe
        std::vector<mat4> rest;
    };
    bool load_failed = false;  // Laden gescheitert; erst ein neuer Pfad versucht es wieder
    bool weapons_built = false;
    TypeId weapon_type = kNoType;
    std::vector<Weapon> weapons;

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

UnitDrawer::Entry* UnitDrawer::entry(UnitId id) {
    if (id == kNoUnit || id > entries_.size()) return nullptr;
    return entries_[id - 1].get();
}

const UnitDrawer::Entry* UnitDrawer::entry(UnitId id) const { return const_cast<UnitDrawer*>(this)->entry(id); }

const TypeEntry* UnitDrawer::type_entry(TypeId t) const {
    if (t < 0 || static_cast<size_t>(t) >= types_.size()) return nullptr;
    return &types_[static_cast<size_t>(t)];
}

std::string UnitDrawer::model_path(const Unit& u) const {
    if (!u.model.empty()) return u.model;
    const TypeEntry* t = type_entry(u.type);
    if (!t) return {};
    switch (anim_class(u.kind)) {
        case AnimClass::Soldier: {
            const std::optional<AnimsRule> rule = anims_rule(u.type, t->class_id);
            if (!rule) return {};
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
        case AnimClass::Object: break;
    }
    // Fahrzeuge, Kulisse, Objekte: Modell nur über Unit::model (feste Pfade im Klassencode bzw. Skript).
    return {};
}

float UnitDrawer::model_scale(const Unit& u) const {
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
    e.player = anim::AnimationPlayer();
    if (e.path.empty()) return;
    e.model = load(e.path, e.scale, diag);
    e.loaded = models_.get(e.model);
    if (e.loaded) e.player.set_model(&e.loaded->model);
    else e.load_failed = true;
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
        w.child_inv = child >= 0 && static_cast<size_t>(child) < w.rest.size() ? inverse(w.rest[static_cast<size_t>(child)])
                                                                               : mat4::identity();
        if (w.parent_node < 0 && diag)
            diag->push_back(Diagnostic{0, "unitdraw.weapon", e.path + ": kein Anhängepunkt " + w.point});
        e.weapons.push_back(std::move(w));
    }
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
        }
        if (!e.weapons_built || e.weapon_type != u.weapons[0].type) {
            build_weapons(e, u, diag);
            e.chosen = false;  // Gruppe der Namensliste kann sich geändert haben (0x422f10)
        }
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
        if (!e || !e->loaded) return;
        if (!e->chosen || e->anim != u.anim || e->since != u.anim_since_tick) {
            choose(*e, u, tick);
        } else if ((u.anim == UnitAnim::Walk || u.anim == UnitAnim::Run) && e->player.speed() > 0.0f) {
            // Tempo der Bewegung je Tick aus der Geschwindigkeit (0x4216cc, 0x4500b7).
            const float speed = length(u.velocity);
            float s = e->choice.speed;
            if (e->cls == AnimClass::Soldier) s = soldier_anim(u.anim, u.behaviour, e->group, speed).speed;
            else if (e->bug) s = bug_anim(*e->bug, u.anim, speed).speed;
            e->player.set_speed(s);
        }
        e->player.tick(time, tick);
    });
}

void UnitDrawer::draw(const UnitList& units, render::SceneSink& sink, const world::CameraView& view,
                      const DrawTime& time, UnitDrawStats* stats) {
    UnitDrawStats st;
    render::MeshDrawParams params;
    params.world_to_view = view.world_to_view;
    params.terms = render::derive_terms(view.view);
    params.lighting = lighting_;
    params.texture_alpha = texture_alpha_;
    const uint32_t full_mask = view.frustum.full_mask();

    units.for_each([&](const Unit& u) {
        ++st.units;
        Entry* e = entry(u.id);
        if (e) e->drawn = false;
        if (u.has(UnitHidden)) {
            ++st.hidden;
            return;
        }
        if (!e || !e->loaded || e->loaded->model.levels.empty()) {
            ++st.no_model;
            return;
        }
        const assets::PdoModel& model = e->loaded->model;
        const vec3 pos = u.draw_position.at(time);
        const float yaw = u.draw_yaw.at(time).rad;
        const mat4 to_world = unit_model_to_world(pos, yaw);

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
        const render::MeshDrawStats ms = render::draw_mesh(sink, level, pose_.nodes, e->loaded->material_textures, params);
        st.polygons += ms.submitted;
        st.rejected += ms.rejected;
        st.nodes_hidden += ms.nodes_hidden;
        st.nodes_faded += ms.nodes_faded;
        ++st.drawn;
        e->drawn = true;

        // Waffen: Punkt H1..H4 der Waffe auf den Anhängepunkt des Trägers.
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
            const float r0 = std::max(u.radius, 0.3f);
            const float r1 = r0 + kSelectionWidth;
            const vec3 c = pos + vec3{0.0f, 0.0f, kSelectionLift};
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
                if (sink.submit_polygon(render::PolyKind::WorldNoFog, v, render::kNoTexture, full_mask)) ++st.polygons;
                else ++st.rejected;
            }
            ++st.markers;
        }
    });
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
    for (const UnitDrawInfo& i : infos()) {
        const std::string model(file_name(i.model));
        out.print("einheit %u: label=%s modell=%s anim=%s animation=%s(%d) zeit=%.0f/%.0f tempo=%.3f %s stufe=%u "
                  "waffen=%zu gezeichnet=%s",
                  i.id, i.label.empty() ? "-" : i.label.c_str(), model.empty() ? "-" : model.c_str(),
                  std::string(unit_anim_name(i.anim)).c_str(), i.animation.empty() ? "-" : i.animation.c_str(),
                  i.animation_index, static_cast<double>(i.time), static_cast<double>(i.length),
                  static_cast<double>(i.speed), i.mode == anim::EndMode::Hold ? "halt" : "schleife", i.level, i.weapons,
                  i.drawn ? "ja" : "nein");
    }
}

void UnitDrawer::register_debug(debug::Registry& registry) {
    debug_reg_ = debug::Registration(
        registry, registry.add("unitdraw",
                               "unitdraw: Einheiten im Bild (Zählung des letzten Bildes, je Einheit Modell, Animation, "
                               "Animationszeit)",
                               [this](const debug::Args&, debug::Output& out) {
                                   debug_lines(out);
                                   return debug::Outcome::done();
                               }));
}

}  // namespace restta::game::units
