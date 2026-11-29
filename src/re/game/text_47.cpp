// Nachbauten aus dem Adressbereich 0x470000 bis 0x47ffff, Beleg ghidra/dump.py <adresse>.
#include "re.h"

#include <windows.h>

#include <cstdint>

namespace {
template <class T = int>
T& at(void* p, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(p) + offset);
}
auto* const input_dispatch = re::orig<int __cdecl(int target, int kind, int a, int b)>(0x5381c0);
int& g_5b1c28 = re::global<int>(0x5b1c28);
}  // namespace

// FUNCTION: STTA 0x479fe0
int __cdecl input_dispatch_14_479fe0(uint32_t a) {
    if (a >= 0x1f) return 0;
    return input_dispatch(g_5b1c28, 0x14, static_cast<int>(a), 0);
}
RE_HOOK(0x479fe0, input_dispatch_14_479fe0, "8b 4c 24 04 33 c0");

// FUNCTION: STTA 0x47a150
int __cdecl input_dispatch_16_47a150(int a, int b) { return input_dispatch(g_5b1c28, 0x16, a, b); }
RE_HOOK(0x47a150, input_dispatch_16_47a150, "8b 44 24 08 8b 4c 24 04");

// FUNCTION: STTA 0x47a170
int __cdecl input_dispatch_17_47a170(int a) {
    input_dispatch(g_5b1c28, 0x17, a, 0);
    return a;
}
RE_HOOK(0x47a170, input_dispatch_17_47a170, "a1 28 1c 5b 00 56");

// FUNCTION: STTA 0x47efe0
void* __cdecl copy_pos_47efe0(void* p) {
    int x = at<int>(p, 0x120);
    int y = at<int>(p, 0x124);
    at<int>(p, 0x14) = x;
    at<int>(p, 0x18) = y;
    at<int>(p, 0x24) = 4;
    at<int>(p, 0x28) = 1;
    return p;
}
RE_HOOK(0x47efe0, copy_pos_47efe0, "8b 44 24 04 8b 88 20 01 00 00");

// FUNCTION: STTA 0x47f180
void* __cdecl clear_pos_47f180(void* p) {
    at<int>(p, 0x14) = 0;
    at<int>(p, 0x18) = 0;
    at<int>(p, 0x1c) = 0;
    at<int>(p, 0x20) = 0;
    at<int>(p, 0x24) = 4;
    at<int>(p, 0x28) = 0;
    return p;
}
RE_HOOK(0x47f180, clear_pos_47f180, "8b 44 24 04 33 c9");

namespace {
auto* const list_first = re::orig<void* __cdecl(void*)>(0x53c140);
auto* const list_next = re::orig<void* __cdecl(void*, void*)>(0x53bf90);
auto* const renderer_table = re::orig<uint8_t* __cdecl()>(0x402460);
auto* const display_get = re::orig<int __cdecl()>(0x402450);
}  // namespace

// 31 Cursor-Sprites (Namen in der Tabelle ab 0x565e98, Schritt 0x24) über den Renderer (Tabelle +0x7c) nach p+0x20 laden.
// FUNCTION: STTA 0x47a190
int __cdecl load_cursor_sprites_47a190(void* p) {
    int r = 0;
    int* dst = &at<int>(p, 0x20);
    const uint8_t* entry = reinterpret_cast<const uint8_t*>(0x565e98);
    do {
        uint8_t* rt = renderer_table();
        using LoadFn = int(__cdecl*)(int display, int name, void* dst, int flag);
        r = reinterpret_cast<LoadFn>(at<uintptr_t>(rt, 0x7c))(display_get(), *reinterpret_cast<const int*>(entry), dst, 1);
        entry += 0x24;
        ++dst;
    } while (reinterpret_cast<intptr_t>(entry) < 0x5662f4);
    return r;
}
RE_HOOK(0x47a190, load_cursor_sprites_47a190, "8b 44 24 04 53 56 57 be 98 5e 56 00");

