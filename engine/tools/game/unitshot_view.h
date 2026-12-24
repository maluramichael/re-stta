// Ansicht und Pixelzählung von restta_unitshot: Kamera nach world/camera.h auf 640 x 480, Rechteck um die projizierte
// Hüllkugel eines Modells, helle und veränderte Pixel darin.
#pragma once

#include "core/math.h"
#include "render/scene_state.h"
#include "tools/tool_checks.h"
#include "world/camera.h"
#include "world/frustum.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <vector>

namespace restta::tools::unitshot {

inline constexpr int kWidth = 640;
inline constexpr int kHeight = 480;
inline constexpr uint32_t kBackground = 3;  // Helligkeit darüber gehört zu einem Modell (begin_frame löscht schwarz)
using Image = std::vector<uint8_t>;

// Sichtpyramide der Ansicht (Ebenen in Weltkoordinaten).
inline world::Frustum make_frustum(vec3 eye, vec3 forward, float far_m) {
    world::FrustumCamera fc;
    fc.eye = eye;
    fc.forward = forward;
    fc.up = world::kUp;
    fc.hfov = world::kMissionHfov;
    fc.vfov = world::vertical_fov(world::kMissionHfov, static_cast<float>(kHeight) / static_cast<float>(kWidth));
    fc.near_m = render::depth_layer(world::kMissionDepthLayer).near_z;
    fc.far_m = far_m;
    return world::Frustum::from_camera(fc);
}

// Ansicht nach world/camera.h: Blick entlang -z im Sichtraum, Bildschirm y unten, Tiefe aus Eintrag 6.
inline world::CameraView make_view(vec3 eye, vec3 target, float far_m = 300.0f) {
    world::CameraView cv;
    cv.width = kWidth;
    cv.height = kHeight;
    cv.eye = eye;
    cv.forward = restta::normalize(target - eye);
    cv.world_to_view = mat4::look_at(eye, eye + cv.forward, world::kUp);
    const render::DepthLayer& layer = render::depth_layer(world::kMissionDepthLayer);
    const float hfov = world::kMissionHfov;
    const float vfov = world::vertical_fov(hfov, static_cast<float>(kHeight) / static_cast<float>(kWidth));
    cv.frustum = make_frustum(eye, cv.forward, far_m);
    render::ViewParams& p = cv.view;
    p.near_z = layer.near_z;
    p.far_z = far_m;
    p.depth_min = layer.depth_min;
    p.depth_max = layer.depth_max;
    p.scale_x = (static_cast<float>(kWidth) * 0.5f) / std::tan(hfov * 0.5f);
    p.scale_y = -(static_cast<float>(kHeight) * 0.5f) / std::tan(vfov * 0.5f);
    p.center_x = static_cast<float>(kWidth) * 0.5f;
    p.center_y = static_cast<float>(kHeight) * 0.5f;
    p.model = mat4::identity();
    p.view = cv.world_to_view;
    p.clip_plane_count = static_cast<uint32_t>(cv.frustum.plane_count());
    for (int k = 0; k < cv.frustum.plane_count(); ++k) {
        const world::Plane& pl = cv.frustum.plane(k);
        p.clip_planes[static_cast<size_t>(k)].normal = restta::transform_dir(cv.world_to_view, pl.normal);
        p.clip_planes[static_cast<size_t>(k)].point = restta::transform_point(cv.world_to_view, pl.normal * pl.d);
    }
    return cv;
}

struct Rect {
    int x0 = 0, y0 = 0, x1 = 0, y1 = 0;
};

// Rechteck um die projizierte Hüllkugel (Mitte und Radius des Modells mit seinem Maßstab).
inline Rect sphere_rect(const world::CameraView& cv, vec3 centre, float radius) {
    const vec3 v = restta::transform_point(cv.world_to_view, centre);
    const float w = -1.0f / v.z;
    const float sx = cv.view.center_x + cv.view.scale_x * v.x * w;
    const float sy = cv.view.center_y + cv.view.scale_y * v.y * w;
    const float r = cv.view.scale_x * radius * w;
    Rect rc;
    rc.x0 = std::clamp(static_cast<int>(sx - r), 0, kWidth - 1);
    rc.x1 = std::clamp(static_cast<int>(sx + r), 0, kWidth - 1);
    rc.y0 = std::clamp(static_cast<int>(sy - r), 0, kHeight - 1);
    rc.y1 = std::clamp(static_cast<int>(sy + r), 0, kHeight - 1);
    return rc;
}

inline int lit_pixels(const Image& rgb, const Rect& r) {
    int n = 0;
    for (int y = r.y0; y <= r.y1; ++y)
        for (int x = r.x0; x <= r.x1; ++x)
            if (tools::luminance(&rgb[(static_cast<size_t>(y) * kWidth + static_cast<size_t>(x)) * 3]) > kBackground)
                ++n;
    return n;
}

inline int changed_pixels(const Image& a, const Image& b, const Rect& r) {
    int n = 0;
    for (int y = r.y0; y <= r.y1; ++y)
        for (int x = r.x0; x <= r.x1; ++x) {
            const size_t i = (static_cast<size_t>(y) * kWidth + static_cast<size_t>(x)) * 3;
            const int d =
                std::abs(static_cast<int>(tools::luminance(&a[i])) - static_cast<int>(tools::luminance(&b[i])));
            if (d > 24) ++n;
        }
    return n;
}

}  // namespace restta::tools::unitshot
