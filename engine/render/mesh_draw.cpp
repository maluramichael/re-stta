// Modelle zeichnen (Belege im Header). Kein OpenGL, keine Renderer-Aufrufe: nur render::SceneSink. Paket w5-modellbib.
#include "render/mesh_draw.h"

#include "render/scene_sink.h"

#include <cmath>

namespace restta::render {

namespace {

constexpr float kInv255 = std::bit_cast<float>(0x3b808081u);  // 1/255, 0x100231bc
constexpr float k255 = 255.0f;                                // 0x100231b8

float raw_float(const assets::PdoNode& node, size_t offset) {
    return std::bit_cast<float>(node.raw[offset / 4]);
}

}  // namespace

mat4 quat_to_mat4(vec4 q) {
    const float x2 = q.x * 2.0f, y2 = q.y * 2.0f, z2 = q.z * 2.0f;
    const float xx = q.x * x2, yy = q.y * y2, zz = q.z * z2;
    const float xy = q.x * y2, xz = q.x * z2, yz = q.y * z2;
    const float wx = q.w * x2, wy = q.w * y2, wz = q.w * z2;
    mat4 m;
    m.at(0, 0) = 1.0f - (yy + zz);
    m.at(0, 1) = xy - wz;
    m.at(0, 2) = xz + wy;
    m.at(1, 0) = xy + wz;
    m.at(1, 1) = 1.0f - (xx + zz);
    m.at(1, 2) = yz - wx;
    m.at(2, 0) = xz - wy;
    m.at(2, 1) = yz + wx;
    m.at(2, 2) = 1.0f - (xx + yy);
    return m;
}

vec3 node_rest_translation(const assets::PdoNode& node) {
    return {raw_float(node, 0x44), raw_float(node, 0x48), raw_float(node, 0x4c)};
}

vec4 node_rest_rotation(const assets::PdoNode& node) {
    return {raw_float(node, 0x50), raw_float(node, 0x54), raw_float(node, 0x58), raw_float(node, 0x5c)};
}

mat4 node_rest_local(const assets::PdoNode& node) {
    mat4 m = quat_to_mat4(node_rest_rotation(node));
    const vec3 t = node_rest_translation(node);
    m.m[12] = t.x;
    m.m[13] = t.y;
    m.m[14] = t.z;
    return m;
}

std::vector<mat4> rest_pose(const assets::PdoLevel& level) {
    std::vector<mat4> pose(level.nodes.size());
    for (size_t j = 1; j < level.nodes.size(); ++j) {
        const assets::PdoNode& node = level.nodes[j];
        const mat4 local = node_rest_local(node);
        if (node.parent >= 0 && static_cast<size_t>(node.parent) < j)
            pose[j] = pose[static_cast<size_t>(node.parent)] * local;
        else
            pose[j] = local;
    }
    return pose;
}

std::vector<mat4> rest_pose(const assets::PdoModel& model) {
    if (model.levels.empty()) return {};
    return rest_pose(model.levels.back());
}

NodeDrawState node_draw_state(const ProjectionTerms& terms, const NodeFade& fade, float ambient_alpha) {
    const float distance = fade.distance;
    NodeDrawState s;
    if (fade.no_fade) {
        s.fog = node_fog(terms, distance);
        return s;
    }
    // Vergleiche und Rechnung wie im x87 (erweiterte Genauigkeit, hier double).
    const double d = distance;
    const double r = fade.fade_radius;
    if (!(d - r > terms.near_z)) {
        s.visible = false;
        return s;
    }
    s.fog = distance > terms.far_z ? uint8_t{0} : fog_factor(depth_at_distance(terms, distance));
    const double x = r - d;
    if (!(x >= kNodeFadeRange)) return s;
    s.always_alpha = true;
    const double a = (x + terms.near_z) * static_cast<double>(kNodeFadeScale) *
                     (static_cast<double>(ambient_alpha) * static_cast<double>(kInv255)) * static_cast<double>(k255);
    const double cut = std::trunc(a);  // __ftol schneidet ab
    s.fade_alpha = static_cast<uint8_t>(cut < 0.0 ? 0.0 : (cut > 255.0 ? 255.0 : cut));
    return s;
}

namespace {

// Farbe einer Ecke im Zwischenspeicher je Knoten (Kopf von mesh_draw.h, ORIGINAL bei draw_mesh).
struct CachedColour {
    TextureId texture = kNoTexture;
    Argb colour = 0;
    bool valid = false;
};

// Was alle Dreiecke eines Knotens teilen.
struct NodeDraw {
    SceneSink& sink;
    const MeshDrawParams& params;
    const assets::PdoNode& node;
    const mat4& mv;  // Knoten nach Sicht
    vec3 eye;        // Augpunkt im Knotenraum
    const NodeLighting& lighting;
    std::span<const TextureId> material_textures;
    std::vector<CachedColour>& cache;
    bool translucent = false;  // Ausblendung oder opacity < 1: alle Dreiecke sortiert mit alpha
    bool use_cache = false;
    bool fog = false;
    uint8_t alpha = 255;
};

// Licht im Knotenraum (Knoten nach Sicht mv); lights nimmt die umgerechneten Lichter auf.
NodeLighting node_lighting(const MeshLighting& light, const mat4& mv, std::vector<ModelLight>& lights) {
    for (size_t i = 0; i < lights.size(); ++i) lights[i] = light_to_model(mv, light.lights[i]);
    NodeLighting lighting;
    lighting.ambient = light.ambient;
    lighting.back_direction = view_to_model_negated(mv, light.back_direction);
    lighting.back_colour = light.back_colour;
    lighting.lights = lights;
    return lighting;
}

// Farbe der Ecke index: die der ersten Fläche dieses Knotens mit derselben Textur, sonst face (und merken).
Argb cached_colour(const NodeDraw& n, size_t index, TextureId texture, Argb face) {
    CachedColour& c = n.cache[index];
    if (c.valid && c.texture == texture) return c.colour;
    c = CachedColour{texture, face, true};
    return face;
}

// Ein Dreieck: Rückseitentest, Farbe, Ecken im Sichtraum, an den Sink.
void draw_triangle(const NodeDraw& n, const assets::PdoTriangle& t, MeshDrawStats& st) {
    ++st.triangles;
    const assets::PdoVertex& v0 = n.node.vertices[t.v[0]];
    if (!face_visible(t.normal, v0.pos, n.eye, (t.flags & assets::kTriDoubleSided) != 0)) {
        ++st.back_faces;
        return;
    }
    const TextureId texture = t.material < n.material_textures.size() ? n.material_textures[t.material] : kNoTexture;
    Argb face = vertex_colour(n.lighting, t.normal);
    bool sorted = n.translucent;
    if (n.translucent) {
        face = (face & 0x00ffffffu) | (Argb(n.alpha) << 24);
    } else if (n.params.texture_alpha && texture != kNoTexture && n.params.texture_alpha(texture)) {
        sorted = true;
    }
    PolyVertex pv[3];
    for (int k = 0; k < 3; ++k) {
        const size_t index = t.v[static_cast<size_t>(k)];
        const assets::PdoVertex& v = n.node.vertices[index];
        const Argb colour = n.use_cache && !sorted ? cached_colour(n, index, texture, face) : face;
        pv[k].pos = transform_point(n.mv, v.pos);
        pv[k].colour = colour;
        pv[k].u = v.u;
        pv[k].v = v.v;
    }
    const PolyKind kind =
        sorted ? (n.fog ? PolyKind::Alpha : PolyKind::AlphaNoFog) : (n.fog ? PolyKind::World : PolyKind::WorldNoFog);
    if (n.sink.submit_polygon(kind, pv, texture, n.params.clip_mask))
        ++st.submitted;
    else
        ++st.rejected;
}

}  // namespace

MeshDrawStats draw_mesh(SceneSink& sink, const assets::PdoLevel& level, MeshInstance instance,
                        const MeshDrawParams& params) {
    MeshDrawStats st;
    const mat4 model_view = params.world_to_view * params.model_to_world;
    std::vector<ModelLight> lights(params.lighting.lights.size());
    std::vector<CachedColour> cache;

    for (size_t j = 0; j < level.nodes.size(); ++j) {
        const assets::PdoNode& node = level.nodes[j];
        if (node.triangles.empty()) continue;
        ++st.nodes;
        const mat4 mv = j < instance.pose.size() ? model_view * instance.pose[j] : model_view;
        const float distance = -mv.m[14];
        const NodeDrawState ns = node_draw_state(
            params.terms, NodeFade{distance, raw_float(node, 0x78), (node.flags & assets::kNodeFlagNoFade) != 0},
            params.lighting.ambient.w);
        if (!ns.visible) {
            ++st.nodes_hidden;
            continue;
        }
        if (ns.always_alpha) ++st.nodes_faded;

        const vec3 eye = eye_in_model(mv);
        const NodeLighting lighting = node_lighting(params.lighting, mv, lights);

        const bool translucent = ns.always_alpha || params.opacity < 1.0f;
        const auto alpha = static_cast<uint8_t>(static_cast<float>(ns.fade_alpha) * params.opacity);
        const bool use_cache = params.clip_mask == 0 && !translucent;
        if (use_cache) cache.assign(node.vertices.size(), CachedColour{});
        const bool fog = ns.fog != kNoFog;

        const NodeDraw draw{sink,  params,      node,      mv,  eye,  lighting, instance.material_textures,
                            cache, translucent, use_cache, fog, alpha};
        for (const assets::PdoTriangle& t : node.triangles) draw_triangle(draw, t, st);
    }
    return st;
}

}  // namespace restta::render
