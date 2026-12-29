// One frame of the units (UnitDrawer::draw): pose, culling, light and geometry, over the cores where the sink takes
// several threads.
#include "game/units/unit_draw.h"

#include "core/parallel.h"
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

namespace restta::game::units {

namespace {

// Units a thread takes at a time. Fewer than twice as many are drawn on the caller's thread alone.
constexpr size_t kUnitsPerPart = 16;

void count_type(std::vector<UnitTypeCount>& list, const UnitTypeCount& add) {
    for (UnitTypeCount& c : list) {
        if (c.type == add.type) {
            c.count += add.count;
            return;
        }
    }
    list.push_back(add);
}

// Colour of a target after the box of the sniper scope has closed (obj_track_update_46a700).
constexpr vec4 kScopeGlow{200.0f, 255.0f, 200.0f, 255.0f};
}  // namespace

UnitDrawStats& UnitDrawStats::operator+=(const UnitDrawStats& o) {
    units += o.units;
    drawn += o.drawn;
    culled += o.culled;
    hidden += o.hidden;
    no_model += o.no_model;
    polygons += o.polygons;
    rejected += o.rejected;
    weapons += o.weapons;
    markers += o.markers;
    nodes_hidden += o.nodes_hidden;
    nodes_faded += o.nodes_faded;
    no_own_model += o.no_own_model;
    parts += o.parts;
    return *this;
}

// Zustand eines Durchgangs von draw (params bleiben über die Einheiten hinweg bestehen wie im Original).
struct UnitDrawer::DrawPass {
    render::SceneSink& sink;
    const world::CameraView& view;
    const DrawTime& time;
    render::MeshDrawParams params;
    uint32_t full_mask = 0;
    DrawPart& part;
};

void UnitDrawer::draw(const UnitList& units, render::SceneSink& sink, const world::CameraView& view,
                      const DrawTime& time) {
    missing_.clear();
    without_.clear();
    render::MeshDrawParams params;
    params.world_to_view = view.world_to_view;
    params.terms = render::derive_terms(view.view);
    params.lighting = lighting_;
    params.texture_alpha = texture_alpha_;
    if (const LevelSceneLight* l = map_light_.scene) {
        // Sonne der Welt für jedes Modell (Kopf "Seit Welle 10"): Richtung zur Sonne im Sichtraum.
        params.lighting.back_direction = transform_dir(view.world_to_view, normalize(l->sun_position));
        params.lighting.back_colour = l->sun_colour;
    }

    // The geometry of the units goes over the cores; the sink gets the polygons in the order of the list, as one
    // thread would hand them in.
    draw_list_.clear();
    units.for_each([&](const Unit& u) { draw_list_.push_back(&u); });
    const size_t n = draw_list_.size();
    const unsigned threads = sink.threads();
    const bool split = n >= 2 * kUnitsPerPart && threads > 1;
    const size_t per_part = split ? kUnitsPerPart : n;
    const size_t count = split ? (n + per_part - 1) / per_part : 1;
    if (parts_.size() < count) parts_.resize(count);
    const auto draw_part = [&](size_t i, render::SceneSink& out) {
        DrawPart& part = parts_[i];
        part.st = {};
        part.missing.clear();
        part.without.clear();
        DrawPass pass{out, view, time, params, view.frustum.full_mask(), part};
        for (size_t k = i * per_part; k < std::min(n, (i + 1) * per_part); ++k) draw_unit(pass, *draw_list_[k]);
    };
    if (split) {
        parallel_for(count, threads, [&](size_t i) {
            parts_[i].polygons.clear();
            render::PreparingSink out(sink, parts_[i].polygons);
            draw_part(i, out);
        });
    } else {
        draw_part(0, sink);
    }
    UnitDrawStats st;
    for (size_t i = 0; i < count; ++i) {
        if (split) sink.submit_prepared(parts_[i].polygons);
        st += parts_[i].st;
        for (const UnitTypeCount& c : parts_[i].missing) count_type(missing_, c);
        for (const UnitTypeCount& c : parts_[i].without) count_type(without_, c);
    }
    const auto by_type = [](const UnitTypeCount& a, const UnitTypeCount& b) { return a.type < b.type; };
    std::sort(missing_.begin(), missing_.end(), by_type);
    std::sort(without_.begin(), without_.end(), by_type);
    game::draw_flares(sink, view.world_to_view, lamps_);
    last_stats_ = st;
}

mat4 UnitDrawer::world_of(const Unit& u, StructureRotation rotation, const vec3& pos, float yaw) const {
    // The Twin50 model faces +x and pitches as a whole (0x1c1c).
    if (u.type == kTwin50Type)
        return mat4::translate(pos) * mat4::rotate_z(yaw) * mat4::rotate_y(turret_pitch_ ? -turret_pitch_(u.id) : 0.0f);
    return rotation == StructureRotation::None ? mat4::translate(pos) : unit_model_to_world(pos, yaw);
}

void UnitDrawer::draw_unit(DrawPass& pass, const Unit& u) {
    UnitDrawStats& st = pass.part.st;
    ++st.units;
    Entry* e = entry(u.id);
    if (e) e->drawn = false;
    if (u.has(UnitHidden) || u.id == eye_unit_) {
        ++st.hidden;
        return;
    }
    if (!e || !e->loaded || e->loaded->model.levels.empty()) {
        const std::optional<NoModelReason> reason = e ? e->reason : std::nullopt;
        if (reason) {
            ++st.no_own_model;
            count_type(pass.part.without, {u.type, 1, reason});
        } else {
            ++st.no_model;
            count_type(pass.part.missing, {u.type, 1, std::nullopt});
        }
        return;
    }
    const assets::PdoModel& model = e->loaded->model;
    const vec3 pos = u.draw_position.at(pass.time) + vec3{0.0f, 0.0f, e->lift};
    const float yaw = u.draw_yaw.at(pass.time).rad;
    const mat4 to_world = world_of(u, e->rotation, pos, yaw);

    // Sichtprüfung über die Hüllkugel des Modells (Kopf +0x38 Mitte, +0x34 Radius).
    uint32_t mask = pass.full_mask;
    const world::Sphere sphere{transform_point(to_world, model.extent), model.radius};
    if (!pass.view.frustum.test_sphere(sphere, mask)) {
        ++st.culled;
        return;
    }

    const vec3 d = pass.view.eye - pos;
    e->level = unit_lod_level(dot(d, d), model.levels.size());
    const assets::PdoLevel& level = model.levels[e->level];
    e->player.pose_at(pass.time, models_.key_pools(), e->level, pass.part.pose);

    render::MeshDrawParams& params = pass.params;
    params.model_to_world = to_world;
    params.clip_mask = mask;
    params.opacity = u.opacity;
    pass.part.lights.assign(lights_.begin(), lights_.end());
    game::add_lamp_lights(pass.part.lights, lamps_, pass.view.world_to_view, sphere);
    params.lighting.lights = pass.part.lights;
    params.lighting.ambient = lighting_.ambient;
    if (map_light_.ground && e->lit)
        params.lighting.ambient = vec4{e->colour.x, e->colour.y, e->colour.z, lighting_.ambient.w};
    if (u.id == glow_unit_) params.lighting.ambient = kScopeGlow;
    const render::MeshDrawStats ms =
        render::draw_mesh(pass.sink, level, {pass.part.pose.nodes, e->loaded->material_textures}, params);
    st.polygons += ms.submitted;
    st.rejected += ms.rejected;
    st.nodes_hidden += ms.nodes_hidden;
    st.nodes_faded += ms.nodes_faded;
    ++st.drawn;
    e->drawn = true;

    draw_extras(pass, u, *e, to_world);
    if (markers_ && u.selected()) draw_marker(pass, u);
}

void UnitDrawer::draw_extras(DrawPass& pass, const Unit& u, const Entry& e, const mat4& to_world) {
    UnitDrawStats& st = pass.part.st;
    const vec3 d = pass.view.eye - (u.draw_position.at(pass.time) + vec3{0.0f, 0.0f, e.lift});
    const float distance_sq = dot(d, d);
    // Weitere Teile an derselben Lage, Ruhelage, Detailstufe nach demselben Abstand. The guns of the Twin80 hang at
    // the canopy nodes "PL" and "PR" (left gun first) and pitch there (0x1c22).
    for (size_t part = 0; part < e.parts.size(); ++part) {
        const Entry::Part& p = e.parts[part];
        const assets::PdoModel& pm = p.loaded->model;
        const uint32_t pl = unit_lod_level(distance_sq, pm.levels.size());
        render::MeshDrawParams pp = pass.params;
        pp.clip_mask = pass.full_mask;
        if (u.type == kTwin80Type) {
            const vec3 mount{part == 0 ? kTwin80GunSide : -kTwin80GunSide, -kTwin80GunForward, -kTwin80GunDown};
            pp.model_to_world =
                to_world * mat4::translate(mount) * mat4::rotate_x(turret_pitch_ ? -turret_pitch_(u.id) : 0.0f);
        }
        const render::MeshDrawStats ps =
            render::draw_mesh(pass.sink, pm.levels[pl], {p.rest, p.loaded->material_textures}, pp);
        st.polygons += ps.submitted;
        st.rejected += ps.rejected;
        ++st.parts;
    }

    // Waffen: Punkt H1..H4 der Waffe auf den Anhängepunkt des Trägers (Grundfarbe des Trägers).
    for (const Entry::Weapon& w : e.weapons) {
        // The order to man a gun puts the weapon away (0x247 through 0x423ca0).
        if (u.order.kind == OrderKind::Man) break;
        const std::vector<mat4>& nodes = pass.part.pose.nodes;
        if (w.parent_node < 0 || static_cast<size_t>(w.parent_node) >= nodes.size()) continue;
        const mat4 w_world = to_world * nodes[static_cast<size_t>(w.parent_node)] * w.child_inv;
        render::MeshDrawParams wp = pass.params;
        wp.model_to_world = w_world;
        wp.clip_mask = pass.full_mask;
        // ABWEICHUNG: Die Waffe zeichnet ihre Ruhelage; ihre eigene Animation (eine je Modell) läuft nicht.
        const render::MeshDrawStats ws =
            render::draw_mesh(pass.sink, w.loaded->model.levels[0], {w.rest, w.loaded->material_textures}, wp);
        st.polygons += ws.submitted;
        st.rejected += ws.rejected;
        ++st.weapons;
    }
}

// Auswahlmarkierung (ABWEICHUNG, siehe kSelectionColour).
void UnitDrawer::draw_marker(DrawPass& pass, const Unit& u) {
    const vec3 base = u.draw_position.at(pass.time);
    const float r0 = std::max(u.radius, 0.3f);
    const float r1 = r0 + kSelectionWidth;
    const vec3 c = base + vec3{0.0f, 0.0f, kSelectionLift};
    for (int k = 0; k < kSelectionSegments; ++k) {
        const float a0 = 2.0f * kPi * static_cast<float>(k) / kSelectionSegments;
        const float a1 = 2.0f * kPi * static_cast<float>(k + 1) / kSelectionSegments;
        const vec3 pts[4] = {
            c + vec3{std::cos(a0) * r0, std::sin(a0) * r0, 0.0f}, c + vec3{std::cos(a0) * r1, std::sin(a0) * r1, 0.0f},
            c + vec3{std::cos(a1) * r1, std::sin(a1) * r1, 0.0f}, c + vec3{std::cos(a1) * r0, std::sin(a1) * r0, 0.0f}};
        render::PolyVertex v[4];
        for (int i = 0; i < 4; ++i) {
            v[i].pos = transform_point(pass.view.world_to_view, pts[i]);
            v[i].colour = kSelectionColour;
        }
        if (pass.sink.submit_polygon(render::PolyKind::WorldNoFog, v, render::kNoTexture, pass.full_mask))
            ++pass.part.st.polygons;
        else
            ++pass.part.st.rejected;
    }
    ++pass.part.st.markers;
}

}  // namespace restta::game::units