// Klasse 1 (unter DAT_0055c764), 3 (über DAT_0055c760) oder 2 für den Wert bei +0x38.
// FUNCTION: STTA 0x47a6f0
int __cdecl value_class_47a6f0(void* p) {
    float v = at<float>(p, 0x38);
    if (!(v >= re::global<float>(0x55c764))) return 1;
    return v > re::global<float>(0x55c760) ? 3 : 2;
}
RE_HOOK(0x47a6f0, value_class_47a6f0, "8b 4c 24 04 d9 41 38");

// Setzt +0x38 je nach Klasse 1, 2, 3 auf 15.0f, 32.5f, 50.0f (Bitmuster 0x41700000, 0x42020000, 0x42480000).
// FUNCTION: STTA 0x47a730
void __cdecl set_value_by_class_47a730(void* p, int cls) {
    if (cls == 1) at<uint32_t>(p, 0x38) = 0x41700000;
    else if (cls == 2) at<uint32_t>(p, 0x38) = 0x42020000;
    else if (cls == 3) at<uint32_t>(p, 0x38) = 0x42480000;
}
RE_HOOK(0x47a730, set_value_by_class_47a730, "8b 44 24 08 48 74 1e 48");

// FUNCTION: STTA 0x47a770
int __cdecl dispatch_614_47a770(void* p) {
    at<uint32_t>(p, 0) |= 1;
    int r = input_dispatch(at<int>(at<void*>(p, 0x34), 8), 0x614, 1, 0);
    at<int>(p, 0x38) = 0;
    return r;
}
RE_HOOK(0x47a770, dispatch_614_47a770, "56 8b 74 24 08 6a 00 6a 01");

// Knoten der Liste ab +0x10 mit Feld +8 == v.
// FUNCTION: STTA 0x47a8b0
void* __cdecl list_find_by_8_47a8b0(void* p, int v) {
    void* list = &at<uint8_t>(p, 0x10);
    for (void* n = list_first(list); n; n = list_next(list, n))
        if (at<int>(n, 8) == v) return n;
    return nullptr;
}
RE_HOOK(0x47a8b0, list_find_by_8_47a8b0, "8b 44 24 04 56 57 8d 70 10");

// In der Liste ab +0x18 den Knoten finden, dessen Objekt (+8) im Feld +0x10 v hat: Ergebnis Knotenfeld +0xc.
// FUNCTION: STTA 0x47a8f0
int __cdecl list_value_by_obj_10_47a8f0(void* p, int v) {
    void* list = &at<uint8_t>(p, 0x18);
    for (void* n = list_first(list); n; n = list_next(list, n))
        if (at<int>(at<void*>(n, 8), 0x10) == v) return at<int>(n, 0xc);
    return 0;
}
RE_HOOK(0x47a8f0, list_value_by_obj_10_47a8f0, "8b 44 24 04 56 57 8d 70 18");

// Nachricht 0x615 an jeden Eintrag (+8) der Liste ab +0x10.
// FUNCTION: STTA 0x47aad0
int __cdecl dispatch_615_all_47aad0(void* p) {
    void* list = &at<uint8_t>(p, 0x10);
    for (void* n = list_first(list); n; n = list_next(list, n)) input_dispatch(at<int>(n, 8), 0x615, 0, 0);
    return 0;
}
RE_HOOK(0x47aad0, dispatch_615_all_47aad0, "8b 44 24 04 56 57 8d 78 10");

// *p auf [lo, hi] begrenzen (Bits des Grenzwerts werden unverändert kopiert).
// FUNCTION: STTA 0x47b3f0
void __cdecl clamp_float_47b3f0(float* p, float lo, float hi) {
    if (!(*p >= lo)) {  // wie im Original auch bei NaN
        *reinterpret_cast<uint32_t*>(p) = *reinterpret_cast<uint32_t*>(&lo);
    } else if (*p > hi) {
        *reinterpret_cast<uint32_t*>(p) = *reinterpret_cast<uint32_t*>(&hi);
    }
}
RE_HOOK(0x47b3f0, clamp_float_47b3f0, "8b 4c 24 04 d9 01 d8 5c 24 08");

