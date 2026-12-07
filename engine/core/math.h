// Kleine Mathematik: vec2/3/4, mat4, Hilfen. float wie im Original. mat4 spaltenweise wie OpenGL
// (m[spalte * 4 + zeile]), Projektionen wie glOrtho/gluPerspective (Rechtssystem, Blick entlang -z).
// Welche Konvention das Spiel selbst nutzt, klärt der Renderer (docs/renderer.md); hier gilt die von OpenGL.
#pragma once

#include <cmath>
#include <cstddef>

namespace restta {

inline constexpr float kPi = 3.14159265358979323846f;

constexpr float deg_to_rad(float d) {
    return d * (kPi / 180.0f);
}
constexpr float rad_to_deg(float r) {
    return r * (180.0f / kPi);
}
template <typename T>
constexpr T clamp(T v, T lo, T hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}
constexpr float lerp(float a, float b, float t) {
    return a + (b - a) * t;
}
inline bool near_equal(float a, float b, float eps = 1e-5f) {
    return std::fabs(a - b) <= eps;
}

// ---------------------------------------------------------------- vec2

struct vec2 {
    float x = 0, y = 0;
};
constexpr vec2 operator+(vec2 a, vec2 b) {
    return {a.x + b.x, a.y + b.y};
}
constexpr vec2 operator-(vec2 a, vec2 b) {
    return {a.x - b.x, a.y - b.y};
}
constexpr vec2 operator*(vec2 a, vec2 b) {
    return {a.x * b.x, a.y * b.y};
}
constexpr vec2 operator*(vec2 a, float s) {
    return {a.x * s, a.y * s};
}
constexpr vec2 operator*(float s, vec2 a) {
    return a * s;
}
constexpr vec2 operator/(vec2 a, float s) {
    return {a.x / s, a.y / s};
}
constexpr vec2 operator-(vec2 a) {
    return {-a.x, -a.y};
}
constexpr vec2& operator+=(vec2& a, vec2 b) {
    return a = a + b;
}
constexpr vec2& operator-=(vec2& a, vec2 b) {
    return a = a - b;
}
constexpr vec2& operator*=(vec2& a, float s) {
    return a = a * s;
}
constexpr bool operator==(vec2 a, vec2 b) {
    return a.x == b.x && a.y == b.y;
}
constexpr float dot(vec2 a, vec2 b) {
    return a.x * b.x + a.y * b.y;
}

// ---------------------------------------------------------------- vec3

struct vec3 {
    float x = 0, y = 0, z = 0;
};
constexpr vec3 operator+(vec3 a, vec3 b) {
    return {a.x + b.x, a.y + b.y, a.z + b.z};
}
constexpr vec3 operator-(vec3 a, vec3 b) {
    return {a.x - b.x, a.y - b.y, a.z - b.z};
}
constexpr vec3 operator*(vec3 a, vec3 b) {
    return {a.x * b.x, a.y * b.y, a.z * b.z};
}
constexpr vec3 operator*(vec3 a, float s) {
    return {a.x * s, a.y * s, a.z * s};
}
constexpr vec3 operator*(float s, vec3 a) {
    return a * s;
}
constexpr vec3 operator/(vec3 a, float s) {
    return {a.x / s, a.y / s, a.z / s};
}
constexpr vec3 operator-(vec3 a) {
    return {-a.x, -a.y, -a.z};
}
constexpr vec3& operator+=(vec3& a, vec3 b) {
    return a = a + b;
}
constexpr vec3& operator-=(vec3& a, vec3 b) {
    return a = a - b;
}
constexpr vec3& operator*=(vec3& a, float s) {
    return a = a * s;
}
constexpr bool operator==(vec3 a, vec3 b) {
    return a.x == b.x && a.y == b.y && a.z == b.z;
}
constexpr float dot(vec3 a, vec3 b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}
constexpr vec3 cross(vec3 a, vec3 b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}

// ---------------------------------------------------------------- vec4

struct vec4 {
    float x = 0, y = 0, z = 0, w = 0;
    constexpr vec3 xyz() const { return {x, y, z}; }
};
constexpr vec4 make_vec4(vec3 v, float w) {
    return {v.x, v.y, v.z, w};
}
constexpr vec4 operator+(vec4 a, vec4 b) {
    return {a.x + b.x, a.y + b.y, a.z + b.z, a.w + b.w};
}
constexpr vec4 operator-(vec4 a, vec4 b) {
    return {a.x - b.x, a.y - b.y, a.z - b.z, a.w - b.w};
}
constexpr vec4 operator*(vec4 a, vec4 b) {
    return {a.x * b.x, a.y * b.y, a.z * b.z, a.w * b.w};
}
constexpr vec4 operator*(vec4 a, float s) {
    return {a.x * s, a.y * s, a.z * s, a.w * s};
}
constexpr vec4 operator*(float s, vec4 a) {
    return a * s;
}
constexpr vec4 operator/(vec4 a, float s) {
    return {a.x / s, a.y / s, a.z / s, a.w / s};
}
constexpr vec4 operator-(vec4 a) {
    return {-a.x, -a.y, -a.z, -a.w};
}
constexpr bool operator==(vec4 a, vec4 b) {
    return a.x == b.x && a.y == b.y && a.z == b.z && a.w == b.w;
}
constexpr float dot(vec4 a, vec4 b) {
    return a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;
}

// ---------------------------------------------------------------- gemeinsame Hilfen

template <typename V>
inline float length(V a) {
    return std::sqrt(dot(a, a));
}
template <typename V>
inline V normalize(V a) {
    const float l = length(a);
    return l > 0.0f ? a / l : a;
}
template <typename V>
constexpr V lerp(V a, V b, float t) {
    return a + (b - a) * t;
}
inline float distance(vec3 a, vec3 b) {
    return length(a - b);
}

// ---------------------------------------------------------------- mat4 (spaltenweise)

struct mat4 {
    float m[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};  // Einheitsmatrix

