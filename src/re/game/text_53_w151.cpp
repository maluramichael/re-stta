// Nachbauten aus dem Adressbereich 0x530000 bis 0x53ffff (Welle 15, Paket 9), Beleg ghidra/dump.py <adresse>.
// Eigene Datei, weil text_53.cpp parallel bearbeitet wird.
#include "re.h"

#include <windows.h>

#include <cstdint>

namespace {
template <class T = int>
T& at(void* p, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(p) + offset);
}

// Textausgabe
auto* const text_first_word_5389b0 = re::orig<char* __cdecl(char*, char**, int*)>(0x5389b0);
auto* const char_table_sum_5384f0 = re::orig<int __cdecl(uint8_t*, const uint8_t*, int)>(0x5384f0);
auto* const text_lines_draw_538950 =
    re::orig<int __cdecl(uint32_t, uint8_t*, void*, int, float, uint32_t, uint32_t, uint32_t, uint32_t)>(0x538950);
auto* const text_lines_draw_spaced_5388d0 =
    re::orig<int __cdecl(uint32_t, uint8_t*, void*, int, uint32_t, uint32_t, uint32_t, uint32_t)>(0x5388d0);
uint32_t& g_text_color_5bcb00 = re::global<uint32_t>(0x5bcb00);
uint32_t& g_color_table_5acee4 = re::global<uint32_t>(0x5acee4);  // Farbtabelle, Index = Zeichen nach '^'
const float& g_float_one = re::global<const float>(0x55c30c);    // 1.0

// Mathematik
auto* const quat_to_matrix4_53cb90 = re::orig<void __cdecl(float*, const float*)>(0x53cb90);
auto* const sqrt_guarded_53c9f0 = re::orig<float __cdecl(float)>(0x53c9f0);
auto* const fpu_atan2 = re::orig<float __cdecl(float, float)>(0x53c590);  // Ergebnis in ST0
auto* const fld_arg_jump_54e390_53c570 = re::orig<float __cdecl(float)>(0x53c570);
const float& g_float_55c3a8 = re::global<const float>(0x55c3a8);
const double& g_double_55c590 = re::global<const double>(0x55c590);
const double& g_double_55c3e0 = re::global<const double>(0x55c3e0);
const double& g_double_55c9f0 = re::global<const double>(0x55c9f0);

// Listen, Heap, Tesselationsobjekte
auto* const list_take_first = re::orig<void* __cdecl(void*)>(0x53c100);
auto* const heap_alloc = re::orig<void* __cdecl(void*, int)>(0x532310);
auto* const heap_free = re::orig<int __cdecl(void*)>(0x532420);
auto* const list_init = re::orig<int __cdecl(void*)>(0x53bf30);
auto* const list_init_unchecked = re::orig<int __cdecl(void*)>(0x53bf80);
auto* const list_push_back = re::orig<int __cdecl(void*, void*)>(0x53c0e0);
auto* const list_remove = re::orig<int __cdecl(void*)>(0x53c030);
auto* const list_first = re::orig<void* __cdecl(void*)>(0x53c140);
auto* const list_next = re::orig<void* __cdecl(void*, void*)>(0x53bf90);
auto* const list_delete = re::orig<int __cdecl(void*)>(0x53c010);
auto* const memcpy_backward_545550 = re::orig<void* __cdecl(void*, const void*, int)>(0x545550);
auto* const rotated_quad_add_53e280 = re::orig<void __cdecl(void*, float, float, float)>(0x53e280);
auto* const centroid_radius_53dfc0 = re::orig<void __cdecl(void*)>(0x53dfc0);
auto* const tess_object_rebuild_53e9d0 = re::orig<void __cdecl(void*)>(0x53e9d0);
auto* const lista8_destroy_all_53f4a0 = re::orig<int __cdecl(void*)>(0x53f4a0);
auto* const message_deliver = re::orig<int __cdecl(int to, int data, int kind, int a, int b)>(0x537db0);
uint8_t*& g_anim_table = re::global<uint8_t*>(0x869d54);

// Ein Wort für 0x538950/0x5388d0: Anfang, Länge, Breite in Pixeln, Farbe.
struct TextWord {
    char* word;
    int len;
    int width;
    uint32_t color;
};
}  // namespace

