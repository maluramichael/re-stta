// Nachbauten aus dem Adressbereich 0x480000 bis 0x48ffff (Welle 17, Paket 3): Markierungsquad mit Beschriftung.
// Beleg: ghidra/dump.py <adresse>. Gleitkomma in float wie die x87-FPU unter D3D7 (24 Bit, docs/architektur.md).
#include "re.h"

#include <windows.h>

#include <cstdint>

namespace {
template <class T = int>
T& at(void* p, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(p) + offset);
}
template <class T = int>
T& at(int p, int offset) {
    return at<T>(reinterpret_cast<void*>(p), offset);
}
const char* str_at(uint32_t addr) {
    return reinterpret_cast<const char*>(addr);
}

// Wie die inline erzeugte Kopierschleife des Originals (REPNE SCASB + REP MOVS): src samt Nullbyte hinter dst anhängen.
void str_append(char* dst, const char* src) {
    while (*dst) ++dst;
    while ((*dst++ = *src++) != 0) {
    }
}

auto* const vec3_transform = re::orig<void __cdecl(const float*, const float*, float*)>(0x53c760);
auto* const crt_sprintf = re::orig<int __cdecl(char*, const char*, ...)>(0x54d687);
auto* const text_draw_quads_4813a0 = re::orig<int __cdecl(int, const char*, const float*, int*, float)>(0x4813a0);
int& g_5b3144 = re::global<int>(0x5b3144);
int& g_5b3130 = re::global<int>(0x5b3130);
int& g_5d20f8 = re::global<int>(0x5d20f8);
const float& g_56a85c = re::global<const float>(0x56a85c);
const float& g_float_one = re::global<const float>(0x55c30c);
const uint32_t (&g_56a860)[7] = re::global<const uint32_t[7]>(0x56a860);
}  // namespace