    constexpr float& at(int row, int col) { return m[col * 4 + row]; }
    constexpr float at(int row, int col) const { return m[col * 4 + row]; }
    const float* data() const { return m; }  // für glLoadMatrixf / glUniformMatrix4fv(transpose = false)

    static constexpr mat4 identity() { return {}; }
    static mat4 translate(vec3 t);
    static mat4 scale(vec3 s);
    static mat4 rotate_x(float rad);
    static mat4 rotate_y(float rad);
    static mat4 rotate_z(float rad);
    static mat4 rotate(vec3 axis, float rad);  // wie glRotate (Achse wird normiert)
    static mat4 ortho(float left, float right, float bottom, float top, float near_z, float far_z);
    static mat4 frustum(float left, float right, float bottom, float top, float near_z, float far_z);
    static mat4 perspective(float fovy_rad, float aspect, float near_z, float far_z);
    static mat4 look_at(vec3 eye, vec3 target, vec3 up);
};

constexpr mat4 operator*(const mat4& a, const mat4& b) {
    mat4 r;
    for (int c = 0; c < 4; ++c) {
        for (int row = 0; row < 4; ++row) {
            float s = 0;
            for (int k = 0; k < 4; ++k) s += a.at(row, k) * b.at(k, c);
            r.at(row, c) = s;
        }
    }
    return r;
}
constexpr vec4 operator*(const mat4& a, vec4 v) {
    return {a.at(0, 0) * v.x + a.at(0, 1) * v.y + a.at(0, 2) * v.z + a.at(0, 3) * v.w,
            a.at(1, 0) * v.x + a.at(1, 1) * v.y + a.at(1, 2) * v.z + a.at(1, 3) * v.w,
            a.at(2, 0) * v.x + a.at(2, 1) * v.y + a.at(2, 2) * v.z + a.at(2, 3) * v.w,
            a.at(3, 0) * v.x + a.at(3, 1) * v.y + a.at(3, 2) * v.z + a.at(3, 3) * v.w};
}
// Punkt (w = 1, mit Division durch w) und Richtung (w = 0).
inline vec3 transform_point(const mat4& a, vec3 p) {
    const vec4 r = a * vec4{p.x, p.y, p.z, 1.0f};
    return r.w != 0.0f && r.w != 1.0f ? r.xyz() / r.w : r.xyz();
}
constexpr vec3 transform_dir(const mat4& a, vec3 d) {
    return (a * vec4{d.x, d.y, d.z, 0.0f}).xyz();
}

mat4 transpose(const mat4& a);
// Allgemeine Inverse; ok = false (und Einheitsmatrix), wenn die Matrix singulär ist.
mat4 inverse(const mat4& a, bool* ok = nullptr);
bool near_equal(const mat4& a, const mat4& b, float eps = 1e-5f);

}  // namespace restta
