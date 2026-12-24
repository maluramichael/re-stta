#include "core/math.h"

#include <utility>

namespace restta {

mat4 mat4::translate(vec3 t) {
    mat4 r;
    r.at(0, 3) = t.x;
    r.at(1, 3) = t.y;
    r.at(2, 3) = t.z;
    return r;
}

mat4 mat4::scale(vec3 s) {
    mat4 r;
    r.at(0, 0) = s.x;
    r.at(1, 1) = s.y;
    r.at(2, 2) = s.z;
    return r;
}

mat4 mat4::rotate_x(float rad) {
    const float c = std::cos(rad), s = std::sin(rad);
    mat4 r;
    r.at(1, 1) = c;
    r.at(1, 2) = -s;
    r.at(2, 1) = s;
    r.at(2, 2) = c;
    return r;
}

mat4 mat4::rotate_y(float rad) {
    const float c = std::cos(rad), s = std::sin(rad);
    mat4 r;
    r.at(0, 0) = c;
    r.at(0, 2) = s;
    r.at(2, 0) = -s;
    r.at(2, 2) = c;
    return r;
}

mat4 mat4::rotate_z(float rad) {
    const float c = std::cos(rad), s = std::sin(rad);
    mat4 r;
    r.at(0, 0) = c;
    r.at(0, 1) = -s;
    r.at(1, 0) = s;
    r.at(1, 1) = c;
    return r;
}

mat4 mat4::rotate(vec3 axis, float rad) {
    const vec3 a = normalize(axis);
    const float c = std::cos(rad), s = std::sin(rad), t = 1.0f - c;
    mat4 r;
    r.at(0, 0) = t * a.x * a.x + c;
    r.at(0, 1) = t * a.x * a.y - s * a.z;
    r.at(0, 2) = t * a.x * a.z + s * a.y;
    r.at(1, 0) = t * a.x * a.y + s * a.z;
    r.at(1, 1) = t * a.y * a.y + c;
    r.at(1, 2) = t * a.y * a.z - s * a.x;
    r.at(2, 0) = t * a.x * a.z - s * a.y;
    r.at(2, 1) = t * a.y * a.z + s * a.x;
    r.at(2, 2) = t * a.z * a.z + c;
    return r;
}

mat4 mat4::ortho(const ClipBox& box) {
    const float l = box.left, r = box.right, b = box.bottom, t = box.top, n = box.near_z, f = box.far_z;
    mat4 m;
    m.at(0, 0) = 2.0f / (r - l);
    m.at(1, 1) = 2.0f / (t - b);
    m.at(2, 2) = -2.0f / (f - n);
    m.at(0, 3) = -(r + l) / (r - l);
    m.at(1, 3) = -(t + b) / (t - b);
    m.at(2, 3) = -(f + n) / (f - n);
    return m;
}

mat4 mat4::frustum(const ClipBox& box) {
    const float l = box.left, r = box.right, b = box.bottom, t = box.top, n = box.near_z, f = box.far_z;
    mat4 m;
    m.at(0, 0) = 2.0f * n / (r - l);
    m.at(1, 1) = 2.0f * n / (t - b);
    m.at(0, 2) = (r + l) / (r - l);
    m.at(1, 2) = (t + b) / (t - b);
    m.at(2, 2) = -(f + n) / (f - n);
    m.at(3, 2) = -1.0f;
    m.at(2, 3) = -2.0f * f * n / (f - n);
    m.at(3, 3) = 0.0f;
    return m;
}

mat4 mat4::perspective(float fovy, float aspect, float n, float f) {
    const float top = n * std::tan(fovy * 0.5f);
    const float right = top * aspect;
    return frustum({-right, right, -top, top, n, f});
}

mat4 mat4::look_at(vec3 eye, vec3 target, vec3 up) {
    const vec3 fwd = normalize(target - eye);
    const vec3 side = normalize(cross(fwd, up));
    const vec3 u = cross(side, fwd);
    mat4 m;
    m.at(0, 0) = side.x;
    m.at(0, 1) = side.y;
    m.at(0, 2) = side.z;
    m.at(1, 0) = u.x;
    m.at(1, 1) = u.y;
    m.at(1, 2) = u.z;
    m.at(2, 0) = -fwd.x;
    m.at(2, 1) = -fwd.y;
    m.at(2, 2) = -fwd.z;
    m.at(0, 3) = -dot(side, eye);
    m.at(1, 3) = -dot(u, eye);
    m.at(2, 3) = dot(fwd, eye);
    return m;
}

mat4 transpose(const mat4& a) {
    mat4 r;
    for (int row = 0; row < 4; ++row) {
        for (int c = 0; c < 4; ++c) r.at(row, c) = a.at(c, row);
    }
    return r;
}

namespace {

using GaussRows = double[4][8];  // Zeilen [a | Einheitsmatrix]

// Zeile mit dem betragsgrößten Wert in Spalte c, ab Zeile c.
int pivot_row(const GaussRows& w, int c) {
    int pivot = c;
    for (int r = c + 1; r < 4; ++r) {
        if (std::fabs(w[r][c]) > std::fabs(w[pivot][c])) pivot = r;
    }
    return pivot;
}

// Zeile c durch ihren Wert in Spalte c teilen und Spalte c aus den übrigen Zeilen herausrechnen.
void eliminate(GaussRows& w, int c) {
    const double inv = 1.0 / w[c][c];
    for (int k = 0; k < 8; ++k) w[c][k] *= inv;
    for (int r = 0; r < 4; ++r) {
        if (r == c) continue;
        const double f = w[r][c];
        for (int k = 0; k < 8; ++k) w[r][k] -= f * w[c][k];
    }
}

}  // namespace

// Gauß-Jordan mit Spaltenpivot, auf double gerechnet.
mat4 inverse(const mat4& a, bool* ok) {
    GaussRows w;
    for (int r = 0; r < 4; ++r) {
        for (int c = 0; c < 4; ++c) {
            w[r][c] = a.at(r, c);
            w[r][c + 4] = r == c ? 1.0 : 0.0;
        }
    }
    for (int c = 0; c < 4; ++c) {
        const int pivot = pivot_row(w, c);
        if (std::fabs(w[pivot][c]) < 1e-12) {
            if (ok) *ok = false;
            return mat4{};
        }
        if (pivot != c) {
            for (int k = 0; k < 8; ++k) std::swap(w[c][k], w[pivot][k]);
        }
        eliminate(w, c);
    }
    mat4 out;
    for (int r = 0; r < 4; ++r) {
        for (int c = 0; c < 4; ++c) out.at(r, c) = static_cast<float>(w[r][c + 4]);
    }
    if (ok) *ok = true;
    return out;
}

bool near_equal(const mat4& a, const mat4& b, float eps) {
    for (int i = 0; i < 16; ++i) {
        if (!near_equal(a.m[i], b.m[i], eps)) return false;
    }
    return true;
}

}  // namespace restta