// Markierung des Eintrags e zeichnen: Quad (Halbkante s = 0x56a85c * e+0x1c, je nach Modus 0x5b3144 sonst 1) um die mit
// m transformierte Position e+0x10 (bei 0x5b3130 und Typ 2 um e+0x1c angehoben), Farbe nach Bits 2/3, 5 bis 8 oder Typ
// (Byte e+0xe, Tabelle 0x56a860), Beschriftung je Typ über 0x4813a0, Zeichnen über vt+0xd4 mit t0..t3 je Typ, Zähler
// 0x5d20f8 erhöhen, dann je Eintrag der Liste e+0x28 eine Linie über vt+0xe4. Rückgabe wie EAX: e+0x28.
// FUNCTION: STTA 0x48c810
int __cdecl draw_marker_quad_label_48c810(int dev, int vt, const float* m, uint8_t* e, int t0, int t1, int t2, int t3) {
    float s;
    if (g_5b3144 == 0 || (g_5b3144 == 1 && (at<uint32_t>(e, 0xc) & 0xff0000))) {
        s = g_56a85c * at<float>(e, 0x1c);
    } else {
        s = 1.0f;
    }
    int color = static_cast<int>(0xff00fac8);
    const float* const pos = reinterpret_cast<const float*>(e + 0x10);
    float in[3];
    for (int k = 0; k < 3; ++k) at<uint32_t>(in, 4 * k) = at<uint32_t>(e, 0x10 + 4 * k);
    if (g_5b3130 && (at<uint32_t>(e, 0xc) & 0xff0000) == 0x20000) in[2] = in[2] + at<float>(e, 0x1c);
    float out[3];
    vec3_transform(m, in, out);

    // Vier Eckpunkte zu je 7 Dwords {?, Farbe, x, y, z, u, v}; das erste Dword schreibt das Original nicht.
    float vtx[28] = {};
    const float z = out[2] - g_float_one;
    vtx[2] = out[0] - s;
    vtx[3] = out[1] - s;
    vtx[4] = z;
    vtx[5] = 0.0f;
    vtx[6] = 0.0f;
    vtx[9] = out[0] + s;
    vtx[10] = out[1] - s;
    vtx[11] = z;
    vtx[12] = 1.0f;
    vtx[13] = 0.0f;
    vtx[16] = out[0] + s;
    vtx[17] = out[1] + s;
    vtx[18] = z;
    vtx[19] = 1.0f;
    vtx[20] = 1.0f;
    vtx[23] = out[0] - s;
    vtx[24] = out[1] + s;
    vtx[25] = z;
    vtx[26] = 0.0f;
    vtx[27] = 1.0f;

    const uint32_t f = at<uint32_t>(e, 0xc);
    const uint8_t type = static_cast<uint8_t>(f >> 16);
    uint32_t col;
    if (f & 0xc) {
        col = (f & 4) ? 0xfffc4373u : 0xffab6d02u;
    } else if (f & 0x1e0) {
        if (f & 0x20)
            col = 0xffbdd61au;
        else if (f & 0x40)
            col = 0xffae58d2u;
        else if (f & 0x80)
            col = 0xffbbbbbbu;
        else
            col = 0xffff8062u;
    } else if ((f & 0xff0000) < 0x30000) {
        col = 0xffffffffu;
    } else {
        col = g_56a860[(static_cast<uint32_t>(type) - 3) % 7];
    }
    for (int k = 0; k < 4; ++k) at<uint32_t>(vtx, (7 * k + 1) * 4) = col;

    char name[0x100];
    char text[0x100];
    const char* const nm = reinterpret_cast<const char*>(e + 0x44);
    int arg;
    switch (type) {
        case 0:
            if (nm[0]) crt_sprintf(name, str_at(0x56aac8), nm);
            crt_sprintf(text, str_at(0x56aab0), at<int>(e, 8));
            if (nm[0]) str_append(text, name);
            text_draw_quads_4813a0(0, text, pos, &color, g_56a85c);
            arg = t0;
            break;
        case 1:
            if (nm[0]) {
                crt_sprintf(name, str_at(0x56aab8), nm);
                text_draw_quads_4813a0(0, name, pos, &color, g_56a85c);
            }
            arg = t1;
            break;
        case 2:
            if (nm[0]) {
                crt_sprintf(name, str_at(0x56aab8), nm);
                text_draw_quads_4813a0(0, name, pos, &color, g_56a85c);
            }
            arg = t2;
            break;
        default:
            if (nm[0]) crt_sprintf(name, str_at(0x56aac8), nm);
            crt_sprintf(text, str_at(0x56aac0), static_cast<int>(at<uint8_t>(e, 0xe)), at<int>(e, 8));
            if (nm[0]) str_append(text, name);
            text_draw_quads_4813a0(0, text, pos, &color, g_56a85c);
            arg = t3;
            break;
    }
    reinterpret_cast<int(__cdecl*)(int, void*, int, int, int, int, int)>(at<int>(vt, 0xd4))(
        dev, vtx, static_cast<int>(0x80000004u), 1, arg, 0, -1);
    ++g_5d20f8;

    uint32_t* list = at<uint32_t*>(e, 0x28);
    if (list) {
        uint32_t line_color = 0xfffe85f2u;
        float p[3];
        uint32_t i = 0;
        if (list[0] != 0) {
            do {
                const int item = static_cast<int>(list[1 + i]);
                for (int k = 0; k < 3; ++k) at<uint32_t>(p, 4 * k) = at<uint32_t>(item, 0x5c + 4 * k);
                reinterpret_cast<int(__cdecl*)(int, void*, void*, void*, int)>(at<int>(vt, 0xe4))(dev, e + 0x10, p,
                                                                                                  &line_color, 0);
                list = at<uint32_t*>(e, 0x28);
                ++i;
            } while (i < list[0]);
        }
    }
    return at<int>(e, 0x28);
}
RE_HOOK(0x48c810, draw_marker_quad_label_48c810, "a1 44 31 5b 00 81 ec a0 02 00 00");
