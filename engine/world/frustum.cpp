#include "world/frustum.h"

#include <cmath>

namespace restta::world {

namespace {

Side side_of(float s, float r) {
    // plane_side_54ad60: zuerst s > r, dann s < -r, sonst schneidend (auch bei NaN).
    if (s > r) return Side::Inside;
    if (s < -r) return Side::Outside;
    return Side::Intersect;
}

template <typename Shape>
bool test_mask(const std::array<Plane, Frustum::kMaxPlanes>& planes, int count, const Shape& shape, uint32_t& mask) {
    uint32_t m = mask;
    for (int k = 0; k < count; ++k) {
        const uint32_t bit = 1u << k;
        if (!(mask & bit)) continue;
        const Side s = classify(planes[static_cast<size_t>(k)], shape);
        if (s == Side::Outside) return false;
        if (s == Side::Inside) m &= ~bit;
    }
    mask = m;
    return true;
}

}  // namespace

Side classify(const Plane& p, const Sphere& s) {
    return side_of(p.distance(s.center), s.radius);
}

Side classify(const Plane& p, const Box& b) {
    const vec3 c = (b.min + b.max) * 0.5f;
    const vec3 h = (b.max - b.min) * 0.5f;
    const float r = std::fabs(p.normal.x) * h.x + std::fabs(p.normal.y) * h.y + std::fabs(p.normal.z) * h.z;
    return side_of(p.distance(c), r);
}

float vertical_fov(float hfov, float height_over_width) {
    return 2.0f * std::atan(height_over_width * std::tan(hfov * 0.5f));
}

float vertical_fov_like_original(float hfov, float ratio) {
    // 0x535640: fld hfov; fmul 0.5 (0x55c308); fpu_tan; Ergebnis nochmals an fpu_tan; mal ratio; fpu_atan; mal 2.
    const float t1 = std::tan(hfov * 0.5f);
    const float t2 = std::tan(t1);
    return 2.0f * std::atan(ratio * t2);
}

bool Frustum::add_plane(vec3 normal, float d) {
    if (count_ >= kMaxPlanes) return false;
    const float len = length(normal);
    if (!(len > 0.0f)) return false;
    planes_[static_cast<size_t>(count_++)] = Plane{normal / len, d / len};
    return true;
}

Frustum Frustum::from_camera(const FrustumCamera& cam) {
    const vec3 f = normalize(cam.forward);
    const vec3 right = normalize(cross(f, cam.up));  // Rechtssystem: Blick +x, oben +z ergibt rechts -y
    const vec3 up = cross(right, f);
    const float ch = std::cos(cam.hfov * 0.5f), sh = std::sin(cam.hfov * 0.5f);
    const float cv = std::cos(cam.vfov * 0.5f), sv = std::sin(cam.vfov * 0.5f);
    Frustum fr;
    fr.add_plane(f, dot(f, cam.eye) + cam.near_m);
    fr.add_plane(-f, -(dot(f, cam.eye) + cam.far_m));
    const vec3 nl = right * ch + f * sh;  // linke Ebene, Normale zeigt nach rechts innen
    const vec3 nr = right * -ch + f * sh;
    const vec3 nb = up * cv + f * sv;  // untere Ebene, Normale zeigt nach oben innen
    const vec3 nt = up * -cv + f * sv;
    fr.add_plane(nl, dot(nl, cam.eye));
    fr.add_plane(nr, dot(nr, cam.eye));
    fr.add_plane(nb, dot(nb, cam.eye));
    fr.add_plane(nt, dot(nt, cam.eye));
    return fr;
}

Frustum Frustum::from_matrix(const mat4& m) {
    // Zeile i der Matrix; innen gilt (Zeile 3 ± Zeile i) · (p, 1) >= 0.
    auto row = [&](int i) { return vec4{m.at(i, 0), m.at(i, 1), m.at(i, 2), m.at(i, 3)}; };
    const vec4 r0 = row(0), r1 = row(1), r2 = row(2), r3 = row(3);
    const vec4 eq[6] = {r3 + r2, r3 - r2, r3 + r0, r3 - r0, r3 + r1, r3 - r1};
    Frustum fr;
    for (const vec4& e : eq) fr.add_plane(e.xyz(), -e.w);
    return fr;
}

bool Frustum::test_sphere(const Sphere& s, uint32_t& mask) const {
    return test_mask(planes_, count_, s, mask);
}

bool Frustum::test_box(const Box& b, uint32_t& mask) const {
    return test_mask(planes_, count_, b, mask);
}

bool Frustum::contains(vec3 p) const {
    for (int k = 0; k < count_; ++k)
        if (!(planes_[static_cast<size_t>(k)].distance(p) > 0.0f)) return false;
    return true;
}

}  // namespace restta::world
