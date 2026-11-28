// Begrenzung von Geschwindigkeit und Drehgeschwindigkeit eines Bewegungsknotens (aus motion_update 0x537080).
// Reine Rechenlogik auf dem Knotenspeicher, darum als Header für tests/tests.cpp.
// Beleg: ghidra/dump.py 0x536d60 0x536eb0, Beschreibung in docs/objekte.md.
#pragma once
#include <cmath>
#include <cstdint>

namespace re::motion {

template <class T>
T& field(void* base, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(base) + offset);
}

// Gemeinsame Vorprüfung: 0 ohne Knoten oder ohne Eigentümer +0xe4, sonst 1; begrenzt wird nur, wenn der Eigentümer
// nicht angehalten ist (+0x68 Bit 2 und 5) und der Knoten nicht ruht (+0xc Bit 8).
inline int active(void* n, bool& run) {
    run = false;
    if (!n || !field<void*>(n, 0xe4)) return 0;
    run = !(field<uint32_t>(field<void*>(n, 0xe4), 0x68) & 0x24) && !(field<uint32_t>(n, 0x0c) & 0x100);
    return 1;
}

// Wert v auf [-lim, lim] klemmen, dabei die zugehörige Beschleunigung acc nullen. NaN bleibt (Sprünge wie FCOMP).
inline bool clamp_axis(float& v, float lim, float& acc) {
    if (v > lim) {
        v = lim;
    } else if (-lim > v) {
        v = -lim;
    } else {
        return false;
    }
    acc = 0.0f;
    return true;
}

// 0x536d60: Bewegungsgeschwindigkeit +0x34..+0x3c. Flag +0x98 Bit 5: Betrag in 3D auf +0x70 kürzen (Beschleunigung
// +0x40..+0x48 = 0). Sonst Bit 3: Betrag in x/y auf +0x70 kürzen (+0x40/+0x44 = 0), Bit 4: z auf +-0x74 klemmen.
inline int clamp_velocity(void* n) {
    bool run;
    const int r = active(n, run);
    if (!run) return r;
    auto f = [n](int off) -> float& { return field<float>(n, off); };
    const uint32_t mode = field<uint32_t>(n, 0x98);
    if (mode & 0x20) {
        const float sq = f(0x34) * f(0x34) + f(0x38) * f(0x38) + f(0x3c) * f(0x3c);
        if (sq > f(0x70) * f(0x70)) {
            f(0x40) = f(0x44) = f(0x48) = 0.0f;
            const float k = std::sqrt(1.0f / sq) * f(0x70);
            f(0x34) *= k;
            f(0x38) *= k;
            f(0x3c) *= k;
        }
        return 1;
    }
    if (mode & 0x08) {
        const float sq = f(0x34) * f(0x34) + f(0x38) * f(0x38);
        if (sq > f(0x70) * f(0x70)) {
            f(0x40) = f(0x44) = 0.0f;
            const float k = std::sqrt(1.0f / sq) * f(0x70);
            f(0x34) *= k;
            f(0x38) *= k;
        }
    }
    if (mode & 0x10) clamp_axis(f(0x3c), f(0x74), f(0x48));
    return 1;
}

// 0x536eb0: Drehgeschwindigkeit +0x58/+0x5c/+0x60 je Achse auf +-0x78/+0x7c/+0x80 klemmen (Flag +0x98 Bit 6/7/8),
// Drehbeschleunigung +0x64/+0x68/+0x6c der Achse dann 0.
inline int clamp_spin(void* n) {
    bool run;
    const int r = active(n, run);
    if (!run) return r;
    const uint32_t mode = field<uint32_t>(n, 0x98);
    for (int i = 0; i < 3; ++i) {
        if (mode & (0x40u << i)) clamp_axis(field<float>(n, 0x58 + 4 * i), field<float>(n, 0x78 + 4 * i),
                                            field<float>(n, 0x64 + 4 * i));
    }
    return 1;
}

// 0x53c760: out = (v.x, v.y, v.z, 1) * m (Zeilenvektor, Matrix zeilenweise), Summen in der Reihenfolge des Originals.
inline void vec3_transform(const float* m, const float* v, float* out) {
    float r[3];
    for (int i = 0; i < 3; ++i) r[i] = v[0] * m[i] + v[1] * m[4 + i] + v[2] * m[8 + i] + m[12 + i];
    out[0] = r[0];
    out[1] = r[1];
    out[2] = r[2];
}

}  // namespace re::motion