// Position (+0x10, +0x14) um len in Richtung Winkel +0x4c verschieben (x87 bitgleich, cos/sin über die Originalfunktionen).
// FUNCTION: STTA 0x47bca0
__declspec(naked) void __cdecl move_by_angle_47bca0(float len, void* p) {
    __asm {
        sub esp, 8
        push esi
        mov esi, [esp + 0x14]
        mov eax, [esi + 0x4c]
        push eax
        mov edx, 0x53c9d0
        call edx
        fmul dword ptr [esp + 0x14]
        mov ecx, [esi + 0x4c]
        push ecx
        fstp dword ptr [esp + 0xc]
        mov edx, 0x53c9e0
        call edx
        fmul dword ptr [esp + 0x18]
        fld dword ptr [esp + 0xc]
        fadd dword ptr [esi + 0x10]
        add esp, 8
        fstp dword ptr [esi + 0x10]
        fadd dword ptr [esi + 0x14]
        fstp dword ptr [esi + 0x14]
        pop esi
        add esp, 8
        ret
    }
}
RE_HOOK(0x47bca0, move_by_angle_47bca0, "83 ec 08 56 8b 74 24 14");

// Schritt *a auf *b zu: bei Abstand innerhalb +-eps auf *b setzen und *cnt erhöhen, sonst *a += d * k (x87 bitgleich).
// FUNCTION: STTA 0x47c160
__declspec(naked) void __cdecl approach_47c160(float* a, float* b, float eps, float k, int* cnt) {
    __asm {
        mov edx, [esp + 8]
        mov ecx, [esp + 4]
        fld dword ptr [edx]
        fsub dword ptr [ecx]
        fcom dword ptr [esp + 0xc]
        fnstsw ax
        test ah, 1
        jz Lstep
        fld dword ptr [esp + 0xc]
        fchs
        fld st(1)
        fcompp
        fnstsw ax
        test ah, 0x41
        jnz Lstep
        mov eax, [edx]
        mov [ecx], eax
        mov eax, [esp + 0x14]
        fstp st(0)
        inc dword ptr [eax]
        ret
    Lstep:
        fmul dword ptr [esp + 0x10]
        fadd dword ptr [ecx]
        fstp dword ptr [ecx]
        ret
    }
}
RE_HOOK(0x47c160, approach_47c160, "8b 54 24 08 8b 4c 24 04 d9 02 d8 21");

namespace {
auto* const list_push_back = re::orig<int __cdecl(void*, void*)>(0x53c0e0);
auto* const global_5b7ecc_get = re::orig<int __cdecl()>(0x4f0030);
uint32_t& g_5b1cd8 = re::global<uint32_t>(0x5b1cd8);
uint32_t& g_5b1cdc = re::global<uint32_t>(0x5b1cdc);
float& g_5b1ec0 = re::global<float>(0x5b1ec0);
float& g_5b1ec4 = re::global<float>(0x5b1ec4);
}  // namespace

// 0, wenn beide Zähler (als Zahl, 64-Bit-FILD) gleich den Float-Werten bei 0x5b1ec0/0x5b1ec4 sind (NaN gilt wie im
// Original als gleich: FCOMP + TEST AH,0x40), sonst 1.
// FUNCTION: STTA 0x47a590
int __cdecl counters_differ_47a590() {
    double a = static_cast<double>(g_5b1cd8);
    double fa = g_5b1ec0;
    if (!(a == fa || fa != fa)) return 1;
    double b = static_cast<double>(g_5b1cdc);
    double fb = g_5b1ec4;
    if (!(b == fb || fb != fb)) return 1;
    return 0;
}
RE_HOOK(0x47a590, counters_differ_47a590, "83 ec 08 a1 d8 1c 5b 00 33 c9");