// Sammelt ab s Wörter (0x5389b0), solange die Summe aus Breiten (0x5384f0) und Wortabständen (font+0x69c) nicht über
// max_w liegt; '\n' beendet die Zeile, "^x" setzt die Farbe aus der Tabelle 0x5acee4 (auch nach 0x5bcb00). Mit a1 werden
// die Wörter gezeichnet: bei Überlauf und mehr als einem Wort im Blocksatz (0x538950, Abstand (max_w - Summe) / (n - 1)),
// sonst mit festem Abstand (0x5388d0). Rückgabe: Position nach dem letzten passenden Wort (0, wenn keins passt).
// FUNCTION: STTA 0x538a30
char* __cdecl fn_538a30(uint32_t a1, uint8_t* font, char* s, float max_w, uint32_t a5, uint32_t a6, uint32_t a7,
                        uint32_t color) {
    TextWord words[400];
    const int space = at<int>(font, 0x69c);
    char* word = nullptr;
    int len = 0;
    char* last = nullptr;
    int overflow = 0;
    int count = 0;
    int total = 0;
    int gaps = 0;
    char* cur = text_first_word_5389b0(s, &word, &len);
    if (!cur) return nullptr;
    TextWord* w = words;
    do {
        if (!word) break;
        const int width = char_table_sum_5384f0(font, reinterpret_cast<uint8_t*>(word), len);
        // FILD (Summe exakt) gegen float max_w, NaN zählt nicht als Überlauf.
        if (static_cast<double>(gaps + width + total) > static_cast<double>(max_w)) {
            overflow = 1;
            break;
        }
        last = cur;
        if (*word == '\n') break;
        if (*word == '^') {
            color = (&g_color_table_5acee4)[static_cast<int8_t>(word[1])];
            g_text_color_5bcb00 = color;
        } else {
            w->word = word;
            w->len = len;
            w->width = width;
            w->color = color;
            total += width;
            ++count;
            gaps += space;
            ++w;
        }
        cur = text_first_word_5389b0(cur, &word, &len);
    } while (cur);
    if (count == 0 || a1 == 0) return last;
    if (overflow && count != 1) {
        // x87 unter 24-Bit-FPU: (max_w - Summe) und (n - 1.0) je auf float gerundet, dann float-Division.
        const float rest = static_cast<float>(static_cast<double>(max_w) - static_cast<double>(total));
        const float div = static_cast<float>(static_cast<double>(count) - static_cast<double>(g_float_one));
        text_lines_draw_538950(a1, font, words, count, rest / div, a5, a6, a7, color);
        return last;
    }
    text_lines_draw_spaced_5388d0(a1, font, words, count, a5, a6, a7, color);
    return last;
}
RE_HOOK(0x538a30, fn_538a30, "b8 1c 19 00 00 e8 d6 5c 01 00");

// Quaternion q nach Eulerwinkeln out[0..2] (über die Matrix von 0x53cb90 und 0x53c590 = atan2). Bei cos nahe 0 (zwischen
// den Grenzen 0x55c9f0 und 0x55c3e0) gilt der Sonderfall mit out[2] = 0.
// FUNCTION: STTA 0x53d250
void __cdecl quat_to_euler_53d250(const float* q, float* out) {
    float m[16];
    quat_to_matrix4_53cb90(m, q);
    float s = m[8];
    if (!(m[8] >= g_float_55c3a8)) {
        s = -1.0f;
    } else if (m[8] > g_float_one) {
        s = 1.0f;
    }
    float c = static_cast<float>(sqrt_guarded_53c9f0(g_float_one - s * s));
    if (!(static_cast<double>(m[0]) >= g_double_55c590) && !(static_cast<double>(m[10]) >= g_double_55c590)) c = -c;
    if (!(static_cast<double>(c) > g_double_55c3e0) && static_cast<double>(c) >= g_double_55c9f0) {
        out[0] = static_cast<float>(fpu_atan2(-m[6], m[5]));
        const float r = fld_arg_jump_54e390_53c570(s);
        out[2] = 0.0f;
        out[1] = -r;
        return;
    }
    const float inv = g_float_one / c;
    out[0] = static_cast<float>(fpu_atan2(m[9] * inv, inv * m[10]));
    out[1] = static_cast<float>(fpu_atan2(s, c));
    out[2] = static_cast<float>(fpu_atan2(m[4] * inv, inv * m[0]));
}
RE_HOOK(0x53d250, quat_to_euler_53d250, "83 ec 48 8b 44 24 4c 8d 4c 24 08");