// Eintrag in die Liste bei a+0x18 einsortieren: vor den ersten Knoten, dessen Wert (Knoten+8, Feld +0x58) kleiner als
// der des Eintrags ist, sonst hinten anhängen. Rückgabe wie list_push_back.
// FUNCTION: STTA 0x47a7a0
int __cdecl list_insert_sorted_47a7a0(void* a, void* item) {
    void* l = static_cast<uint8_t*>(a) + 0x18;
    void* n = list_first(l);
    int key = at<int>(at<void*>(item, 8), 0x58);
    while (n) {
        if (key > at<int>(at<void*>(n, 8), 0x58)) return list_push_back(n, item);
        n = list_next(l, n);
    }
    return list_push_back(l, item);
}
RE_HOOK(0x47a7a0, list_insert_sorted_47a7a0, "8b 44 24 04 53 56 57 8d 70 18");

// o+0x10 += cos(o+0x4c + k) * d, o+0x14 += sin(o+0x4c + k) * d (k = Float bei 0x55c3c0; x87 wie im Original).
// FUNCTION: STTA 0x47bc50
__declspec(naked) void __cdecl move_by_angle_47bc50(float d, void* o) {
    __asm {
        sub esp, 8
        push esi
        mov esi, dword ptr [esp + 0x14]
        push ecx
        mov eax, 0x55c3c0
        fld dword ptr [esi + 0x4c]
        fadd dword ptr [eax]
        fstp dword ptr [esp]
        mov eax, 0x53c9d0
        call eax
        fmul dword ptr [esp + 0x14]
        fstp dword ptr [esp + 8]
        mov eax, 0x55c3c0
        fld dword ptr [esi + 0x4c]
        fadd dword ptr [eax]
        fstp dword ptr [esp]
        mov eax, 0x53c9e0
        call eax
        fmul dword ptr [esp + 0x14]
        fld dword ptr [esp + 8]
        fadd dword ptr [esi + 0x10]
        add esp, 4
        fstp dword ptr [esi + 0x10]
        fadd dword ptr [esi + 0x14]
        fstp dword ptr [esi + 0x14]
        pop esi
        add esp, 8
        ret
    }
}
RE_HOOK(0x47bc50, move_by_angle_47bc50, "83 ec 08 56 8b 74 24 14 51");

// Nachricht 0x626 an global_5b7ecc: Wert -10, wenn o+0x29c > 0, 10, wenn < 0, sonst nichts (Rückgabe 0).
// FUNCTION: STTA 0x47ece0
int __cdecl send_626_by_sign_47ece0(int a, void* o) {
    int s = at<int>(o, 0x29c);
    int v;
    if (s > 0) {
        v = -10;
    } else if (s < 0) {
        v = 10;
    } else {
        return 0;
    }
    (void)a;
    return input_dispatch(global_5b7ecc_get(), 0x626, reinterpret_cast<int>(&v), 0);
}
RE_HOOK(0x47ece0, send_626_by_sign_47ece0, "8b 44 24 08 8b 80 9c 02 00 00");

// o+0x28c und o+0x290 (vorzeichenlos) als Float nach a+0x14 und a+0x18, a+0x24 = 4, a+0x28 = 1. Rückgabe a.
// FUNCTION: STTA 0x47ef90
void* __cdecl set_size_from_47ef90(void* a, void* o) {
    at<float>(a, 0x14) = static_cast<float>(at<uint32_t>(o, 0x28c));
    uint32_t h = at<uint32_t>(o, 0x290);
    at<int>(a, 0x24) = 4;
    at<int>(a, 0x28) = 1;
    at<float>(a, 0x18) = static_cast<float>(h);
    return a;
}
RE_HOOK(0x47ef90, set_size_from_47ef90, "83 ec 08 8b 4c 24 10 33 d2");