// Legt ein Tesselationsobjekt (0xe0 Byte, aus der Freiliste ctx+0x110 oder vom Heap ctx+0x100) für die Quelle src an:
// vier Eckpunkte = src+0x14, Viereck über 0x53e280 (Winkel src+0x20, Maße src+0x40/+0x44), hängt es an ctx+0x130.
// ctx = src+0xc. Rückgabe: das Objekt oder 0.
// FUNCTION: STTA 0x53e0d0
void* __cdecl fn_53e0d0(uint8_t* src, uint32_t a2, uint32_t flags, uint32_t a4, uint32_t a5,
                                             const uint32_t* offset, uint32_t a7, uint32_t a8, uint32_t a9, uint32_t a10,
                                             uint32_t a11) {
    if (!src) return nullptr;
    uint8_t* ctx = at<uint8_t*>(src, 0xc);
    if (!ctx) return nullptr;
    uint8_t* n = static_cast<uint8_t*>(list_take_first(ctx + 0x110));
    if (!n) {
        n = static_cast<uint8_t*>(heap_alloc(at<void*>(ctx, 0x100), 0xe0));
        if (!n) return nullptr;
    }
    static const int corners[4] = {0x20, 0x3c, 0x58, 0x74};
    for (int off : corners) {
        at<uint32_t>(n, off) = at<uint32_t>(src, 0x14);
        at<uint32_t>(n, off + 4) = at<uint32_t>(src, 0x18);
        at<uint32_t>(n, off + 8) = at<uint32_t>(src, 0x1c);
    }
    rotated_quad_add_53e280(n + 0x18, at<float>(src, 0x20), at<float>(src, 0x40), at<float>(src, 0x44));
    list_init(n + 0x88);
    list_init(n + 0x90);
    at<uint32_t>(n, 0x14) = a4;
    at<uint32_t>(n, 0xb0) = a7;
    at<uint8_t*>(n, 8) = src;
    if (offset) {
        flags |= 0x40;
        at<uint32_t>(n, 0xc0) = offset[0];
        at<uint32_t>(n, 0xc4) = offset[1];
        at<uint32_t>(n, 0xc8) = offset[2];
    }
    at<uint32_t>(n, 0xc) = flags;
    at<uint32_t>(n, 0xb8) = a8;
    at<uint8_t*>(n, 0x98) = ctx;
    at<uint32_t>(n, 0x9c) = 4;
    at<uint32_t>(n, 0xbc) = a5;
    if (flags & 0x10) at<uint32_t>(n, 0xb8) = 0;
    at<uint32_t>(n, 0x10) = a9;
    at<uint32_t>(n, 0xa0) = at<uint32_t>(at<uint8_t*>(src, 8), 8);
    at<uint32_t>(n, 0xb4) = a2;
    at<uint32_t>(n, 0xd4) = 0;
    at<uint32_t>(n, 0xd8) = 0;
    at<uint32_t>(n, 0xcc) = a10;
    at<uint32_t>(n, 0xd0) = a11;
    at<uint32_t>(n, 0xdc) = 0;
    centroid_radius_53dfc0(n);
    tess_object_rebuild_53e9d0(n);
    list_push_back(ctx + 0x130, n);
    return n;
}
RE_HOOK(0x53e0d0, fn_53e0d0, "53 56 57 8b 7c 24 10 33 c0");

// Wie 0x53e0d0, aber mit count Eckpunkten (je 0x1c Byte) aus verts, ohne Quellobjekt (+8 = 0).
// FUNCTION: STTA 0x53e340
void* __cdecl tess_object_create_53e340(uint8_t* ctx, const void* verts, int count, uint32_t a4, uint32_t a5,
                                        uint32_t flags, uint32_t a7, uint32_t a8, const uint32_t* offset, uint32_t a10,
                                        uint32_t a11, uint32_t a12, uint32_t a13, uint32_t a14) {
    uint8_t* n = static_cast<uint8_t*>(list_take_first(ctx + 0x110));
    if (!n) {
        n = static_cast<uint8_t*>(heap_alloc(at<void*>(ctx, 0x100), 0xe0));
        if (!n) return nullptr;
    }
    if (offset) {
        flags |= 0x40;
        at<uint32_t>(n, 0xc0) = offset[0];
        at<uint32_t>(n, 0xc4) = offset[1];
        at<uint32_t>(n, 0xc8) = offset[2];
    }
    at<uint32_t>(n, 0xb0) = a10;
    at<uint32_t>(n, 0xb8) = a11;
    if (flags & 0x10) at<uint32_t>(n, 0xb8) = 0;
    at<int>(n, 0x9c) = count;
    at<uint32_t>(n, 8) = 0;
    memcpy_backward_545550(n + 0x18, verts, count * 0x1c);
    list_init(n + 0x88);
    list_init(n + 0x90);
    at<uint32_t>(n, 0x14) = a7;
    at<uint32_t>(n, 0xa0) = a4;
    at<uint32_t>(n, 0xb4) = a5;
    at<uint32_t>(n, 0x10) = a12;
    at<uint32_t>(n, 0xc) = flags;
    at<uint8_t*>(n, 0x98) = ctx;
    at<uint32_t>(n, 0xbc) = a8;
    at<uint32_t>(n, 0xd4) = 0;
    at<uint32_t>(n, 0xd8) = 0;
    at<uint32_t>(n, 0xcc) = a13;
    at<uint32_t>(n, 0xd0) = a14;
    at<uint32_t>(n, 0xdc) = 0;
    centroid_radius_53dfc0(n);
    tess_object_rebuild_53e9d0(n);
    list_push_back(ctx + 0x130, n);
    return n;
}
RE_HOOK(0x53e340, tess_object_create_53e340, "55 56 57 8b 7c 24 10");

// Zerstört ein Tesselationsobjekt: Zusatzknoten +0xc8, Listeneintrag, Puffer +0xe8/+0xdc/+0xec/+0xf0, Einträge mit
// +0x10 == p in der Liste owner+0x38 (owner = +0xe4, dessen Zähler +0x10 sinkt), 0x53f4a0, das Objekt selbst. Meldet
// Nachricht 9 an +0x9c und senkt den Zähler +0xb0 des Animationssatzes +0x14 (liest +0x14 wie das Original nach der
// Freigabe). Rückgabe 1, wenn alle Teilschritte gelangen.
// FUNCTION: STTA 0x53f2e0
int __cdecl fn_53f2e0(uint8_t* p) {
    int ok = 1;
    if (!p) return ok;
    const int target = at<int>(p, 0x9c);
    uint8_t* owner = at<uint8_t*>(p, 0xe4);
    if (at<void*>(p, 0xc8)) {
        list_remove(at<void*>(p, 0xc8));
        heap_free(at<void*>(p, 0xc8));
        at<void*>(p, 0xc8) = nullptr;
    }
    if (list_remove(p) == 0) ok = 0;
    if (owner) at<int>(owner, 0x10) -= 1;
    if (at<void*>(p, 0xe8) && heap_free(at<void*>(p, 0xe8)) == 0) ok = 0;
    if (at<uint8_t*>(p, 0xdc)) {
        const uint32_t n = at<uint32_t>(g_anim_table, at<int>(p, 0x14) * 0xb4 + 0x20);
        for (uint32_t i = 0; i < n; ++i) list_init_unchecked(at<uint8_t*>(p, 0xdc) + i * 8);
        heap_free(at<void*>(p, 0xdc));
    }
    if (at<void*>(p, 0xec)) {
        heap_free(at<void*>(p, 0xec));
        at<void*>(p, 0xec) = nullptr;
    }
    if (at<void*>(p, 0xf0)) {
        heap_free(at<void*>(p, 0xf0));
        at<void*>(p, 0xf0) = nullptr;
    }
    if (owner) {
        uint8_t* list = owner + 0x38;
        uint8_t* e = static_cast<uint8_t*>(list_first(list));
        while (e) {
            uint8_t* next = static_cast<uint8_t*>(list_next(list, e));
            if (at<uint8_t*>(e, 0x10) == p) list_delete(e);
            e = next;
        }
    }
    if (lista8_destroy_all_53f4a0(p) == 0) ok = 0;
    if (heap_free(p) == 0) ok = 0;
    if (target) message_deliver(target, 0, 9, reinterpret_cast<int>(p), 0);
    at<int>(g_anim_table, at<int>(p, 0x14) * 0xb4 + 0xb0) -= 1;
    return ok;
}
RE_HOOK(0x53f2e0, fn_53f2e0, "83 ec 08 53 55 56 8b 74 24 18");
