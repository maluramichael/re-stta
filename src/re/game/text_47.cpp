// Nachbauten aus dem Adressbereich 0x470000 bis 0x47ffff, Beleg ghidra/dump.py <adresse>.
#include "re.h"

#include <windows.h>

#include <cstdint>
#include <cstring>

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
int __cdecl input_dispatch_16_47a150(int a, int b) {
    return input_dispatch(g_5b1c28, 0x16, a, b);
}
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

// 31 Cursor-Sprites (Namen in der Tabelle ab 0x565e98, Schritt 0x24) über den Renderer (Tabelle +0x7c) nach p+0x20
// laden.
// FUNCTION: STTA 0x47a190
int __cdecl load_cursor_sprites_47a190(void* p) {
    int r = 0;
    int* dst = &at<int>(p, 0x20);
    const uint8_t* entry = reinterpret_cast<const uint8_t*>(0x565e98);
    do {
        uint8_t* rt = renderer_table();
        using LoadFn = int(__cdecl*)(int display, int name, void* dst, int flag);
        r = reinterpret_cast<LoadFn>(at<uintptr_t>(rt, 0x7c))(display_get(), *reinterpret_cast<const int*>(entry), dst,
                                                              1);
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
    if (cls == 1)
        at<uint32_t>(p, 0x38) = 0x41700000;
    else if (cls == 2)
        at<uint32_t>(p, 0x38) = 0x42020000;
    else if (cls == 3)
        at<uint32_t>(p, 0x38) = 0x42480000;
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

// Position (+0x10, +0x14) um len in Richtung Winkel +0x4c verschieben (x87 bitgleich, cos/sin über die
// Originalfunktionen).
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

namespace {
auto* const list_free_all = re::orig<int __cdecl(void*)>(0x53bf50);
auto* const list_delete = re::orig<int __cdecl(void*)>(0x53c010);
auto* const heap_alloc = re::orig<void* __cdecl(int heap, int size)>(0x532310);
auto* const frame_start_seconds = re::orig<float __cdecl()>(0x533ec0);
auto* const frame_seconds_avg = re::orig<float __cdecl()>(0x533f10);
int& g_main_heap = re::global<int>(0x869d3c);
const float& g_volume_min = re::global<const float>(0x55c324);
void* ptr_at(void* p, int offset) {
    return static_cast<uint8_t*>(p) + offset;
}
}  // namespace

// Drehung aus dem Vektor v (x, y) berechnen: Winkel = atan2(-x, y) mal Konstante 0x55c308 plus 0x55c338, Sinus und
// Kosinus nach +0x2c/+0x30 des Eintrags base[0x4c/4 + index], +0x24/+0x28 = 0. x87 bitgleich.
// FUNCTION: STTA 0x4712e0
__declspec(naked) void __cdecl dir_sincos_set_4712e0(void* base, int index, float* v) {
    __asm {
        mov eax, [esp + 0xc]
        push ebx
        push esi
        push edi
        mov ecx, [eax + 4]
        fld dword ptr [eax]
        push ecx
        push ecx
        fchs
        fstp dword ptr [esp]
        mov eax, 0x53c590
        call eax
        fmul dword ptr ds:[0x55c308]
        mov esi, [esp + 0x18]
        mov edi, [esp + 0x1c]
        xor eax, eax
        fadd dword ptr ds:[0x55c338]
        mov edx, [esi + edi * 4 + 0x4c]
        mov [edx + 0x24], eax
        mov ecx, [esi + edi * 4 + 0x4c]
        fstp dword ptr [esp + 0x20]
        mov ebx, [esp + 0x20]
        mov [ecx + 0x28], eax
        push ebx
        mov eax, 0x53c9e0
        call eax
        mov edx, [esi + edi * 4 + 0x4c]
        push ebx
        fstp dword ptr [edx + 0x2c]
        mov eax, 0x53c9d0
        call eax
        mov eax, [esi + edi * 4 + 0x4c]
        add esp, 0x10
        fstp dword ptr [eax + 0x30]
        pop edi
        pop esi
        pop ebx
        ret
    }
}
RE_HOOK(0x4712e0, dir_sincos_set_4712e0, "8b 44 24 0c 53 56 57 8b 48 04 d9 00");

// Liste a+0x20 leeren und mit Kopien (0xc Byte, +8 = Wert +8) der Knoten aus a+0x18 füllen, deren Wert +0xc gleich
// b->+8 ist; danach a+0x34 = b. Rückgabe wie im Original: b bei leerer Quellliste, sonst 0.
// FUNCTION: STTA 0x47a5f0
int __cdecl list_filter_copy_47a5f0(void* a, void* b) {
    list_free_all(ptr_at(a, 0x20));
    void* source = ptr_at(a, 0x18);
    void* first = list_first(source);
    for (void* n = first; n; n = list_next(source, n)) {
        if (at<int>(n, 0xc) == at<int>(b, 8)) {
            void* copy = heap_alloc(g_main_heap, 0xc);
            at<int>(copy, 8) = at<int>(n, 8);
            list_push_back(ptr_at(a, 0x20), copy);
        }
    }
    at<void*>(a, 0x34) = b;
    return first ? 0 : static_cast<int>(reinterpret_cast<intptr_t>(b));
}
RE_HOOK(0x47a5f0, list_filter_copy_47a5f0, "53 55 8b 6c 24 0c 56 57 8d 7d 20 57");

// Einträge der Liste p+0x28 löschen, sobald Start (+0x18) + Dauer (+0x1c) vor der Frame-Startzeit liegt und entweder
// +0x20 != 1 ist oder der Rest (+0x14, um die Frame-Zeit gesenkt) die Untergrenze erreicht hat; danach werden auch alle
// weiteren Einträge gelöscht.
// FUNCTION: STTA 0x47a670
void __cdecl list_expire_47a670(void* p) {
    const float now = frame_start_seconds();
    bool sticky = false;
    void* list = ptr_at(p, 0x28);
    for (void* n = list_first(list); n; n = list_next(list, n)) {
        bool remove = sticky;
        if (!(at<float>(n, 0x1c) + at<float>(n, 0x18) >= now)) {
            bool force = true;
            if (at<int>(n, 0x20) == 1) {
                const float rest = at<float>(n, 0x14) - frame_seconds_avg();
                at<float>(n, 0x14) = rest;
                if (rest > g_volume_min) force = false;
            }
            if (force) {
                sticky = true;
                remove = true;
            }
        }
        if (remove) list_delete(n);
    }
}
RE_HOOK(0x47a670, list_expire_47a670, "51 53 56 57 e8 47 98 0b 00");

// Größe aus b (+0x28c, +0x290, vorzeichenlose Zahlen) als float nach a+0x1c/+0x20; Zustand +0x24 (1 bis 4) aus dem
// Vergleich mit den Grenzen +0x14/+0x18: x <= +0x14 und y < +0x18: 2, x <= und sonst: 3, sonst y <: 1, sonst 4.
// FUNCTION: STTA 0x47f010
void __cdecl size_state_47f010(void* a, void* b) {
    const uint32_t xi = at<uint32_t>(b, 0x28c);
    const uint32_t yi = at<uint32_t>(b, 0x290);
    const float x = static_cast<float>(static_cast<int64_t>(xi));
    at<float>(a, 0x1c) = x;
    at<float>(a, 0x20) = static_cast<float>(static_cast<int64_t>(yi));
    const bool x_le = !(x > at<float>(a, 0x14));
    // y wird im Original ungerundet (x87) verglichen
    const bool y_lt = !(static_cast<double>(static_cast<int64_t>(yi)) >= static_cast<double>(at<float>(a, 0x18)));
    at<int>(a, 0x24) = x_le ? (y_lt ? 2 : 3) : (y_lt ? 1 : 4);
}
RE_HOOK(0x47f010, size_state_47f010, "83 ec 08 8b 44 24 10 8b 4c 24 0c");

// Je nach Zustand +0x24 (1 bis 4) vier der Werte +0x14, +0x18, +0x1c, +0x20 als zwei Paare nach out1 und out2 legen.
// Rückgabe: zuletzt gelesener Wert (+0x18 bei 1 und 2, +0x20 bei 3 und 4), sonst das Objekt.
// FUNCTION: STTA 0x47f1a0
int __cdecl fields_select_47f1a0(void* a, int* out1, int* out2) {
    switch (at<int>(a, 0x24)) {
        case 1:
            out1[0] = at<int>(a, 0x14);
            out1[1] = at<int>(a, 0x20);
            out2[0] = at<int>(a, 0x1c);
            out2[1] = at<int>(a, 0x18);
            return at<int>(a, 0x18);
        case 2:
            out1[0] = at<int>(a, 0x1c);
            out1[1] = at<int>(a, 0x20);
            out2[0] = at<int>(a, 0x14);
            out2[1] = at<int>(a, 0x18);
            return at<int>(a, 0x18);
        case 3:
            out1[0] = at<int>(a, 0x1c);
            out1[1] = at<int>(a, 0x18);
            out2[0] = at<int>(a, 0x14);
            out2[1] = at<int>(a, 0x20);
            return at<int>(a, 0x20);
        case 4:
            out1[0] = at<int>(a, 0x14);
            out1[1] = at<int>(a, 0x18);
            out2[0] = at<int>(a, 0x1c);
            out2[1] = at<int>(a, 0x20);
            return at<int>(a, 0x20);
        default:
            return static_cast<int>(reinterpret_cast<intptr_t>(a));
    }
}
RE_HOOK(0x47f1a0, fields_select_47f1a0, "8b 44 24 04 8b 48 24 49 83 f9 03");

// ---- Runde w8_2 (Pakete 0x47)

namespace {
auto* const heap_alloc_zero = re::orig<void* __cdecl(int heap, int size)>(0x5323e0);
auto* const table_560990_entry = re::orig<void* __cdecl(int)>(0x403600);
auto* const entry_resort_5365e0 = re::orig<int __cdecl(void*, int)>(0x5365e0);
auto* const list_foreach_named_488170 = re::orig<int __cdecl(void*, const char*, void*, int)>(0x488170);
auto* const list_foreach_others_48d950 = re::orig<int __cdecl(void*, void*, void*, int)>(0x48d950);
auto* const send_11b_49adc0 = re::orig<void* __cdecl()>(0x49adc0);
auto* const vec3_dist_sq_53c960 = re::orig<double __cdecl(const float*, const float*)>(0x53c960);
int& g_5b1eb0 = re::global<int>(0x5b1eb0);
void*& g_5b1c30 = re::global<void*>(0x5b1c30);
void*& g_node_5d20fc = re::global<void*>(0x5d20fc);
const float& g_float_55c740 = re::global<const float>(0x55c740);
const float& g_float_55c438 = re::global<const float>(0x55c438);
}  // namespace

// Leitet an input_dispatch_17_47a170 weiter.
// FUNCTION: STTA 0x47a510
int __cdecl call_47a170_47a510(int a) {
    return input_dispatch_17_47a170(a);
}
RE_HOOK(0x47a510, call_47a170_47a510, "8b 44 24 04 50 e8 56 fc ff ff 59 c3");

// g_5b1eb0 auf v setzen, Feld +0x10 des Eintrags v der Tabelle 0x560990 in den Knoten g_5b1c30 eintragen
// (entry_resort_5365e0). Rückgabe: alter Wert von g_5b1eb0.
// FUNCTION: STTA 0x47a560
int __cdecl swap_5b1eb0_resort_47a560(int v) {
    const int old = g_5b1eb0;
    g_5b1eb0 = v;
    const int x = at<int>(table_560990_entry(v), 0x10);
    entry_resort_5365e0(g_5b1c30, x);
    return old;
}
RE_HOOK(0x47a560, swap_5b1eb0_resort_47a560, "8b 44 24 04 56 8b 35 b0 1e 5b 00 50");

// Für die Einträge mit den Namen bei 0x565844 und 0x565840 in der Liste g_5d20fc die Callbacks 0x471cb0 und
// 0x471d00 mit Parameter a rufen. Rückgabe: Ergebnis des zweiten Aufrufs (immer 0).
// FUNCTION: STTA 0x471c70
int __cdecl foreach_named_pair_471c70(int a) {
    list_foreach_named_488170(g_node_5d20fc, reinterpret_cast<const char*>(0x565844), reinterpret_cast<void*>(0x471cb0),
                              a);
    return list_foreach_named_488170(g_node_5d20fc, reinterpret_cast<const char*>(0x565840),
                                     reinterpret_cast<void*>(0x471d00), a);
}
RE_HOOK(0x471c70, foreach_named_pair_471c70, "a1 fc 20 5d 00 56 8b 74 24 08 56");

// Wert v in die sortierte Liste a+0x18 aufnehmen (neuer Knoten mit 0x10 Byte, Wert +8), wenn er dort noch nicht steht.
// FUNCTION: STTA 0x47a800
int __cdecl list_add_unique_47a800(void* a, int v) {
    void* l = static_cast<uint8_t*>(a) + 0x18;
    void* n = list_first(l);
    if (n) {
        bool found = false;
        do {
            if (at<int>(n, 8) == v) found = true;
            n = list_next(l, n);
        } while (n);
        if (found) return 0;
    }
    void* e = heap_alloc_zero(at<int>(a, 8), 0x10);
    at<int>(e, 8) = v;
    at<int>(e, 0xc) = 0;
    return list_insert_sorted_47a7a0(a, e);
}
RE_HOOK(0x47a800, list_add_unique_47a800, "53 8b 5c 24 08 55 56 8d 73 18 57 56");

// Bei a+0x104 == 1 *out auf 7 (a+0x10c == 0) oder 6 (a+0x10c == 1) setzen, sonst auf 0; bei Änderung vorher
// input_dispatch_14_479fe0 mit dem neuen Wert rufen. Rückgabe wie im Original (EAX am Ende).
// FUNCTION: STTA 0x47e8a0
int __cdecl mode_set_47e8a0(void* a, int, int* out) {
    if (at<int>(a, 0x104) == 1) {
        const int v = at<int>(a, 0x10c);
        if (v == 0) {
            int r = 0;
            if (*out != 7) r = input_dispatch_14_479fe0(7);
            *out = 7;
            return r;
        }
        if (v - 1 == 0) {
            int r = 0;
            if (*out != 6) r = input_dispatch_14_479fe0(6);
            *out = 6;
            return r;
        }
        return v - 1;
    }
    int r = static_cast<int>(reinterpret_cast<intptr_t>(a));
    if (*out != 0) r = input_dispatch_14_479fe0(0);
    *out = 0;
    return r;
}
RE_HOOK(0x47e8a0, mode_set_47e8a0, "8b 44 24 04 56 83 b8 04 01 00 00 01");

// Listen-Callback: liefert input_dispatch(b+0xcc, 0x255) etwas ungleich 0 und ist das Abstandsquadrat der Positionen
// a+0x20 und b+0x20 nicht größer als die Schwelle (a+0x1c == 0x2b: 0x55c740, sonst 0x55c438; NaN zählt als nicht
// größer), dann *out = 1 und Rückgabe -1; sonst 1.
// FUNCTION: STTA 0x474690
int __cdecl dist_check_cb_474690(void* a, void* b, int* out) {
    if (input_dispatch(at<int>(b, 0xcc), 0x255, 0, 0)) {
        const float* pa = reinterpret_cast<const float*>(static_cast<uint8_t*>(a) + 0x20);
        const float* pb = reinterpret_cast<const float*>(static_cast<uint8_t*>(b) + 0x20);
        const float limit = at<int>(a, 0x1c) == 0x2b ? g_float_55c740 : g_float_55c438;
        if (!(vec3_dist_sq_53c960(pa, pb) > static_cast<double>(limit))) {
            *out = 1;
            return -1;
        }
    }
    return 1;
}
RE_HOOK(0x474690, dist_check_cb_474690, "56 8b 74 24 0c 6a 00 6a 00");

// Der Callback 0x47dea0 ermittelt über list_foreach_others_48d950 in limit einen Wert (Start 99999). Ist er höchstens
// 10, wird das Maximum von Feld +0xbc (auf int abgeschnitten) der Einträge mit Flag 0x800000 in der Liste von
// send_11b_49adc0 (+0xc) gebildet; Ergebnis 1, wenn dieses Maximum >= limit ist. 0 bei p == 0 oder Bit 31 in p+0xc.
// FUNCTION: STTA 0x47de00
int __cdecl max_ftol_check_47de00(void* p) {
    int best = 0;
    int limit = 99999;
    if (!p) return 0;
    if (at<uint32_t>(p, 0xc) & 0x80000000u) return 0;
    list_foreach_others_48d950(g_node_5d20fc, p, reinterpret_cast<void*>(0x47dea0), reinterpret_cast<int>(&limit));
    if (limit > 10) return 0;
    void* l = static_cast<uint8_t*>(send_11b_49adc0()) + 0xc;
    for (void* n = list_first(l); n; n = list_next(l, n)) {
        if (at<uint32_t>(n, 0x18) & 0x800000u) {
            const int v = static_cast<int>(at<float>(n, 0xbc));
            if (v > best) best = v;
        }
    }
    return best >= limit ? 1 : 0;
}
RE_HOOK(0x47de00, max_ftol_check_47de00, "51 8b 44 24 08 53 33 db");

// Position +0x28..0x30 aus Mittelpunkt +0x10..0x18 und Winkeln +0x1c/+0x20 mit Radius (Objekt +8 -> +0x38).
// FUNCTION: STTA 0x47c790
__declspec(naked) void __cdecl orbit_pos_47c790(void* p) {
    __asm {
        sub esp, 0x18
        push esi
        mov esi, dword ptr [esp + 0x20]
        push edi
        mov eax, dword ptr [esi + 0x20]
        mov edi, dword ptr [esi + 0x8]
        push eax
        mov eax, 0x53c9e0
        call eax
        mov ecx, dword ptr [esi + 0x20]
        fstp st(0)
        push ecx
        mov eax, 0x53c9d0
        call eax
        mov edx, dword ptr [esi + 0x20]
        fstp dword ptr [esp + 0x14]
        push edx
        mov eax, 0x53c9d0
        call eax
        mov eax, dword ptr [esi + 0x20]
        fstp st(0)
        push eax
        mov eax, 0x53c9e0
        call eax
        mov ecx, dword ptr [esi + 0x1c]
        fstp dword ptr [esp + 0x20]
        push ecx
        mov eax, 0x53c9d0
        call eax
        mov edx, dword ptr [esi + 0x1c]
        fstp st(0)
        push edx
        mov eax, 0x53c9e0
        call eax
        fmul dword ptr [esp + 0x24]
        mov eax, dword ptr [esi + 0x1c]
        push eax
        fchs
        fstp dword ptr [esp + 0x24]
        mov eax, 0x53c9e0
        call eax
        mov ecx, dword ptr [esi + 0x1c]
        fstp st(0)
        push ecx
        mov eax, 0x53c9d0
        call eax
        fmul dword ptr [esp + 0x2c]
        fld dword ptr [esp + 0x28]
        fmul dword ptr [edi + 0x38]
        add esp, 0x20
        fstp dword ptr [esp + 0x14]
        fmul dword ptr [edi + 0x38]
        fld dword ptr [esp + 0x10]
        fmul dword ptr [edi + 0x38]
        pop edi
        fstp dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x10]
        fadd dword ptr [esi + 0x10]
        fstp dword ptr [esi + 0x28]
        fadd dword ptr [esi + 0x14]
        fstp dword ptr [esi + 0x2c]
        fld dword ptr [esp + 0x18]
        fadd dword ptr [esi + 0x18]
        fstp dword ptr [esi + 0x30]
        pop esi
        add esp, 0x18
        ret
    }
}
RE_HOOK(0x47c790, orbit_pos_47c790, "83 ec 18 56 8b 74 24 20 57 8b 46 20");

// Mittelpunkt der Positionen aller Einträge der Liste (p->+8 -> +0x20) nach +0x10..0x18, z plus Konstante 0x55c358.
// FUNCTION: STTA 0x47c5b0
__declspec(naked) void __cdecl centroid_47c5b0(void* p) {
    __asm {
        sub esp, 0x14
        push ebx
        mov ebx, dword ptr [esp + 0x1c]
        push esi
        push edi
        mov eax, dword ptr [ebx + 0x8]
        mov dword ptr [esp + 0x14], 0x0
        mov dword ptr [esp + 0x18], 0x0
        mov dword ptr [esp + 0x1c], 0x0
        lea esi, [eax + 0x20]
        xor edi, edi
        push esi
        mov eax, 0x53c140
        call eax
        add esp, 0x4
        test eax, eax
        jz L47c65d
    L47c5e7:
        mov ecx, dword ptr [eax + 0x8]
        push eax
        fld dword ptr [esp + 0x18]
        fadd dword ptr [ecx + 0x20]
        push esi
        inc edi
        fstp dword ptr [esp + 0x1c]
        fld dword ptr [esp + 0x20]
        fadd dword ptr [ecx + 0x24]
        fstp dword ptr [esp + 0x20]
        fld dword ptr [esp + 0x24]
        fadd dword ptr [ecx + 0x28]
        fstp dword ptr [esp + 0x24]
        mov eax, 0x53bf90
        call eax
        add esp, 0x8
        test eax, eax
        jnz L47c5e7
        test edi, edi
        jbe L47c65d
        mov dword ptr [esp + 0xc], edi
        mov dword ptr [esp + 0x10], eax
        fild qword ptr [esp + 0xc]
        fld dword ptr [esp + 0x14]
        fdiv st(0), st(1)
        fld dword ptr [esp + 0x18]
        fdiv st(0), st(2)
        fstp dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x1c]
        fdiv st(0), st(2)
        mov eax, dword ptr [esp + 0x18]
        mov dword ptr [ebx + 0x14], eax
        fadd dword ptr ds:[0x55c358]
        fstp dword ptr [esp + 0x1c]
        mov ecx, dword ptr [esp + 0x1c]
        fstp dword ptr [ebx + 0x10]
        mov dword ptr [ebx + 0x18], ecx
        fstp st(0)
    L47c65d:
        pop edi
        pop esi
        pop ebx
        add esp, 0x14
        ret
    }
}
RE_HOOK(0x47c5b0, centroid_47c5b0, "83 ec 14 53 8b 5c 24 1c 56 57");

// Baut einen 0x60-Byte-Block auf dem Stapel (Eintrag aus table_560990 von g_5b1eb0, b+0x14/0x18) und ruft die Funktion
// bei (((a+0x50)->+0x74)->+8)+0x74 mit (a, block) auf. Liefert 1.
// FUNCTION: STTA 0x479e00
__declspec(naked) int __cdecl vtbl74_call_479e00(void* a, void* b) {
    __asm {
        sub esp, 0x60
        push ebx
        push esi
        push edi
        mov edi, dword ptr [esp + 0x70]
        mov edx, dword ptr ds:[0x5b1eb0]
        xor esi, esi
        mov eax, dword ptr [edi + 0x50]
        push edx
        mov ecx, dword ptr [eax + 0x74]
        mov eax, dword ptr [esp + 0x78]
        fld dword ptr [eax + 0x14]
        mov ebx, dword ptr [ecx + 0x8]
        mov dword ptr [esp + 0x24], 0x3f800000
        fstp dword ptr [esp + 0x2c]
        fld dword ptr [eax + 0x18]
        fstp dword ptr [esp + 0x30]
        mov dword ptr [esp + 0x28], 0x3f800000
        mov dword ptr [esp + 0x34], esi
        mov dword ptr [esp + 0x38], esi
        mov dword ptr [esp + 0x44], esi
        mov dword ptr [esp + 0x40], esi
        mov dword ptr [esp + 0x4c], esi
        mov dword ptr [esp + 0x50], esi
        mov dword ptr [esp + 0x54], esi
        mov dword ptr [esp + 0x58], esi
        mov eax, 0x403600
        call eax
        mov ecx, dword ptr ds:[0x5b1eb0]
        mov eax, dword ptr [eax]
        push ecx
        mov dword ptr [esp + 0x18], eax
        mov eax, 0x403600
        call eax
        mov edx, dword ptr [eax + 0x4]
        mov eax, ds:[0x5b1eb0]
        push eax
        mov dword ptr [esp + 0x20], edx
        mov eax, 0x403600
        call eax
        mov edx, dword ptr ds:[0x5b1eb0]
        mov ecx, dword ptr [eax + 0x8]
        push edx
        mov dword ptr [esp + 0x28], ecx
        mov eax, 0x403600
        call eax
        mov eax, dword ptr [eax + 0xc]
        lea ecx, [esp + 0x1c]
        push ecx
        push edi
        mov dword ptr [esp + 0x34], eax
        mov dword ptr [esp + 0x5c], esi
        mov dword ptr [esp + 0x50], esi
        mov dword ptr [esp + 0x70], esi
        mov dword ptr [esp + 0x24], 0x35fff
        call dword ptr [ebx + 0x74]
        add esp, 0x18
        mov eax, 0x1
        pop edi
        pop esi
        pop ebx
        add esp, 0x60
        ret
    }
}
RE_HOOK(0x479e00, vtbl74_call_479e00, "83 ec 60 53 56 57 8b 7c 24 70");

// Baut einen Block auf dem Stapel und ruft (a+0xec)(display_get(...)).
// FUNCTION: STTA 0x479ed0
__declspec(naked) void __cdecl vtbl_ec_call_479ed0(void* a, int* p2, int* p3, int* p4, int* p5, int c, int d) {
    __asm {
        sub esp, 0x70
        mov ecx, dword ptr [esp + 0x80]
        push ebx
        push esi
        push edi
        mov esi, dword ptr [ecx]
        mov eax, dword ptr [ecx]
        mov dword ptr [esp + 0x3c], esi
        mov esi, dword ptr [esp + 0x90]
        mov dword ptr [esp + 0x20], eax
        mov eax, dword ptr [esp + 0x84]
        mov edi, dword ptr [esi + 0x4]
        mov edx, dword ptr [ecx + 0x4]
        mov dword ptr [esp + 0x40], edi
        mov edi, dword ptr [eax]
        mov dword ptr [esp + 0x30], edi
        mov edi, dword ptr [esp + 0x88]
        mov ecx, dword ptr [ecx + 0x4]
        mov dword ptr [esp + 0x24], edx
        mov ebx, dword ptr [edi + 0x4]
        mov edx, dword ptr [eax]
        mov dword ptr [esp + 0x34], ebx
        mov ebx, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x38], ebx
        mov ebx, dword ptr [esi]
        mov dword ptr [esp + 0x58], ebx
        mov ebx, dword ptr [esi + 0x4]
        mov dword ptr [esp + 0x14], edx
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x78], ecx
        mov ecx, dword ptr [edi]
        mov dword ptr [esp + 0x5c], ebx
        mov ebx, dword ptr [edi]
        mov dword ptr [esp + 0x18], edx
        mov edx, dword ptr [eax + 0x8]
        mov esi, dword ptr [esi]
        mov dword ptr [esp + 0x68], ecx
        mov ecx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x4c], ebx
        mov ebx, dword ptr [edi + 0x4]
        mov dword ptr [esp + 0x1c], edx
        mov edx, dword ptr [esp + 0x98]
        mov dword ptr [esp + 0x6c], ecx
        mov ecx, dword ptr [esp + 0x94]
        mov dword ptr [esp + 0x50], ebx
        mov ebx, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x10], edx
        mov dword ptr [esp + 0x2c], edx
        mov dword ptr [esp + 0x48], edx
        mov dword ptr [esp + 0x64], edx
        push ecx
        push 0x1
        lea edx, [esp + 0x14]
        mov eax, ebx
        push 0x4
        push edx
        mov dword ptr [esp + 0x64], ebx
        mov dword ptr [esp + 0x84], esi
        mov dword ptr [esp + 0x80], eax
        mov eax, 0x402450
        call eax
        push eax
        mov eax, dword ptr [esp + 0x94]
        call dword ptr [eax + 0xec]
        add esp, 0x14
        pop edi
        pop esi
        pop ebx
        add esp, 0x70
        ret
    }
}
RE_HOOK(0x479ed0, vtbl_ec_call_479ed0, "83 ec 70 8b 8c 24 80 00 00 00 53 56");

// ---- Runde w9_12 (Adressen 0x47xxxx)

#include <cstring>
#include "switch_tables.h"

namespace {
auto* const global_5b7ec4_get = re::orig<int __cdecl()>(0x4f0020);
auto* const message_queue_add_norc_5381f0 = re::orig<int __cdecl(int, int, int, int)>(0x5381f0);
auto* const node_release_492030 = re::orig<void __cdecl(void*)>(0x492030);
auto* const global_5b7f1c_get = re::orig<int __cdecl()>(0x4f00b0);
auto* const node_acquire_491fa0 =
    re::orig<void* __cdecl(int list, int a2, int* counter, int a4, uint32_t flags)>(0x491fa0);
auto* const camera_points_4f02a0 = re::orig<int __cdecl(float*, float*)>(0x4f02a0);
auto* const input_device_at = re::orig<uint32_t* __cdecl(int)>(0x5337a0);
auto* const table280_bit7_533480 = re::orig<int __cdecl(void*, uint32_t)>(0x533480);
auto* const list_869d20_add_entry_539020 =
    re::orig<void* __cdecl(int, int, const int*, const int*, const int*, const int*, int)>(0x539020);
auto* const active_pos_copy_4ae4a0 = re::orig<int __cdecl(int*)>(0x4ae4a0);
const float& g_float_55c318 = re::global<const float>(0x55c318);
const char (&s_POPTARGET_565a88)[10] = re::global<const char[10]>(0x565a88);
const char (&s_SolarCollector_565b54)[15] = re::global<const char[15]>(0x565b54);
const char (&g_str_565888)[5] = re::global<const char[5]>(0x565888);
const char* const s_sprites_effects_smoky_ppm_565780 = &re::global<const char>(0x565780);

struct TableEntry {
    int w[13];
};
auto* const table_entry_set_537960 = re::orig<int __cdecl(TableEntry)>(0x537960);

// Tabelleneintrag (Kennung, Callback, w2, Größe, 0) vorbereiten; der Rest bleibt 0.
TableEntry table_entry_base(int id, uint32_t callback, int w2, int size) {
    TableEntry e = {};
    e.w[0] = id;
    e.w[1] = static_cast<int>(callback);
    e.w[2] = w2;
    e.w[3] = size;
    return e;
}

int addr_int(const void* p) {
    return static_cast<int>(reinterpret_cast<intptr_t>(p));
}
}  // namespace

// Nachricht 0x114 (Wert *p) an das Ziel aus global_5b7ec4 in die Warteschlange stellen.
// FUNCTION: STTA 0x473760
int __cdecl message_queue_114_473760(int* p) {
    return message_queue_add_norc_5381f0(global_5b7ec4_get(), 0x114, *p, 0);
}
RE_HOOK(0x473760, message_queue_114_473760, "8b 44 24 04 6a 00 8b 08 51");

// Knoten in Feld +0x218 + i*4 freigeben und das Feld auf 0 setzen.
// FUNCTION: STTA 0x4713a0
void __cdecl node_slot_release_4713a0(void* p, int i) {
    void* n = at<void*>(p, 0x218 + i * 4);
    if (n != nullptr) {
        node_release_492030(n);
        at<int>(p, 0x218 + i * 4) = 0;
    }
}
RE_HOOK(0x4713a0, node_slot_release_4713a0, "56 8b 74 24 08 57 8b 7c 24 10");

// Feld +0x218 + i*4 leer: Knoten über node_acquire_491fa0 (Liste aus global_5b7f1c, a, 0, i, 1) holen. Danach
// +0x24c = 0x3e19999a (0,15).
// FUNCTION: STTA 0x471350
void __cdecl node_slot_acquire_471350(int a, void* p, int i) {
    if (at<int>(p, 0x218 + i * 4) == 0) {
        void* n = node_acquire_491fa0(global_5b7f1c_get(), a, nullptr, i, 1);
        at<void*>(p, 0x218 + i * 4) = n;
    }
    at<uint32_t>(p, 0x24c) = 0x3e19999a;
}
RE_HOOK(0x471350, node_slot_acquire_471350, "56 8b 74 24 0c 57 8b 7c 24 14");

// Tabelleneintrag 2 (Rückruf 0x479580, 8, 0x28c) setzen. Rückgabe: Ergebnis == 1.
// FUNCTION: STTA 0x479520
int __cdecl table_entry_02_479520() {
    return table_entry_set_537960(table_entry_base(2, 0x479580, 8, 0x28c)) == 1;
}
RE_HOOK(0x479520, table_entry_02_479520, "83 ec 34 56 57 83 ec 34");

// Tabelleneintrag 0xcf (Rückruf 0x47aba0, 4, 0x3c) setzen. Rückgabe: Ergebnis == 1.
// FUNCTION: STTA 0x47ab40
int __cdecl table_entry_cf_47ab40() {
    return table_entry_set_537960(table_entry_base(0xcf, 0x47aba0, 4, 0x3c)) == 1;
}
RE_HOOK(0x47ab40, table_entry_cf_47ab40, "83 ec 34 56 57 83 ec 34");

// Tabelleneintrag 0xd0 (Rückruf 0x47b420, 4, 0x54) setzen. Rückgabe: Ergebnis == 1.
// FUNCTION: STTA 0x47b390
int __cdecl table_entry_d0_47b390() {
    return table_entry_set_537960(table_entry_base(0xd0, 0x47b420, 4, 0x54)) == 1;
}
RE_HOOK(0x47b390, table_entry_d0_47b390, "83 ec 34 56 57 83 ec 34");

// Tabelleneintrag 0xc2 (Rückruf 0x4748f0, 4, 0xc4) setzen. Rückgabe: Ergebnis von 0x537960.
// FUNCTION: STTA 0x474890
int __cdecl table_entry_c2_474890() {
    return table_entry_set_537960(table_entry_base(0xc2, 0x4748f0, 4, 0xc4));
}
RE_HOOK(0x474890, table_entry_c2_474890, "83 ec 34 56 57 b8 34 00 00 00");

// Tabelleneintrag 0xf0 (Rückruf 0x4759f0, 4, 0x1c4) setzen. Rückgabe: Ergebnis von 0x537960.
// FUNCTION: STTA 0x4770f0
int __cdecl table_entry_f0_4770f0() {
    return table_entry_set_537960(table_entry_base(0xf0, 0x4759f0, 4, 0x1c4));
}
RE_HOOK(0x4770f0, table_entry_f0_4770f0, "83 ec 34 56 57 b8 34 00 00 00");

// Tabelleneintrag 0xef (Rückruf 0x470520, 4, 0x2b4) setzen. Rückgabe: Ergebnis != 0.
// FUNCTION: STTA 0x470370
int __cdecl table_entry_ef_470370() {
    return table_entry_set_537960(table_entry_base(0xef, 0x470520, 4, 0x2b4)) != 0;
}
RE_HOOK(0x470370, table_entry_ef_470370, "83 ec 34 56 57 b8 34 00 00 00");

// Tabelleneintrag 0xe0 (Rückruf 0x472180, 4, 4, fünf Byte aus 0x565888) setzen. Rückgabe: Ergebnis != 0.
// FUNCTION: STTA 0x472110
int __cdecl table_entry_e0_472110() {
    TableEntry e = table_entry_base(0xe0, 0x472180, 4, 4);
    memcpy(&e.w[5], g_str_565888, 5);
    return table_entry_set_537960(e) != 0;
}
RE_HOOK(0x472110, table_entry_e0_472110, "83 ec 34 8a 0d 8c 58 56 00");

// Tabelleneintrag 0xdf (Rückruf 0x4747b0, 4, 8, Name "SolarCollector") setzen. Rückgabe: Ergebnis != 0.
// FUNCTION: STTA 0x474720
int __cdecl table_entry_df_solarcollector_474720() {
    TableEntry e = table_entry_base(0xdf, 0x4747b0, 4, 8);
    memcpy(&e.w[5], s_SolarCollector_565b54, 15);
    return table_entry_set_537960(e) != 0;
}
RE_HOOK(0x474720, table_entry_df_solarcollector_474720, "83 ec 34 8b 0d 58 5b 56 00");

// Tabelleneintrag 0xf7 (Rückruf 0x473b10, 4, 0x74, Name "POPTARGET") setzen. Rückgabe: Ergebnis != 0.
// FUNCTION: STTA 0x473aa0
int __cdecl table_entry_f7_poptarget_473aa0() {
    TableEntry e = table_entry_base(0xf7, 0x473b10, 4, 0x74);
    memcpy(&e.w[5], s_POPTARGET_565a88, 10);
    return table_entry_set_537960(e) != 0;
}
RE_HOOK(0x473aa0, table_entry_f7_poptarget_473aa0, "83 ec 34 8b 0d 8c 5a 56 00");

// Die Punkte +0x28/+0x2c am Objekt an die Kamerapunkte klemmen (erst nach unten auf den ersten Punkt, dann nach oben
// auf den zweiten; Vergleiche wie im Original, NaN wie dort).
// FUNCTION: STTA 0x47c310
void __cdecl clamp_xy_camera_points_47c310(void* p) {
    float lo[3];
    float hi[3];
    camera_points_4f02a0(hi, lo);
    const uint32_t* lob = reinterpret_cast<const uint32_t*>(lo);
    const uint32_t* hib = reinterpret_cast<const uint32_t*>(hi);
    if (at<float>(p, 0x28) > lo[0]) at<uint32_t>(p, 0x28) = lob[0];
    if (at<float>(p, 0x2c) > lo[1]) at<uint32_t>(p, 0x2c) = lob[1];
    if (!(at<float>(p, 0x28) >= hi[0])) at<uint32_t>(p, 0x28) = hib[0];
    if (!(at<float>(p, 0x2c) >= hi[1])) at<uint32_t>(p, 0x2c) = hib[1];
}
RE_HOOK(0x47c310, clamp_xy_camera_points_47c310, "83 ec 18 8d 44 24 00 8d 4c 24 0c");

// Bildschirmpunkt (x, y als ganze Zahlen) in einen Richtungsvektor *out umrechnen: 0x481300 mit
// (x * display+0x18) * 2 - 1 und (y * display+0x1c) * 2 - 1 (Konstante 0x55c30c), normalisieren, mit Matrix m+0x24
// transformieren. x87 bitgleich.
// FUNCTION: STTA 0x47fac0
__declspec(naked) int __cdecl vec3_from_screen_47fac0(int x, int y, float* out, void* m) {
    __asm {
        sub esp, 0x10
        push esi
        push edi
        mov eax, 0x402450
        call eax
        fild dword ptr [esp + 0x1c]
        fmul dword ptr [eax + 0x18]
        fadd st(0), st(0)
        fsub dword ptr ds:[0x55c30c]
        fstp dword ptr [esp + 8]
        mov eax, 0x402450
        call eax
        fild dword ptr [esp + 0x20]
        mov esi, dword ptr [esp + 0x24]
        mov ecx, dword ptr [esp + 8]
        mov edi, dword ptr [esp + 0x28]
        push esi
        fmul dword ptr [eax + 0x1c]
        fadd st(0), st(0)
        fsub dword ptr ds:[0x55c30c]
        fstp dword ptr [esp + 0x20]
        mov eax, dword ptr [esp + 0x20]
        push eax
        push ecx
        push edi
        mov eax, 0x481300
        call eax
        push esi
        mov eax, 0x53ca50
        call eax
        mov eax, dword ptr [edi + 0x24]
        lea edx, [esp + 0x20]
        push edx
        push esi
        push eax
        fstp st(0)
        mov eax, 0x53c7d0
        call eax
        mov ecx, dword ptr [esp + 0x2c]
        mov edx, dword ptr [esp + 0x30]
        mov eax, dword ptr [esp + 0x34]
        add esp, 0x20
        mov dword ptr [esi], ecx
        mov dword ptr [esi + 4], edx
        mov dword ptr [esi + 8], eax
        pop edi
        pop esi
        add esp, 0x10
        ret
    }
}
RE_HOOK(0x47fac0, vec3_from_screen_47fac0, "83 ec 10 56 57");

// Rauchsprite "sprites/effects/smoky.ppm" über den Renderer laden und mit Kennung 0x669 in die Liste 0x539020
// eintragen, das Ergebnis nach p+0x60. Rückgabe: der Eintrag.
// FUNCTION: STTA 0x4700c0
void* __cdecl smoke_sprite_add_4700c0(void* p) {
    uint8_t* d = reinterpret_cast<uint8_t*>(static_cast<intptr_t>(display_get()));
    uint8_t* rt = at<uint8_t*>(at<uint8_t*>(d, 0x74), 8);
    int tex = 0;
    using LoadFn = int(__cdecl*)(int display, const char* name, int* dst, int flag);
    reinterpret_cast<LoadFn>(at<uintptr_t>(rt, 0x7c))(display_get(), s_sprites_effects_smoky_ppm_565780, &tex, 1);
    const int zero[2] = {0, 0};
    const int one[2] = {0x3f800000, 0x3f800000};
    const int uv_a[2] = {0x3e800000, 0x3e400000};
    const int uv_b[2] = {0x3e800000, 0x3e400000};
    void* r = list_869d20_add_entry_539020(tex, 0x669, zero, one, uv_a, uv_b, 0x41800000);
    at<void*>(p, 0x60) = r;
    return r;
}
RE_HOOK(0x4700c0, smoke_sprite_add_4700c0, "83 ec 24 56 e8 87 23 f9 ff");

// Eingabe verarbeiten (b: +0x27c Bit 0 und Bit 1): beide gesetzt und weder Taste 0x2a noch 0x36 noch Bit 0 in a+0x5c:
// Nachricht 0x626 (b+0x298); nur Bit 0: size_state_47f010; nur Bit 1: Nachricht 0x627 (b+0x294, b+0x298).
// FUNCTION: STTA 0x47ec40
void __cdecl input_flags_dispatch_47ec40(void* a, void* b) {
    const uint32_t f = at<uint32_t>(b, 0x27c);
    if (f & 1) {
        if (!(f & 2)) {
            size_state_47f010(a, b);
            return;
        }
        uint32_t* dev = input_device_at(1);
        if (table280_bit7_533480(dev, 0x2a) == 0 && table280_bit7_533480(dev, 0x36) == 0 &&
            (at<uint8_t>(a, 0x5c) & 1) == 0) {
            input_dispatch(global_5b7ecc_get(), 0x626, addr_int(ptr_at(b, 0x298)), 0);
        }
    } else if (f & 2) {
        input_dispatch(global_5b7ecc_get(), 0x627, addr_int(ptr_at(b, 0x294)), addr_int(ptr_at(b, 0x298)));
    }
}
RE_HOOK(0x47ec40, input_flags_dispatch_47ec40, "56 57 8b 7c 24 10 8b 87 7c 02 00 00");

// Winkel +0x34 des Objekts gegen den Vektor *b (x, y, z = 0, normalisiert) prüfen: Skalarprodukt mit (cos, sin) größer
// als cos(0x40060a92) und der z-Anteil der Richtung (0x53cac0) betragsmäßig kleiner als sin(0x3f860a92): 1, sonst 0.
// x87 bitgleich.
// FUNCTION: STTA 0x478440
__declspec(naked) int __cdecl angle_inside_cone_478440(void* a, float* b) {
    __asm {
        sub esp, 0x18
        push esi
        mov esi, dword ptr [esp + 0x20]
        mov eax, dword ptr [esi + 0x34]
        push eax
        mov eax, 0x53c9d0
        call eax
        mov ecx, dword ptr [esi + 0x34]
        fstp dword ptr [esp + 0x14]
        push ecx
        mov eax, 0x53c9e0
        call eax
        mov esi, dword ptr [esp + 0x2c]
        lea ecx, [esp + 0xc]
        fstp dword ptr [esp + 0x1c]
        mov edx, dword ptr [esi]
        mov eax, dword ptr [esi + 4]
        push ecx
        mov dword ptr [esp + 0x10], edx
        mov dword ptr [esp + 0x14], eax
        mov dword ptr [esp + 0x18], 0
        mov eax, 0x53ca50
        call eax
        fstp st(0)
        fld dword ptr [esp + 0x14]
        fmul dword ptr [esp + 0x20]
        fld dword ptr [esp + 0x10]
        fmul dword ptr [esp + 0x1c]
        push 0x40060a92
        faddp st(1), st(0)
        fstp dword ptr [esp + 0x30]
        mov eax, 0x53c9d0
        call eax
        fcomp dword ptr [esp + 0x30]
        add esp, 0x10
        fnstsw ax
        test ah, 1
        jnz inside
        xor eax, eax
        pop esi
        add esp, 0x18
        ret
    inside:
        push 0x3f860a92
        mov eax, 0x53c9e0
        call eax
        fstp dword ptr [esp + 0x24]
        lea edx, [esp + 8]
        push edx
        push esi
        mov eax, 0x53cac0
        call eax
        fstp st(0)
        fld dword ptr [esp + 0x18]
        fcomp dword ptr ds:[0x55c324]
        fld dword ptr [esp + 0x18]
        add esp, 0xc
        fnstsw ax
        test ah, 1
        jz abs_done
        fchs
    abs_done:
        fcomp dword ptr [esp + 0x20]
        fnstsw ax
        test ah, 1
        jnz yes
        xor eax, eax
        pop esi
        add esp, 0x18
        ret
    yes:
        mov eax, 1
        pop esi
        add esp, 0x18
        ret
    }
}
RE_HOOK(0x478440, angle_inside_cone_478440, "83 ec 18 56 8b 74 24 20");

// Größter Abstand (Quadrat über 0x53c960, Wurzel über 0x53c9f0) von b+0x10 zu den Knoten der Liste a(+8)->+0x20 (wenn
// Knoten +0x34->+8 gleich b+4) sonst +0x18 (Eintrag +8 plus 0x20); Ergebnis geteilt durch Feld +0xa4 bzw. +0xa8 aus
// global_5b7e94->+0x54->+8, das größere nach b+0x24, dann auf [15, 50] klemmen (0x47b3f0). x87 bitgleich.
// FUNCTION: STTA 0x47c670
__declspec(naked) void __cdecl list_max_dist_47c670(void* b) {
    __asm {
        push ecx
        push ebx
        push ebp
        mov ebp, dword ptr [esp + 0x10]
        push esi
        push edi
        mov dword ptr [esp + 0x18], 0xbf800000
        mov esi, dword ptr [ebp + 8]
        mov eax, 0x4f0000
        call eax
        mov eax, dword ptr [eax + 0x54]
        mov edx, dword ptr [esi + 0x34]
        mov ecx, dword ptr [eax + 8]
        mov eax, dword ptr [edx + 8]
        mov dword ptr [esp + 0x10], ecx
        mov ecx, dword ptr [ebp + 4]
        cmp eax, ecx
        jnz other_list
        lea edi, [esi + 0x20]
        push edi
        mov eax, 0x53c140
        call eax
        mov esi, eax
        add esp, 4
        test esi, esi
        jz scan_done
        lea ebx, [ebp + 0x10]
    scan_a:
        mov ecx, dword ptr [esi + 8]
        add ecx, 0x20
        push ecx
        push ebx
        mov eax, 0x53c960
        call eax
        fcom dword ptr [esp + 0x20]
        add esp, 8
        fnstsw ax
        test ah, 0x41
        jnz keep_a
        fstp dword ptr [esp + 0x18]
        jmp next_a
    keep_a:
        fstp st(0)
    next_a:
        push esi
        push edi
        mov eax, 0x53bf90
        call eax
        mov esi, eax
        add esp, 8
        test esi, esi
        jnz scan_a
        jmp scan_done
    other_list:
        lea edi, [esi + 0x18]
        push edi
        mov eax, 0x53c140
        call eax
        mov esi, eax
        add esp, 4
        test esi, esi
        jz scan_done
        lea ebx, [ebp + 0x10]
    scan_b:
        mov edx, dword ptr [esi + 8]
        add edx, 0x20
        push edx
        push ebx
        mov eax, 0x53c960
        call eax
        fcom dword ptr [esp + 0x20]
        add esp, 8
        fnstsw ax
        test ah, 0x41
        jnz keep_b
        fstp dword ptr [esp + 0x18]
        jmp next_b
    keep_b:
        fstp st(0)
    next_b:
        push esi
        push edi
        mov eax, 0x53bf90
        call eax
        mov esi, eax
        add esp, 8
        test esi, esi
        jnz scan_b
    scan_done:
        mov eax, dword ptr [esp + 0x18]
        push eax
        mov eax, 0x53c9f0
        call eax
        mov eax, dword ptr [esp + 0x14]
        lea ecx, [ebp + 0x24]
        fst dword ptr [esp + 0x1c]
        fdiv dword ptr [eax + 0xa4]
        add esp, 4
        pop edi
        pop esi
        pop ebp
        pop ebx
        fst dword ptr [ecx]
        fld dword ptr [esp + 8]
        fdiv dword ptr [eax + 0xa8]
        fstp dword ptr [esp + 8]
        fcomp dword ptr [esp + 8]
        fnstsw ax
        test ah, 1
        jz no_swap
        mov edx, dword ptr [esp + 8]
        mov dword ptr [ecx], edx
    no_swap:
        push 0x42480000
        push 0x41700000
        push ecx
        mov eax, 0x47b3f0
        call eax
        add esp, 0x10
        ret
    }
}
RE_HOOK(0x47c670, list_max_dist_47c670, "51 53 55 8b 6c 24 10 56 57");

// Mittelwert der Vektoren +0x54/+0x58/+0x5c (aus Knoten->+0xc4) über die Liste a(+8)->+0x20 (wenn Knoten +0x34->+8
// gleich a+4) sonst +0x18 nach *out, normalisiert (0x53ca50). Rückgabe 1; ohne Knoten 0 (out dann 0). x87 bitgleich.
// FUNCTION: STTA 0x47bb20
__declspec(naked) int __cdecl list_avg_vec3_47bb20(void* a, float* out) {
    __asm {
        mov ecx, dword ptr [esp + 4]
        sub esp, 8
        mov eax, dword ptr [ecx + 8]
        push ebx
        push esi
        mov esi, dword ptr [esp + 0x18]
        push edi
        xor edi, edi
        mov dword ptr [esi], edi
        mov dword ptr [esi + 4], edi
        mov dword ptr [esi + 8], edi
        mov edx, dword ptr [eax + 0x34]
        mov ebx, dword ptr [ecx + 4]
        mov edx, dword ptr [edx + 8]
        cmp edx, ebx
        jnz other_list
        lea ebx, [eax + 0x20]
        push ebx
        mov eax, 0x53c140
        call eax
        add esp, 4
        test eax, eax
        jz fail
    loop_a:
        mov ecx, dword ptr [eax + 8]
        push eax
        push ebx
        inc edi
        mov edx, dword ptr [ecx + 0xc4]
        fld dword ptr [edx + 0x54]
        fadd dword ptr [esi]
        fstp dword ptr [esi]
        mov ecx, dword ptr [eax + 8]
        mov edx, dword ptr [ecx + 0xc4]
        fld dword ptr [edx + 0x58]
        fadd dword ptr [esi + 4]
        fstp dword ptr [esi + 4]
        mov ecx, dword ptr [eax + 8]
        mov edx, dword ptr [ecx + 0xc4]
        fld dword ptr [edx + 0x5c]
        fadd dword ptr [esi + 8]
        fstp dword ptr [esi + 8]
        mov eax, 0x53bf90
        call eax
        add esp, 8
        test eax, eax
        jnz loop_a
        jmp counted
    other_list:
        lea ebx, [eax + 0x18]
        push ebx
        mov eax, 0x53c140
        call eax
        add esp, 4
        test eax, eax
        jz fail
    loop_b:
        mov ecx, dword ptr [eax + 8]
        push eax
        push ebx
        inc edi
        mov edx, dword ptr [ecx + 0xc4]
        fld dword ptr [edx + 0x54]
        fadd dword ptr [esi]
        fstp dword ptr [esi]
        mov ecx, dword ptr [eax + 8]
        mov edx, dword ptr [ecx + 0xc4]
        fld dword ptr [edx + 0x58]
        fadd dword ptr [esi + 4]
        fstp dword ptr [esi + 4]
        mov ecx, dword ptr [eax + 8]
        mov edx, dword ptr [ecx + 0xc4]
        fld dword ptr [edx + 0x5c]
        fadd dword ptr [esi + 8]
        fstp dword ptr [esi + 8]
        mov eax, 0x53bf90
        call eax
        add esp, 8
        test eax, eax
        jnz loop_b
    counted:
        test edi, edi
        jz fail
        mov dword ptr [esp + 0xc], edi
        mov dword ptr [esp + 0x10], 0
        fild qword ptr [esp + 0xc]
        fld dword ptr [esi]
        push esi
        fdiv st(0), st(1)
        fstp dword ptr [esi]
        fld dword ptr [esi + 4]
        fdiv st(0), st(1)
        fstp dword ptr [esi + 4]
        fld dword ptr [esi + 8]
        fdiv st(0), st(1)
        fstp dword ptr [esi + 8]
        fstp st(0)
        mov eax, 0x53ca50
        call eax
        add esp, 4
        mov eax, 1
        fstp st(0)
        pop edi
        pop esi
        pop ebx
        add esp, 8
        ret
    fail:
        pop edi
        pop esi
        xor eax, eax
        pop ebx
        add esp, 8
        ret
    }
}
RE_HOOK(0x47bb20, list_avg_vec3_47bb20, "8b 4c 24 04 83 ec 08 8b 41 08");

// Zustand der Eingabe prüfen (Zustand *st): mit Objekt +0xf4 je Art +0x10c: 2, 3 -> Zustand 7; 5 -> Zustand 1 und
// Nachricht 0x22e (+0x110); 4, 6, 7 -> Zustand 1; 8 -> 1 ohne Änderung, wenn Bit 8 in +0x5c fehlt, sonst Zustand 1.
// Ohne Objekt oder bei anderer Art: nur wenn +0x108 == 1, die aktive Position (0x4ae4a0) und deren Abstandsquadrat zu
// +0xf8 kleiner als Konstante 0x55c318 ist: Zustand 1. Rückgabe 1, sonst 0. Zustandswechsel über
// input_dispatch_14_479fe0.
// FUNCTION: STTA 0x47e0f0
int __cdecl state_select_47e0f0(void* a, int, int* st) {
    bool to_one = false;
    if (at<int>(a, 0xf4) != 0) {
        switch (at<int>(a, 0x10c)) {
            case 2:
            case 3:
                if (*st != 7) input_dispatch_14_479fe0(7);
                *st = 7;
                return 1;
            case 5:
                if (*st != 1) input_dispatch_14_479fe0(1);
                *st = 1;
                input_dispatch(at<int>(at<void*>(a, 0xf4), 0xcc), 0x22e, at<int>(a, 0x110), 0);
                return 1;
            case 8:
                if ((at<uint32_t>(a, 0x5c) & 0x100) == 0) return 1;
                to_one = true;
                break;
            case 4:
            case 6:
            case 7:
                to_one = true;
                break;
            default:
                break;
        }
    }
    if (!to_one) {
        if (at<int>(a, 0x108) != 1) return 0;
        float pos[3];
        if (active_pos_copy_4ae4a0(reinterpret_cast<int*>(pos)) != 1) return 0;
        const double d = vec3_dist_sq_53c960(pos, &at<float>(a, 0xf8));
        if (static_cast<double>(g_float_55c318) <= d) return 0;
    }
    if (*st != 1) input_dispatch_14_479fe0(1);
    *st = 1;
    return 1;
}
RE_HOOK(0x47e0f0, state_select_47e0f0, "83 ec 0c 56 8b 74 24 14");

namespace {
auto* const strcmpi_crt = re::orig<int __cdecl(const char*, const char*)>(0x54e130);
auto* const node_delete_535cc0 = re::orig<int __cdecl(void*)>(0x535cc0);
auto* const view_node_destroy_535f00 = re::orig<int __cdecl(void*)>(0x535f00);
auto* const set_flag31_foreach_4884a0 = re::orig<int __cdecl(void*, void*, int)>(0x4884a0);
auto* const foreach_others_cb_488460_488480 = re::orig<int __cdecl(void*, void*, int)>(0x488480);
auto* const quat_rotate_vec3_53d050 = re::orig<float* __cdecl(const float*, const float*, float*)>(0x53d050);
auto* const vec3_normalize_53ca50 = re::orig<double __cdecl(float*)>(0x53ca50);
auto* const cast_vector_set_4942c0 = re::orig<void __cdecl(void*, const float*)>(0x4942c0);
auto* const screen_point_test_4a72b0 = re::orig<int __cdecl(int, int)>(0x4a72b0);
auto* const view_hit_test_4f7790 = re::orig<int __cdecl(int, int)>(0x4f7790);
auto* const in_view_range_4f5900 = re::orig<int __cdecl(int, int)>(0x4f5900);
auto* const spw_entries_set_fields_flags_5405b0 =
    re::orig<int __cdecl(void* p, int idx, uint32_t a, uint32_t b, int d, uint32_t bits, uint32_t val)>(0x5405b0);
auto* const spw_field_set_float_scaled_5402d0 = re::orig<int __cdecl(void* p, int idx, float v)>(0x5402d0);
auto* const send_11a_49ad60 = re::orig<void* __cdecl(int)>(0x49ad60);
int& g_5b1cd0 = re::global<int>(0x5b1cd0);
int& g_5b1cd4 = re::global<int>(0x5b1cd4);
}  // namespace

// g_5b1cd0 = a setzen, call_47a170_47a510(0), alten Wert zurückgeben.
// FUNCTION: STTA 0x47a520
int __cdecl swap_5b1cd0_47a520(int a) {
    int old = g_5b1cd0;
    g_5b1cd0 = a;
    call_47a170_47a510(0);
    return old;
}
RE_HOOK(0x47a520, swap_5b1cd0_47a520, "8b 44 24 04 56 8b 35 d0 1c 5b 00");

// FUNCTION: STTA 0x47a540
int __cdecl swap_5b1cd4_47a540(int a) {
    int old = g_5b1cd4;
    g_5b1cd4 = a;
    call_47a170_47a510(0);
    return old;
}
RE_HOOK(0x47a540, swap_5b1cd4_47a540, "8b 44 24 04 56 8b 35 d4 1c 5b 00");

// Knoten in p+4 und p+0 freigeben und nullen. Rückgabe wie EAX im Original (Ergebnis des zweiten Aufrufs bzw. 0).
// FUNCTION: STTA 0x479a00
int __cdecl nodes_destroy_479a00(void* p) {
    if (at<int>(p, 4) != 0) {
        node_delete_535cc0(at<void*>(p, 4));
        at<int>(p, 4) = 0;
    }
    int r = at<int>(p, 0);
    if (r != 0) {
        r = view_node_destroy_535f00(at<void*>(p, 0));
        at<int>(p, 0) = 0;
    }
    return r;
}
RE_HOOK(0x479a00, nodes_destroy_479a00, "56 8b 74 24 08 8b 46 04 85 c0");

// Callbacks von foreach_named_pair_471c70: Sind der Name unter (b+0x28)->+4 und der unter (d+0xc)->+8 (je ab +8)
// gleich (ohne Groß/Kleinschreibung), wird der Fall für g_node_5d20fc und b ausgeführt. Rückgabe immer 1.
// FUNCTION: STTA 0x471d00
int __cdecl named_cb_set_flag31_471d00(int, void* b, int, void* d) {
    void* const n = at<void*>(b, 0x28);
    if (n != nullptr) {
        const char* s2 = static_cast<const char*>(at<void*>(at<void*>(d, 0xc), 8)) + 8;
        const char* s1 = static_cast<const char*>(at<void*>(n, 4)) + 8;
        if (strcmpi_crt(s1, s2) == 0) set_flag31_foreach_4884a0(g_node_5d20fc, b, 0);
    }
    return 1;
}
RE_HOOK(0x471d00, named_cb_set_flag31_471d00, "56 8b 74 24 0c 8b 46 28 85 c0");

// FUNCTION: STTA 0x471cb0
int __cdecl named_cb_others_471cb0(int, void* b, int, void* d) {
    void* const n = at<void*>(b, 0x28);
    if (n != nullptr) {
        const char* s2 = static_cast<const char*>(at<void*>(at<void*>(d, 0xc), 8)) + 8;
        const char* s1 = static_cast<const char*>(at<void*>(n, 4)) + 8;
        if (strcmpi_crt(s1, s2) == 0) foreach_others_cb_488460_488480(g_node_5d20fc, b, 1);
    }
    return 1;
}
RE_HOOK(0x471cb0, named_cb_others_471cb0, "56 8b 74 24 0c 8b 46 28 85 c0");

// Zustand p[0] = 2, Flags von p[1]+0x18 (Bit 22 löschen, Bit 14 setzen), Bit 2 in (p[3]+8)+0x20 setzen, in
// (p[4]+8)+0x20 löschen, bei p[3] foreach_named_pair_471c70(p). Rückgabe wie EAX (Ergebnis davon, sonst p).
// FUNCTION: STTA 0x471c20
int __cdecl state2_set_471c20(void* p) {
    at<int>(p, 0) = 2;
    void* const t = at<void*>(p, 4);
    at<uint32_t>(t, 0x18) &= 0xffbfffff;
    at<uint32_t>(at<void*>(p, 4), 0x18) |= 0x4000;
    void* const c = at<void*>(p, 0xc);
    if (c != nullptr) at<uint32_t>(at<void*>(c, 8), 0x20) |= 4;
    void* const d = at<void*>(p, 0x10);
    if (d != nullptr) at<uint32_t>(at<void*>(d, 8), 0x20) &= 0xfffffffb;
    if (at<void*>(p, 0xc) != nullptr) return foreach_named_pair_471c70(reinterpret_cast<int>(p));
    return reinterpret_cast<int>(p);
}
RE_HOOK(0x471c20, state2_set_471c20, "8b 44 24 04 8b 48 04 c7 00 02 00 00 00");

// Liste a+0x18 leeren, dann alle Knoten der Liste (*(a+0xc))+0xc mit Bit 23 in +0x18 per list_add_unique_47a800
// aufnehmen.
// FUNCTION: STTA 0x47a860
int __cdecl list_collect_flag23_47a860(void* a) {
    list_free_all(static_cast<uint8_t*>(a) + 0x18);
    void* n = list_first(at<uint8_t*>(a, 0xc) + 0xc);
    while (n != nullptr) {
        if ((at<uint32_t>(n, 0x18) & 0x800000) != 0) list_add_unique_47a800(a, reinterpret_cast<int>(n));
        n = list_next(at<uint8_t*>(a, 0xc) + 0xc, n);
    }
    return 0;
}
RE_HOOK(0x47a860, list_collect_flag23_47a860, "56 57 8b 7c 24 0c 8d 47 18 50");

// Blickrichtung: (0,-1,0) mit dem Quaternion a+0x24 drehen, z = 0, normalisieren; ist die Länge > g_volume_min,
// cast_vector_set_4942c0(b, Vektor).
// FUNCTION: STTA 0x4704a0
void __cdecl cast_vector_from_quat_4704a0(void* a, void* b) {
    if (a == nullptr || b == nullptr) return;
    float in[3] = {0.0f, -1.0f, 0.0f};
    float out[3];
    quat_rotate_vec3_53d050(&at<float>(a, 0x24), in, out);
    out[2] = 0.0f;
    const double len = vec3_normalize_53ca50(out);
    if (len > static_cast<double>(g_volume_min)) cast_vector_set_4942c0(b, out);
}
RE_HOOK(0x4704a0, cast_vector_from_quat_4704a0, "8b 44 24 04 83 ec 18 85 c0 56");

// 0 bei gesetzten Bits 0 und 1 in a+0x5c; sonst 1, wenn der Punkt (b+0x28c, b+0x290) in einem der drei Tests trifft.
// FUNCTION: STTA 0x47f430
int __cdecl point_hit_47f430(void* a, void* b) {
    const uint32_t f = at<uint32_t>(a, 0x5c);
    if ((f & 1) != 0 && (f & 2) != 0) return 0;
    if (screen_point_test_4a72b0(at<int>(b, 0x28c), at<int>(b, 0x290)) != 0) return 1;
    if (view_hit_test_4f7790(at<int>(b, 0x28c), at<int>(b, 0x290)) != 0) return 1;
    return in_view_range_4f5900(at<int>(b, 0x28c), at<int>(b, 0x290)) != 0;
}
RE_HOOK(0x47f430, point_hit_47f430, "8b 44 24 04 56 8b 40 5c a8 01");

// b == 1: Bit 0 in a+0x38 und Bit 22 in (a+4)+0x18 setzen, sonst löschen (und Feld a+0x10 statt a+0xc nehmen); dann die
// Felder von a[8] über spw_entries_set_fields_flags_5405b0 und spw_field_set_float_scaled_5402d0 setzen.
// FUNCTION: STTA 0x4739f0
int __cdecl flag_toggle_4739f0(void* a, int b) {
    int idx;
    if (b == 1) {
        at<uint32_t>(a, 0x38) |= 1;
        at<uint32_t>(at<void*>(a, 4), 0x18) |= 0x400000;
        idx = at<int>(a, 0xc);
    } else {
        at<uint32_t>(a, 0x38) &= 0xfffffffe;
        at<uint32_t>(at<void*>(a, 4), 0x18) &= 0xffbfffff;
        idx = at<int>(a, 0x10);
    }
    spw_entries_set_fields_flags_5405b0(at<void*>(a, 8), idx, 0xffffffff, 0x53f5d0, 0, 9, 0x3f800000);
    return spw_field_set_float_scaled_5402d0(at<void*>(a, 8), idx, 0.0f);
}
RE_HOOK(0x4739f0, flag_toggle_4739f0, "8b 4c 24 08 b8 01 00 00 00 56");

// Mittelpunkt der Einträge der Liste (s+0x18), deren +0xc gleich a+4 ist, s = a+8; Ergebnis nach a+0x10..0x18
// (x87, z plus Konstante 0x55c358). Fallbacks: ist (s+0x34)+8 == a+4, centroid_47c5b0(a); sonst bei Zähler s+0x30 > 1
// Einträge der Liste s+0x10 mit +8 == a+4 melden (message_queue_add_norc_5381f0) und löschen.
// FUNCTION: STTA 0x47c470
void __cdecl centroid_or_cleanup_47c470(void* a) {
    void* const s = at<void*>(a, 8);
    float sx = 0.0f, sy = 0.0f, sz = 0.0f;
    uint32_t cnt = 0;
    if (at<int>(at<void*>(s, 0x34), 8) == at<int>(a, 4)) {
        centroid_47c5b0(a);
        return;
    }
    uint8_t* const l1 = static_cast<uint8_t*>(s) + 0x18;
    void* n = list_first(l1);
    if (n != nullptr) {
        do {
            if (at<int>(n, 0xc) == at<int>(a, 4)) {
                void* const e = at<void*>(n, 8);
                ++cnt;
                sx = sx + at<float>(e, 0x20);
                sy = sy + at<float>(e, 0x24);
                sz = sz + at<float>(e, 0x28);
            }
            n = list_next(l1, n);
        } while (n != nullptr);
        if (cnt != 0) {
            uint64_t c64 = cnt;
            float rx, ry, rz;
            __asm {
                fild qword ptr [c64]
                fld dword ptr [sx]
                fdiv st(0), st(1)
                fld dword ptr [sy]
                fdiv st(0), st(2)
                fstp dword ptr [ry]
                fld dword ptr [sz]
                fdiv st(0), st(2)
                mov eax, 0x55c358
                fadd dword ptr [eax]
                fstp dword ptr [rz]
                fstp dword ptr [rx]
                fstp st(0)
            }
            at<float>(a, 0x14) = ry;
            at<float>(a, 0x10) = rx;
            at<float>(a, 0x18) = rz;
            return;
        }
    }
    if (at<uint32_t>(s, 0x30) > 1) {
        at<uint32_t>(s, 0x30) -= 1;
        uint8_t* const l2 = static_cast<uint8_t*>(s) + 0x10;
        for (void* m = list_first(l2); m != nullptr; m = list_next(l2, m)) {
            if (at<int>(m, 8) == at<int>(a, 4)) {
                message_queue_add_norc_5381f0(at<int>(m, 8), 2, 0, 0);
                list_delete(m);
            }
        }
    }
}
RE_HOOK(0x47c470, centroid_or_cleanup_47c470, "83 ec 14 53 55 8b 6c 24 20 56");

namespace {
// Gemeinsamer Teil von 0x474fe0 und 0x475130: Felder von (a+0xbc) setzen, zwei Flags löschen.
void tele_prepare_set(void* a) {
    spw_field_set_float_scaled_5402d0(at<void*>(a, 0xbc), at<int>(a, 0xc0), 0.0f);
    spw_entries_set_fields_flags_5405b0(at<void*>(a, 0xbc), at<int>(a, 0xc0), 0xffffffff, 0x53f5d0, 0, 9, 0x3f800000);
    at<uint32_t>(at<void*>(a, 0xbc), 0xc) &= 0xffffffbf;
    at<uint32_t>(at<void*>(a, 0xbc), 0xc) &= 0xfffffdff;
}
}  // namespace

// Ziel (a+0xbc)+0x18..0x20 aus (a+8)->+8 +0x5c..0x64 setzen, Felder zurücksetzen; die Einträge der Liste a+0x8c mit
// send_11a_49ad60 auflösen und je nach Typ (+0x1c == 0x7c/0x7d) benachrichtigen, ungültige Knoten löschen.
// FUNCTION: STTA 0x474fe0
int __cdecl tele_reset_list_474fe0(void* a) {
    void* const src = at<void*>(at<void*>(a, 8), 8);
    at<int>(at<void*>(a, 0xbc), 0x18) = at<int>(src, 0x5c);
    at<int>(at<void*>(a, 0xbc), 0x1c) = at<int>(src, 0x60);
    at<int>(at<void*>(a, 0xbc), 0x20) = at<int>(src, 0x64);
    tele_prepare_set(a);
    void* const l = static_cast<uint8_t*>(a) + 0x8c;
    for (void* n = list_first(l); n != nullptr; n = list_next(l, n)) {
        void* const s = send_11a_49ad60(at<int>(n, 8));
        if (s != nullptr && at<int>(s, 0xc8) != 0 && at<int>(s, 0xc4) != 0) {
            input_dispatch(at<int>(s, 0xc8), 0x17, 0, 0);
            const int t = at<int>(s, 0x1c);
            if (t == 0x7c || t == 0x7d)
                input_dispatch(at<int>(s, 0xcc), 0x25d, 1, 0);
            else
                input_dispatch(at<int>(s, 0xcc), 0x243, 1, 0);
        } else {
            list_delete(n);
        }
    }
    return 0;
}
RE_HOOK(0x474fe0, tele_reset_list_474fe0, "53 56 8b 74 24 0c 57 6a 00");

// Wie 0x474fe0, aber die Ziel-Position kommt vom Eintrag mit dem Namen "TelePort Gate" in der Liste
// (a+0x1c+idx*0x18)->+0x28; danach alle Knoten der Liste send_11b_49adc0()+0xc benachrichtigen.
// FUNCTION: STTA 0x475130
int __cdecl tele_reset_gate_475130(void* a) {
    void* const x = send_11b_49adc0();
    auto arr = [&]() { return at<uint32_t*>(at<void*>(a, 0x1c + at<int>(a, 0xa0) * 0x18), 0x28); };
    uint32_t* p = arr();
    if (p != nullptr && *p != 0) {
        uint32_t i = 0;
        int off = 4;
        do {
            uint8_t* const g = *reinterpret_cast<uint8_t**>(reinterpret_cast<uint8_t*>(p) + off);
            if (strcmpi_crt(at<const char*>(g, 0xb4) + 0x1c, reinterpret_cast<const char*>(0x565b74)) == 0) {
                at<int>(at<void*>(a, 0xbc), 0x18) = at<int>(g, 0x5c);
                at<int>(at<void*>(a, 0xbc), 0x1c) = at<int>(g, 0x60);
                at<int>(at<void*>(a, 0xbc), 0x20) = at<int>(g, 0x64);
            }
            ++i;
            off += 4;
            p = arr();
        } while (i < *p);
    }
    tele_prepare_set(a);
    void* const l = static_cast<uint8_t*>(x) + 0xc;
    for (void* n = list_first(l); n != nullptr; n = list_next(l, n)) {
        const int t = at<int>(n, 0x1c);
        if (t == 0x7c || t == 0x7d)
            input_dispatch(at<int>(n, 0xcc), 0x25d, 0, 0);
        else
            input_dispatch(at<int>(n, 0xcc), 0x243, 0, 0);
    }
    return 0;
}
RE_HOOK(0x475130, tele_reset_gate_475130, "51 53 55 56 57 e8 86 5c 02 00");

// ---- Paket w11_0
namespace {
auto* const spw_object_free_53f970 = re::orig<int __cdecl(void*)>(0x53f970);
auto* const list_find_5b3c04_493c70 = re::orig<void* __cdecl(int)>(0x493c70);
auto* const entry_create_493ca0 =
    re::orig<void* __cdecl(int, int, uint32_t, int, int, int, int, int, int, const int*)>(0x493ca0);
auto* const send_125_49ab80 = re::orig<int __cdecl(int, int, int)>(0x49ab80);
auto* const dispatch_d14_1_496eb0 = re::orig<int __cdecl()>(0x496eb0);
auto* const send_713_4a71f0 = re::orig<int __cdecl()>(0x4a71f0);
auto* const send_b14_via_5b7efc_4f7870 = re::orig<int __cdecl()>(0x4f7870);
auto* const send_b13_via_5b7f00_4f59a0 = re::orig<int __cdecl()>(0x4f59a0);
auto* const send_b14_via_5b7f00_4f5980 = re::orig<int __cdecl()>(0x4f5980);
auto* const send_b2a_via_5b7efc_4f78b0 = re::orig<int __cdecl(int)>(0x4f78b0);
auto* const global_5b7f08_get = re::orig<int __cdecl()>(0x4f0050);
auto* const global_5b7f14_get = re::orig<int __cdecl()>(0x4f0080);
auto* const light_entry_add_53ed30 =
    re::orig<void* __cdecl(void*, const uint32_t*, float, uint32_t, int, int)>(0x53ed30);
auto* const node_move_children_and_requeue_53f1f0 = re::orig<int __cdecl(void*)>(0x53f1f0);
auto* const field70_set_reciprocal_53f2c0 = re::orig<void __cdecl(void*, float)>(0x53f2c0);
auto* const view_node_create_535ce0 =
    re::orig<void* __cdecl(int, int, const int*, const int*, int, int*, uint8_t*, uint8_t*, int, int*)>(0x535ce0);
auto* const sorted_entry_add_38_535c60 = re::orig<void* __cdecl(void*, int, int, void*)>(0x535c60);
auto* const table_instance_new_5379f0 = re::orig<void* __cdecl(int, void*, int, void*, int)>(0x5379f0);
const float& g_float_55c4c4 = re::global<const float>(0x55c4c4);
const float& g_float_55c370 = re::global<const float>(0x55c370);
const float& g_float_55c320 = re::global<const float>(0x55c320);
const float& g_float_55c358 = re::global<const float>(0x55c358);
const float& g_float_55c3ec = re::global<const float>(0x55c3ec);
const float& x7_const_55c308 = re::global<const float>(0x55c308);
const float& g_const_55c3b8 = re::global<const float>(0x55c3b8);
}  // namespace

// Feld +0x64 um Frame-Dauer * Konstante senken. Bei <= 0: Knoten +0x58 freigeben, Bit 3 in +0x38 löschen, +0x64 nullen,
// Nachricht 0x240 an *p. Sonst vier Werte (+0x68..) mal +0x64 mal Konstante nach +0x128.. des Knotens +0x58 schreiben.
// FUNCTION: STTA 0x4702e0
int __cdecl fade_field64_4702e0(void* p) {
    const double x = static_cast<double>(at<float>(p, 0x64)) -
                     static_cast<double>(frame_seconds_avg()) * static_cast<double>(g_float_55c4c4);
    at<float>(p, 0x64) = static_cast<float>(x);
    if (!(x > static_cast<double>(g_volume_min))) {
        if (at<int>(p, 0x58) != 0) {
            spw_object_free_53f970(at<void*>(p, 0x58));
            at<int>(p, 0x58) = 0;
        }
        at<uint32_t>(p, 0x38) &= 0xfffffff7u;
        at<int>(p, 0x64) = 0;
        return input_dispatch(at<int>(p, 0), 0x240, 0, 0);
    }
    if (at<int>(p, 0x58) == 0) return 0;
    for (int i = 0; i < 4; ++i) {
        at<float>(at<void*>(p, 0x58), 0x128 + 4 * i) =
            static_cast<float>(static_cast<double>(at<float>(p, 0x68 + 4 * i)) *
                               static_cast<double>(at<float>(p, 0x64)) * static_cast<double>(g_float_55c370));
    }
    return 0x138;
}
RE_HOOK(0x4702e0, fade_field64_4702e0, "56 8b 74 24 08 e8 26 3c 0c 00");

// Zustand 9 in +0x50, Nachricht 0x275, Bits 7 und 8 in *p löschen, 0x47a520(1), danach je nach Bits 10 bis 12 in +0x5c
// die Sendungen an die Ziele 5b7efc/5b7f00, Bits 10 bis 12 löschen, Nachricht 0x735 an 5b7f08.
// FUNCTION: STTA 0x47df50
int __cdecl reset_state_9_47df50(void* p) {
    at<int>(p, 0x50) = 9;
    send_125_49ab80(0x275, 0, 0);
    at<uint32_t>(p, 0) &= 0xfffffe7fu;
    swap_5b1cd0_47a520(1);
    dispatch_d14_1_496eb0();
    send_713_4a71f0();
    const uint32_t v = at<uint32_t>(p, 0x5c);
    if (v & 0x1000) {
        send_b14_via_5b7efc_4f7870();
        send_b13_via_5b7f00_4f59a0();
    } else if (v & 0x800) {
        send_b14_via_5b7f00_4f5980();
        send_b2a_via_5b7efc_4f78b0(1);
    } else if (v & 0x400) {
        send_b14_via_5b7f00_4f5980();
        send_b2a_via_5b7efc_4f78b0(0);
    }
    at<uint32_t>(p, 0x5c) &= 0xffffe3ffu;
    return input_dispatch(global_5b7f08_get(), 0x735, 0, 0);
}
RE_HOOK(0x47df50, reset_state_9_47df50, "56 8b 74 24 08 6a 00 6a 00");

// Eintrag zu Kennung a suchen (list_find_5b3c04_493c70), nach *out; fehlt er, neu anlegen (Art 3, bei kind == 1 Art 9).
// FUNCTION: STTA 0x4703d0
int __cdecl entry_find_or_create_4703d0(int a, int* out, int kind) {
    if (a == 0) {
        if (out != nullptr) *out = 0;
        return reinterpret_cast<int>(out);
    }
    if (out == nullptr) return 0;
    void* const found = list_find_5b3c04_493c70(a);
    *out = reinterpret_cast<int>(found);
    if (found != nullptr) return *out;
    const int local[2] = {0, static_cast<int>(0xbf800000u)};
    void* r;
    if (kind != 1)
        r = entry_create_493ca0(3, a, 0x701, 0x41400000, 0x3dcccccd, 0x41700000, 0x431b0000, 0, 0, local);
    else
        r = entry_create_493ca0(9, a, 0x701, 0x41000000, 0x3dcccccd, 0x41700000, 0x431b0000, 0, 0, local);
    *out = reinterpret_cast<int>(r);
    return *out;
}
RE_HOOK(0x4703d0, entry_find_or_create_4703d0, "83 ec 08 56 57 8b 7c 24 14 85 ff");

// Alte Knoten (479a00) abräumen, Sicht-Knoten mit Rechteck +-display(+0x10, +0x14) * Konstante anlegen (+0), dazu den
// sortierten Eintrag mit Callback 0x479b20 (+4). Rückgabe 1.
// FUNCTION: STTA 0x479a40
int __cdecl screen_nodes_create_479a40(void* p) {
    nodes_destroy_479a00(p);
    const float k = x7_const_55c308;
    const float mx = at<float>(reinterpret_cast<void*>(display_get()), 0x10) * k;
    const float my = at<float>(reinterpret_cast<void*>(display_get()), 0x14) * k;
    const float rect[4] = {-mx, -my, mx, my};
    const float p2d[2] = {mx, my};
    uint8_t* const t = static_cast<uint8_t*>(table_560990_entry(2));
    void* const node = view_node_create_535ce0(at<int>(t, 0x10), 0x41200000, reinterpret_cast<const int*>(rect),
                                               reinterpret_cast<const int*>(p2d), 0, nullptr,
                                               reinterpret_cast<uint8_t*>(display_get()), nullptr, 0, nullptr);
    at<void*>(p, 0) = node;
    at<void*>(p, 4) = sorted_entry_add_38_535c60(node, 0x479b20, 0, nullptr);
    return 1;
}
RE_HOOK(0x479a40, screen_nodes_create_479a40, "83 ec 18 56 8b 74 24 20");

// Für jeden der +0x88 Einträge (je 0x18 Byte ab +0x10; +4 Stärke, +8 Besitzer, +0xc Licht): Stärke > 0 legt das Licht
// an der Position des Besitzers an bzw. setzt seinen Radius, sonst wird es freigegeben; danach Stärke um
// Frame-Dauer * Konstante senken, nicht unter 0. Rückgabe wie EAX im Original (Anzahl).
// FUNCTION: STTA 0x475280
int __cdecl light_entries_update_475280(void* p) {
    const float step =
        static_cast<float>(static_cast<double>(frame_seconds_avg()) * static_cast<double>(g_float_55c320));
    uint32_t n = at<uint32_t>(p, 0x88);
    if (n == 0) return 0;
    uint8_t* e = static_cast<uint8_t*>(p) + 0x18;
    uint32_t i = 0;
    do {
        const float f = at<float>(e, -4);
        void* const light = at<void*>(e, 0);
        if (f > g_volume_min) {
            const float radius = static_cast<float>(static_cast<double>(f) * static_cast<double>(g_float_55c3ec));
            if (light == nullptr) {
                uint8_t* const o = at<uint8_t*>(e, -8);
                uint32_t pos[3];
                pos[0] = at<uint32_t>(o, 0x5c);
                pos[1] = at<uint32_t>(o, 0x60);
                const float z = at<float>(o, 0x64) + g_float_55c358;
                memcpy(&pos[2], &z, 4);
                at<void*>(e, 0) = light_entry_add_53ed30(reinterpret_cast<void*>(global_5b7f14_get()), pos, radius,
                                                         0xffffff88u, 1, 0);
            } else {
                field70_set_reciprocal_53f2c0(light, radius);
            }
        } else if (light != nullptr) {
            node_move_children_and_requeue_53f1f0(light);
            at<int>(e, 0) = 0;
        }
        const double d2 = static_cast<double>(at<float>(e, -4)) - static_cast<double>(step);
        at<float>(e, -4) = static_cast<float>(d2);
        if (!(d2 >= static_cast<double>(g_volume_min))) at<int>(e, -4) = 0;
        ++i;
        e += 0x18;
        n = at<uint32_t>(p, 0x88);
    } while (i < n);
    return static_cast<int>(n);
}
RE_HOOK(0x475280, light_entries_update_475280, "83 ec 10 53 57 e8 86 ec 0b 00");

// Knoten der Liste a+0x18 in Gruppen einteilen: je Gruppe (Liste a+0x10, Eintrag +8 = Tabellenobjekt 0xd0) bekommt
// der erste freie Knoten (+0xc == 0) die Gruppe, alle weiteren innerhalb des Abstands (oder bei Bit 6 in *a) ebenso,
// der erste zu ferne beginnt die nächste Gruppe. Danach einmalig (Bit 7) 47a5f0 für die erste Gruppe.
// FUNCTION: STTA 0x47a930
int __cdecl cluster_groups_47a930(void* a) {
    void* const l10 = static_cast<uint8_t*>(a) + 0x10;
    void* const l18 = static_cast<uint8_t*>(a) + 0x18;
    for (void* n = list_first(l18); n != nullptr; n = list_next(l18, n)) at<int>(n, 0xc) = 0;
    void* group = list_first(l10);
    void* cur = list_first(l18);
    int ret = 0;
    while (cur != nullptr) {
        if (group == nullptr) {
            group = heap_alloc_zero(at<int>(a, 8), 0xc);
            at<void*>(group, 8) = table_instance_new_5379f0(0xd0, nullptr, 0, a, 0);
            list_push_back(l10, group);
            at<int>(a, 0x30) = at<int>(a, 0x30) + 1;
        }
        at<int>(cur, 0xc) = at<int>(group, 8);
        void* next_start = nullptr;
        for (void* c = list_next(l18, cur); c != nullptr; c = list_next(l18, c)) {
            if (at<int>(c, 0xc) != 0) continue;
            void* const pc = at<void*>(c, 8);
            void* const pk = at<void*>(cur, 8);
            const double dx = static_cast<double>(at<float>(pc, 0x20)) - static_cast<double>(at<float>(pk, 0x20));
            const double dy = static_cast<double>(at<float>(pc, 0x24)) - static_cast<double>(at<float>(pk, 0x24));
            const double dz = static_cast<double>(at<float>(pc, 0x28)) - static_cast<double>(at<float>(pk, 0x28));
            const double sum = (dz * dz + dy * dy) + dx * dx;
            if (!(sum >= static_cast<double>(g_const_55c3b8)) || (at<uint8_t>(a, 0) & 0x40) != 0) {
                at<int>(c, 0xc) = at<int>(group, 8);
            } else if (next_start == nullptr) {
                next_start = c;
            }
        }
        group = list_next(l10, group);
        ret = reinterpret_cast<int>(group);
        cur = next_start;
    }
    if ((at<uint8_t>(a, 0) & 0x80) == 0) {
        void* first = list_first(l10);
        if (first == nullptr) {
            first = heap_alloc(g_main_heap, 0xc);
            at<void*>(first, 8) = table_instance_new_5379f0(0xd0, nullptr, 0, a, 0);
            list_push_back(l10, first);
            at<int>(a, 0x30) = at<int>(a, 0x30) + 1;
        }
        list_filter_copy_47a5f0(a, first);
        const uint32_t f = at<uint32_t>(a, 0) | 0x80u;
        at<uint32_t>(a, 0) = f;
        return static_cast<int>(f);
    }
    return ret;
}
RE_HOOK(0x47a930, cluster_groups_47a930, "83 ec 0c 53 55 56 8b 74 24 1c 57");

// ---- Paket w13_2
namespace {
auto* const global_5b7ff4_get = re::orig<int __cdecl()>(0x4f0370);
auto* const grid_visit_cells_4a6e40 = re::orig<int __cdecl(void* cb, int a2, int grid, void* a4, const void* pos,
                                                           int radius, uint32_t want, uint32_t skip)>(0x4a6e40);
auto* const set_flag40_slots_480d10 = re::orig<int __cdecl()>(0x480d10);
auto* const obj_5b7f08_clear1d14 = re::orig<void __cdecl()>(0x4ae430);
auto* const list_init = re::orig<int __cdecl(void*)>(0x53bf30);
auto* const rect_set_from_parent_405750 = re::orig<int __cdecl(void*, void*)>(0x405750);
auto* const child_node_create_404a30 =
    re::orig<void* __cdecl(int p1, void* parent, int p3, int p4, int p5, const uint32_t* p6, const uint32_t* p7, int p8,
                           int p9, int* p10)>(0x404a30);
}  // namespace

// Ist Bit 0 in *p nicht gesetzt: 0x47a860 und 0x47a930, danach immer Nachricht 0x615 an alle (0x47aad0), Rückgabe von
// dort.
// FUNCTION: STTA 0x47ab10
int __cdecl collect_cluster_dispatch_47ab10(void* p) {
    if (!(at<uint8_t>(p, 0) & 1)) {
        list_collect_flag23_47a860(p);
        cluster_groups_47a930(p);
    }
    return dispatch_615_all_47aad0(p);
}
RE_HOOK(0x47ab10, collect_cluster_dispatch_47ab10, "56 8b 74 24 08 f6 06 01");

// Gittersuche mit Rückruf 0x474690 (dist_check_cb), Ergebnis kommt über den lokalen Zähler.
// FUNCTION: STTA 0x474650
int __cdecl grid_visit_dist_check_474650(const void* pos, void* a4) {
    int result = 0;
    int grid = global_5b7ff4_get();
    grid_visit_cells_4a6e40(reinterpret_cast<void*>(&dist_check_cb_474690), reinterpret_cast<int>(&result), grid, a4,
                            pos, 0x44610000, 0x10000, 0x4000);
    return result;
}
RE_HOOK(0x474650, grid_visit_dist_check_474650, "51 8b 44 24 08 8b 4c 24 0c");

// Wert *p unter g_volume_min bzw. über 0x55c47c über 0x54e29a (x87-Argumente) in den Bereich bringen.
// FUNCTION: STTA 0x47bce0
__declspec(naked) void __cdecl float_range_wrap_47bce0(float* p) {
    __asm {
        push esi
        mov esi,dword ptr [esp + 0x8]
        fld dword ptr [esi]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah,0x1
        jz L_47bd03
        fld dword ptr [esi]
        fld qword ptr ds:[0x55c508]
        mov eax, 0x54e29a
        call eax
        fstp dword ptr [esi]
    L_47bd03:
        fld dword ptr [esi]
        fcomp dword ptr ds:[0x55c47c]
        fnstsw ax
        test ah,0x41
        jnz L_47bd21
        fld dword ptr [esi]
        fld qword ptr ds:[0x55c500]
        mov eax, 0x54e29a
        call eax
        fstp dword ptr [esi]
    L_47bd21:
        pop esi
        ret
    }
}
RE_HOOK(0x47bce0, float_range_wrap_47bce0, "56 8b 74 24 08 d9 06");

// Zustand 0xf verlassen (0x47df50), bei Zustand 0x10 Nachricht 0x256 senden, Felder +0x70/+0x50/+0x68 nullen, dann
// 0x480d10 (Rückgabe von dort).
// FUNCTION: STTA 0x47ca20
int __cdecl state_reset_47ca20(void* p) {
    if (at<int>(p, 0x50) == 0xf) reset_state_9_47df50(p);
    if (at<int>(p, 0x50) == 0x10) send_125_49ab80(0x256, 0, 0);
    at<int>(p, 0x70) = 0;
    at<int>(p, 0x50) = 0;
    at<int>(p, 0x68) = 0;
    return set_flag40_slots_480d10();
}
RE_HOOK(0x47ca20, state_reset_47ca20, "56 8b 74 24 08 83 7e 50 0f");

// Ist Bit 1 im Byte *(p+8) nicht gesetzt: 0x544540(0x4f0080(), Kopie von p+0x28) aufrufen und +0x30 auf das Ergebnis-Z
// plus Konstante 0x55c358 anheben, wenn größer.
// FUNCTION: STTA 0x47c390
__declspec(naked) void __cdecl obj_raise_to_ground_47c390(void* p) {
    __asm {
        sub esp,0xc
        push esi
        mov esi,dword ptr [esp + 0x14]
        mov eax,dword ptr [esi + 0x8]
        test byte ptr [eax],0x2
        jnz L_47c3e9
        lea ecx,[esi + 0x28]
        mov edx,dword ptr [esi + 0x28]
        mov dword ptr [esp + 0x4],edx
        lea edx,[esp + 0x4]
        mov eax,dword ptr [ecx + 0x4]
        push edx
        mov dword ptr [esp + 0xc],eax
        mov ecx,dword ptr [ecx + 0x8]
        mov dword ptr [esp + 0x10],ecx
        mov eax, 0x4f0080
        call eax
        push eax
        mov eax, 0x544540
        call eax
        fld dword ptr [esp + 0x14]
        fadd dword ptr ds:[0x55c358]
        add esp,0x8
        fcom dword ptr [esi + 0x30]
        fnstsw ax
        test ah,0x41
        jnz L_47c3e7
        fstp dword ptr [esi + 0x30]
        pop esi
        add esp,0xc
        ret
    L_47c3e7:
        fstp st(0)
    L_47c3e9:
        pop esi
        add esp,0xc
        ret
    }
}
RE_HOOK(0x47c390, obj_raise_to_ground_47c390, "83 ec 0c 56 8b 74 24 14");

// Kindknoten (0xc4 Byte) über 0x404a30 anlegen, mit einem 0xc-Byte-Eintrag in die Liste list aufnehmen (Zähler +0x10),
// Felder +0x20 bis +0x2c, +0x10, +0x48 setzen, Rechteck über 0x405750, Nachricht 0x8a9. Rückgabe: der Knoten (0 bei
// Fehlschlag).
// FUNCTION: STTA 0x47a1d0
void* __cdecl child_node_add_47a1d0(void* list, int a2, int a3, int a4, int f20, int f24, int f28, int f2c) {
    void* node = child_node_create_404a30(a2, nullptr, g_5b1c28, 0xc4, 0, nullptr, nullptr, 0, 0, nullptr);
    if (!node) return node;
    void* entry = heap_alloc(g_main_heap, 0xc);
    if (!entry) return node;
    list_init(entry);
    list_push_back(list, entry);
    at<void*>(entry, 8) = node;
    at<int>(list, 0x10) += 1;
    at<int>(node, 0x20) = f20;
    at<int>(node, 0x10) = 0;
    at<uint32_t>(node, 0x48) = 0x3f800000;
    at<int>(node, 0x24) = f24;
    at<int>(node, 0x28) = f28;
    at<int>(node, 0x2c) = f2c;
    rect_set_from_parent_405750(node, reinterpret_cast<void*>(a2));
    input_dispatch(at<int>(node, 0xc), 0x8a9, a3, 0);
    return node;
}
RE_HOOK(0x47a1d0, child_node_add_47a1d0, "55 a1 28 1c 5b 00 56 57");

// Eingabe-Nachrichten je nach Zustand (+0x50) von a: 0xf sendet 0x252/0x254/0x275 (Achsen und Tasten aus b), 0x10
// sendet 0x258/0x257, sonst 0.
// FUNCTION: STTA 0x47dfe0
int __cdecl state_input_messages_47dfe0(uint32_t* a, uint8_t* b) {
    int state = a[0x14];
    if (state == 0x10) {
        uint32_t k = at<uint32_t>(b, 0x27c);
        int v = -1;
        if (k & 1)
            v = 0x100;
        else if (k & 2)
            v = 4;
        if (v != -1) send_125_49ab80(0x258, v, 0);
        send_125_49ab80(0x257, at<int>(b, 0x294), at<int>(b, 0x298));
        return 1;
    }
    if (state != 0xf) return 0;
    send_125_49ab80(0x252, at<int>(b, 0x294), -at<int>(b, 0x298));
    int w = at<int>(b, 0x29c);
    if (w > 0)
        send_125_49ab80(0x254, 1, 0x14);
    else if (w < 0)
        send_125_49ab80(0x254, 0, 0x14);
    uint32_t bits = a[0];
    if (bits & 0x80)
        send_125_49ab80(0x254, 0, 0);
    else if (bits & 0x100)
        send_125_49ab80(0x254, 1, 0);
    uint32_t m = at<uint32_t>(b, 0x280);
    if (m & 1) {
        send_125_49ab80(0x275, 0, 1);
        return 1;
    }
    if (m & 2) {
        reset_state_9_47df50(a);
        obj_5b7f08_clear1d14();
    }
    return 1;
}
RE_HOOK(0x47dfe0, state_input_messages_47dfe0, "56 57 8b 7c 24 0c 8b 47 50");

// Summe der Lichtstärke aller Einträge der Liste (*(p+8))+0x28 im Radius um p+0x28 nach out[0] und out[2], bei Treffer
// mit Zufallsfaktoren skaliert (x87 bitgleich).
// FUNCTION: STTA 0x47be70
__declspec(naked) void __cdecl light_intensity_sum_47be70(void* p, float* out) {
    __asm {
        mov eax,dword ptr [esp + 0x4]
        sub esp,0x8
        mov eax,dword ptr [eax + 0x8]
        push ebx
        push ebp
        push esi
        push edi
        mov edi,dword ptr [esp + 0x20]
        lea ebp,[eax + 0x28]
        xor ebx,ebx
        push ebp
        mov dword ptr [edi],ebx
        mov dword ptr [edi + 0x4],ebx
        mov dword ptr [edi + 0x8],ebx
        mov eax, 0x53c140
        call eax
        mov esi,eax
        add esp,0x4
        test esi,esi
        jz L_47bf8c
    L_47bea2:
        mov eax,dword ptr [esp + 0x1c]
        fld dword ptr [esi + 0x8]
        fsub dword ptr [eax + 0x28]
        fld dword ptr [esi + 0xc]
        fsub dword ptr [eax + 0x2c]
        fld dword ptr [esi + 0x10]
        fsub dword ptr [eax + 0x30]
        fld st(0)
        fmul st(0), st(1)
        fld st(2)
        fmul st(0), st(3)
        faddp st(1), st(0)
        fld st(3)
        fmul st(0), st(4)
        faddp st(1), st(0)
        fst dword ptr [esp + 0x20]
        fstp st(3)
        fstp st(0)
        fstp st(0)
        fld dword ptr [esi + 0x24]
        fld st(0)
        fmul st(0), st(1)
        fxch st(1)
        fxch st(2)
        fcompp
        fnstsw ax
        test ah,0x1
        fstp st(0)
        jz L_47bf33
        mov ecx,dword ptr [esp + 0x20]
        push ecx
        mov eax, 0x53c9f0
        call eax
        mov edx,dword ptr [esi + 0x28]
        mov dword ptr [esp + 0x18],0x0
        mov dword ptr [esp + 0x14],edx
        add esp,0x4
        fild qword ptr [esp + 0x10]
        mov ebx,0x1
        fmul dword ptr ds:[0x55c370]
        fmul dword ptr [esi + 0x14]
        fsub dword ptr [esi + 0x14]
        fdiv dword ptr [esi + 0x24]
        fmulp st(1), st(0)
        fadd dword ptr [esi + 0x14]
        fmul dword ptr ds:[0x55c31c]
        fld st(0)
        fadd dword ptr [edi]
        fstp dword ptr [edi]
        fadd dword ptr [edi + 0x8]
        fstp dword ptr [edi + 0x8]
    L_47bf33:
        push esi
        push ebp
        mov eax, 0x53bf90
        call eax
        mov esi,eax
        add esp,0x8
        test esi,esi
        jnz L_47bea2
        cmp ebx,0x1
        jnz L_47bf8c
        mov eax, 0x54e0bf
        call eax
        mov dword ptr [esp + 0x1c],eax
        fild dword ptr [esp + 0x1c]
        fmul dword ptr ds:[0x55c4ac]
        fadd st(0),st(0)
        fsub dword ptr ds:[0x55c30c]
        fmul dword ptr [edi]
        fstp dword ptr [edi]
        mov eax, 0x54e0bf
        call eax
        mov dword ptr [esp + 0x1c],eax
        fild dword ptr [esp + 0x1c]
        fmul dword ptr ds:[0x55c4ac]
        fadd st(0),st(0)
        fsub dword ptr ds:[0x55c30c]
        fmul dword ptr [edi + 0x8]
        fstp dword ptr [edi + 0x8]
    L_47bf8c:
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp,0x8
        ret
    }
}
RE_HOOK(0x47be70, light_intensity_sum_47be70, "8b 44 24 04 83 ec 08 8b 40 08");

// Zählt n Objekte (0x49ade0) um den Punkt pos mit Zufallsrichtung und -geschwindigkeit; je Objekt Nachricht 0x1c13 mit
// dem Geschwindigkeitsvektor (x87 bitgleich).
// FUNCTION: STTA 0x4722c0
__declspec(naked) void __cdecl spawn_random_debris_4722c0(const float* pos, int n, int kind, float speed) {
    __asm {
        sub esp,0x4c
        push esi
        xor esi,esi
        push edi
        push esi
        push 0x56107c
        push 0x124
        mov eax, 0x4f0020
        call eax
        push eax
        mov eax, 0x5381c0
        call eax
        mov edi,eax
        mov eax,dword ptr [esp + 0x6c]
        add esp,0x10
        cmp eax,esi
        jle L_472438
        push ebx
        push ebp
        mov ebp,dword ptr [esp + 0x68]
        lea ebx,[edi + 0xc]
        mov dword ptr [esp + 0x64],eax
        jmp L_4722ff
    L_4722fd:
        xor esi,esi
    L_4722ff:
        mov eax,dword ptr [esp + 0x60]
        mov dword ptr [esp + 0x40],esi
        push esi
        mov ecx,dword ptr [eax]
        mov dword ptr [esp + 0x28],ecx
        mov edx,dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x2c],edx
        lea edx,[esp + 0x20]
        mov eax,dword ptr [eax + 0x8]
        push edx
        mov dword ptr [esp + 0x34],eax
        fld dword ptr [esp + 0x34]
        fadd dword ptr ds:[0x55c494]
        fstp dword ptr [esp + 0x34]
        mov ecx,dword ptr [edi + 0x8]
        mov dword ptr [esp + 0x4c],0x1
        mov dword ptr [esp + 0x28],ecx
        mov dword ptr [esp + 0x44],ebx
        mov dword ptr [esp + 0x24],ebp
        mov dword ptr [esp + 0x5c],0x64
        mov dword ptr [esp + 0x60],esi
        mov eax, 0x49ade0
        call eax
        mov esi,eax
        add esp,0x8
        test esi,esi
        jz L_472427
        mov eax, 0x54e0bf
        call eax
        mov dword ptr [esp + 0x68],eax
        fild dword ptr [esp + 0x68]
        fmul dword ptr ds:[0x55c4ac]
        fadd st(0),st(0)
        fsub dword ptr ds:[0x55c30c]
        fstp dword ptr [esp + 0x10]
        mov eax, 0x54e0bf
        call eax
        mov dword ptr [esp + 0x68],eax
        fild dword ptr [esp + 0x68]
        fmul dword ptr ds:[0x55c4ac]
        fadd st(0),st(0)
        fsub dword ptr ds:[0x55c30c]
        fstp dword ptr [esp + 0x14]
        mov eax, 0x54e0bf
        call eax
        mov dword ptr [esp + 0x68],eax
        lea eax,[esp + 0x10]
        fild dword ptr [esp + 0x68]
        push eax
        fmul dword ptr ds:[0x55c4ac]
        fadd st(0),st(0)
        fstp dword ptr [esp + 0x1c]
        mov eax, 0x53ca50
        call eax
        fstp st(0)
        mov eax, 0x54e0bf
        call eax
        mov dword ptr [esp + 0x6c],eax
        lea ecx,[esp + 0x14]
        fild dword ptr [esp + 0x6c]
        push 0x0
        push ecx
        push 0x1c13
        fmul dword ptr ds:[0x55c4ac]
        fmul dword ptr [esp + 0x7c]
        fmul dword ptr ds:[0x55c554]
        fld dword ptr [esp + 0x7c]
        fmul dword ptr ds:[0x55c738]
        faddp st(1), st(0)
        fld st(0)
        fmul dword ptr [esp + 0x20]
        fstp dword ptr [esp + 0x20]
        fld st(0)
        fmul dword ptr [esp + 0x24]
        fstp dword ptr [esp + 0x24]
        fmul dword ptr [esp + 0x28]
        fstp dword ptr [esp + 0x28]
        mov edx,dword ptr [esi + 0xcc]
        push edx
        mov eax, 0x5381c0
        call eax
        add esp,0x14
    L_472427:
        mov eax,dword ptr [esp + 0x64]
        dec eax
        mov dword ptr [esp + 0x64],eax
        jnz L_4722fd
        pop ebp
        pop ebx
    L_472438:
        pop edi
        pop esi
        add esp,0x4c
        ret
    }
}
RE_HOOK(0x4722c0, spawn_random_debris_4722c0, "83 ec 4c 56 33 f6 57 56");

// Viereck aus Strecke und Versatz aufbauen (Eckpunkte über 0x53c760 transformiert) und über die Renderer-Tabelle
// (+0xf0) zeichnen, x87 bitgleich.
// FUNCTION: STTA 0x477820
__declspec(naked) void __cdecl draw_quad_vec_477820(const float* a, const float* b, const float* c, int renderer,
                                                    int target, void* matrix, void* obj) {
    __asm {
        sub esp,0x88
        mov eax,dword ptr [esp + 0x90]
        push ebx
        push ebp
        push esi
        push edi
        mov edi,dword ptr [esp + 0xa4]
        mov ecx,dword ptr [esp + 0x9c]
        fld dword ptr [edi + 0x8]
        fmul dword ptr [eax + 0x4]
        fld dword ptr [eax + 0x8]
        fmul dword ptr [edi + 0x4]
        mov edx,ecx
        fsubp st(1), st(0)
        fld dword ptr [eax + 0x8]
        fmul dword ptr [edi]
        fld dword ptr [eax]
        fmul dword ptr [edi + 0x8]
        mov esi,dword ptr [edx]
        mov dword ptr [esp + 0x30],esi
        fsubp st(1), st(0)
        mov esi,dword ptr [edx + 0x4]
        mov dword ptr [esp + 0x34],esi
        fstp dword ptr [esp + 0x14]
        fld dword ptr [eax]
        fmul dword ptr [edi + 0x4]
        fld dword ptr [edi]
        fmul dword ptr [eax + 0x4]
        mov edx,dword ptr [edx + 0x8]
        mov dword ptr [esp + 0x38],edx
        mov edx,dword ptr [ecx]
        fsubp st(1), st(0)
        mov dword ptr [esp + 0x4c],edx
        mov edx,dword ptr [ecx + 0x4]
        mov ecx,dword ptr [ecx + 0x8]
        mov dword ptr [esp + 0x50],edx
        fstp dword ptr [esp + 0x18]
        fld dword ptr [eax]
        fmul dword ptr ds:[0x55c59c]
        mov dword ptr [esp + 0x54],ecx
        fstp dword ptr [esp + 0x1c]
        fld dword ptr [eax + 0x4]
        fmul dword ptr ds:[0x55c59c]
        fstp dword ptr [esp + 0x20]
        fld dword ptr [eax + 0x8]
        fmul dword ptr ds:[0x55c59c]
        fstp dword ptr [esp + 0x24]
        fld dword ptr [esp + 0x30]
        fadd dword ptr [esp + 0x1c]
        fstp dword ptr [esp + 0x68]
        fld dword ptr [esp + 0x34]
        fadd dword ptr [esp + 0x20]
        fstp dword ptr [esp + 0x6c]
        fld dword ptr [esp + 0x38]
        fadd dword ptr [esp + 0x24]
        fstp dword ptr [esp + 0x70]
        fld dword ptr [esp + 0x4c]
        fadd dword ptr [esp + 0x1c]
        fstp dword ptr [esp + 0x84]
        fld dword ptr [esp + 0x50]
        fadd dword ptr [esp + 0x20]
        fstp dword ptr [esp + 0x88]
        fld dword ptr [esp + 0x54]
        fadd dword ptr [esp + 0x24]
        fstp dword ptr [esp + 0x8c]
        fmul dword ptr ds:[0x55c330]
        fld dword ptr [esp + 0x14]
        fmul dword ptr ds:[0x55c330]
        fstp dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x18]
        fmul dword ptr ds:[0x55c330]
        fstp dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x30]
        fadd st(0),st(1)
        fstp dword ptr [esp + 0x30]
        fld dword ptr [esp + 0x34]
        fadd dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0x34]
        fld dword ptr [esp + 0x38]
        fadd dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0x38]
        fld dword ptr [esp + 0x4c]
        fsub st(0),st(1)
        fstp dword ptr [esp + 0x4c]
        fld dword ptr [esp + 0x50]
        fsub dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0x50]
        fld dword ptr [esp + 0x54]
        fsub dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0x54]
        fld dword ptr [esp + 0x68]
        fsub st(0),st(1)
        fstp dword ptr [esp + 0x68]
        fld dword ptr [esp + 0x6c]
        fsub dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0x6c]
        fld dword ptr [esp + 0x70]
        fsub dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0x70]
        fld dword ptr [esp + 0x84]
        fadd st(0),st(1)
        fstp dword ptr [esp + 0x84]
        fstp st(0)
        fld dword ptr [esp + 0x88]
        fadd dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0x88]
        fld dword ptr [esp + 0x8c]
        fadd dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0x8c]
        mov eax, 0x54e0bf
        call eax
        cdq
        mov ecx,0x3
        mov dword ptr [esp + 0x14],0x0
        idiv ecx
        mov ebp,dword ptr [esp + 0xb0]
        mov dword ptr [esp + 0x94],0x0
        mov dword ptr [esp + 0x40],0x0
        mov dword ptr [esp + 0x78],0x3e800000
        mov dword ptr [esp + 0x5c],0x3e800000
        lea esi,[esp + 0x30]
        mov ebx,0x4
        mov eax,edx
        xor edx,edx
        div ecx
        mov dword ptr [esp + 0x10],edx
        fild qword ptr [esp + 0x10]
        fmul dword ptr ds:[0x55c6a0]
        fmul dword ptr ds:[0x55c61c]
        fst dword ptr [esp + 0x58]
        fst dword ptr [esp + 0x3c]
        fadd dword ptr ds:[0x55c418]
        fst dword ptr [esp + 0x90]
        fstp dword ptr [esp + 0x74]
    L_477a47:
        lea edx,[esp + 0x1c]
        push edx
        push esi
        push ebp
        mov eax, 0x53c760
        call eax
        mov ecx,dword ptr [esp + 0x28]
        mov edx,dword ptr [esp + 0x2c]
        mov eax,esi
        add esp,0xc
        add esi,0x1c
        dec ebx
        mov dword ptr [eax],ecx
        mov ecx,dword ptr [esp + 0x24]
        mov dword ptr [eax + 0x4],edx
        mov dword ptr [eax + 0x8],ecx
        mov dword ptr [esi - 0x20],0xffffffff
        jnz L_477a47
        mov edx,dword ptr [esp + 0xb4]
        push -0x1
        push edi
        lea ecx,[esp + 0x30]
        mov eax,dword ptr [edx + 0x1a8]
        mov edx,dword ptr [esp + 0xb4]
        push eax
        mov eax,dword ptr [esp + 0xb4]
        push 0x1
        push 0x4
        push ecx
        push edx
        call dword ptr [eax + 0xf0]
        add esp,0x1c
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp,0x88
        ret
    }
}
RE_HOOK(0x477820, draw_quad_vec_477820, "81 ec 88 00 00 00");

// Wie 0x477820, aber die Strecke kommt aus dem Slot-Feld ab +0x174 des Objekts; setzt +0x168 auf 0, wenn +0x170 über
// g_volume_max liegt.
// FUNCTION: STTA 0x477ac0
__declspec(naked) void __cdecl draw_quad_slot_477ac0(int slot, const float* a, int renderer, int target, void* matrix,
                                                     void* obj) {
    __asm {
        sub esp,0x88
        mov ecx,dword ptr [esp + 0x8c]
        push ebx
        push ebp
        push esi
        mov esi,dword ptr [esp + 0xac]
        push edi
        mov edi,dword ptr [esp + 0xa0]
        lea eax,[ecx + ecx*0x2]
        lea ecx,[ecx + ecx*0x2 + 0x30]
        fld dword ptr [edi + 0x8]
        fmul dword ptr [esi + eax*0x8 + 0x184]
        fld dword ptr [edi + 0x4]
        fmul dword ptr [esi + eax*0x8 + 0x188]
        lea eax,[esi + eax*0x8]
        lea edx,[esi + ecx*0x8]
        fsubp st(1), st(0)
        fld dword ptr [edi]
        fmul dword ptr [eax + 0x188]
        fld dword ptr [edx]
        fmul dword ptr [edi + 0x8]
        lea ecx,[eax + 0x174]
        mov ebx,ecx
        fsubp st(1), st(0)
        mov ebp,dword ptr [ebx]
        mov dword ptr [esp + 0x30],ebp
        fstp dword ptr [esp + 0x14]
        fld dword ptr [edx]
        fmul dword ptr [edi + 0x4]
        fld dword ptr [edi]
        fmul dword ptr [eax + 0x184]
        mov ebp,dword ptr [ebx + 0x4]
        mov dword ptr [esp + 0x34],ebp
        fsubp st(1), st(0)
        mov ebx,dword ptr [ebx + 0x8]
        mov dword ptr [esp + 0x38],ebx
        mov ebx,dword ptr [ecx]
        fstp dword ptr [esp + 0x18]
        fld dword ptr [esi + 0x1a4]
        fmul dword ptr [edx]
        mov dword ptr [esp + 0x4c],ebx
        mov ebx,dword ptr [ecx + 0x4]
        mov ecx,dword ptr [ecx + 0x8]
        mov dword ptr [esp + 0x50],ebx
        fstp dword ptr [esp + 0x1c]
        fld dword ptr [esi + 0x1a4]
        fmul dword ptr [eax + 0x184]
        mov dword ptr [esp + 0x54],ecx
        fstp dword ptr [esp + 0x20]
        fld dword ptr [esi + 0x1a4]
        fmul dword ptr [eax + 0x188]
        fstp dword ptr [esp + 0x24]
        fld dword ptr [esp + 0x30]
        fadd dword ptr [esp + 0x1c]
        fstp dword ptr [esp + 0x68]
        fld dword ptr [esp + 0x34]
        fadd dword ptr [esp + 0x20]
        fstp dword ptr [esp + 0x6c]
        fld dword ptr [esp + 0x38]
        fadd dword ptr [esp + 0x24]
        fstp dword ptr [esp + 0x70]
        fld dword ptr [esp + 0x4c]
        fadd dword ptr [esp + 0x1c]
        fstp dword ptr [esp + 0x84]
        fld dword ptr [esp + 0x50]
        fadd dword ptr [esp + 0x20]
        fstp dword ptr [esp + 0x88]
        fld dword ptr [esp + 0x54]
        fadd dword ptr [esp + 0x24]
        mov dword ptr [esp + 0x94],0x3f620000
        mov dword ptr [esp + 0x40],0x3f620000
        mov dword ptr [esp + 0x78],0x3f7c0000
        mov dword ptr [esp + 0x5c],0x3f7c0000
        fstp dword ptr [esp + 0x8c]
        lea ebx,[esp + 0x30]
        mov ebp,0x4
        fmul dword ptr ds:[0x55c360]
        fld dword ptr [esp + 0x14]
        fmul dword ptr ds:[0x55c360]
        fstp dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x18]
        fmul dword ptr ds:[0x55c360]
        fstp dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x30]
        fadd st(0),st(1)
        fstp dword ptr [esp + 0x30]
        fld dword ptr [esp + 0x34]
        fadd dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0x34]
        fld dword ptr [esp + 0x38]
        fadd dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0x38]
        fld dword ptr [esp + 0x4c]
        fsub st(0),st(1)
        fstp dword ptr [esp + 0x4c]
        fld dword ptr [esp + 0x50]
        fsub dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0x50]
        fld dword ptr [esp + 0x54]
        fsub dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0x54]
        fld dword ptr [esp + 0x68]
        fsub st(0),st(1)
        fstp dword ptr [esp + 0x68]
        fld dword ptr [esp + 0x6c]
        fsub dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0x6c]
        fld dword ptr [esp + 0x70]
        fsub dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0x70]
        fld dword ptr [esp + 0x84]
        fadd st(0),st(1)
        fstp dword ptr [esp + 0x84]
        fstp st(0)
        fld dword ptr [esp + 0x88]
        fadd dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0x88]
        fld dword ptr [esp + 0x8c]
        fadd dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0x8c]
        fld dword ptr [esi + 0x170]
        fld st(0)
        fadd dword ptr ds:[0x55c45c]
        fst dword ptr [esp + 0x58]
        fstp dword ptr [esp + 0x3c]
        fst dword ptr [esp + 0x90]
        fstp dword ptr [esp + 0x74]
    L_477ce0:
        mov eax,dword ptr [esp + 0xac]
        lea edx,[esp + 0x1c]
        push edx
        push ebx
        push eax
        mov eax, 0x53c760
        call eax
        mov edx,dword ptr [esp + 0x28]
        mov eax,dword ptr [esp + 0x2c]
        mov ecx,ebx
        add esp,0xc
        add ebx,0x1c
        dec ebp
        mov dword ptr [ecx],edx
        mov edx,dword ptr [esp + 0x24]
        mov dword ptr [ecx + 0x4],eax
        mov dword ptr [ecx + 0x8],edx
        mov dword ptr [ebx - 0x20],0xffffffff
        jnz L_477ce0
        mov eax,dword ptr [esi + 0x1ac]
        mov edx,dword ptr [esp + 0xa8]
        push -0x1
        push edi
        push eax
        mov eax,dword ptr [esp + 0xb0]
        push 0x1
        lea ecx,[esp + 0x38]
        push 0x4
        push ecx
        push edx
        call dword ptr [eax + 0xf0]
        fld dword ptr [esi + 0x170]
        fcomp dword ptr ds:[0x55c30c]
        add esp,0x1c
        fnstsw ax
        test ah,0x41
        jnz L_477d61
        mov dword ptr [esi + 0x168],0x0
    L_477d61:
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp,0x88
        ret
    }
}
RE_HOOK(0x477ac0, draw_quad_slot_477ac0, "81 ec 88 00 00 00");

// ---- Welle 14, Paket w14_3 (0x47xxxx): Kamera, Bildschirmstrahl, Tooltips, Hover-Ziel

namespace {
auto* const global_5b7f20_get = re::orig<int __cdecl()>(0x4f00a0);
auto* const global_5b7e94_get = re::orig<int __cdecl()>(0x4f0000);
auto* const global_5b7e90_field_94_4f0290 = re::orig<int __cdecl()>(0x4f0290);
auto* const find_entry_containing_point_488dc0 = re::orig<void* __cdecl(void*, const float*)>(0x488dc0);
auto* const prog0_setup_48ec20 = re::orig<int __cdecl(int)>(0x48ec20);
auto* const hit_test_dispatch_404700 = re::orig<int __cdecl(int, void*)>(0x404700);
auto* const send_72d_ftol_4addc0 = re::orig<int __cdecl(const char*)>(0x4addc0);
auto* const fn_55ba20 = re::orig<int __cdecl(const char*, const char*, int)>(0x55ba20);
auto* const sub_47c8b0 = re::orig<int __cdecl(void*, int, int, int)>(0x47c8b0);
auto* const call_53a030_zero_53a010 = re::orig<void* __cdecl(const char*, int)>(0x53a010);
auto* const list_4_find_by_name_539ed0 = re::orig<void* __cdecl(void*, const char*)>(0x539ed0);
auto* const list_58_find_next_by_key_539f20 = re::orig<int __cdecl(int, int, int)>(0x539f20);
auto* const object_with_children_free_539ca0 = re::orig<void __cdecl(void*)>(0x539ca0);
auto* const view_vfunc_64_call_535150 = re::orig<int __cdecl(int)>(0x535150);
auto* const grid_tri_height_544540 = re::orig<int __cdecl(int, float*)>(0x544540);
auto* const ray_sphere_tree_trace_549420 =
    re::orig<int __cdecl(int, const float*, const float*, float, float*, float*)>(0x549420);
auto* const global_5ad720_exchange = re::orig<int __cdecl(int)>(0x54a4a0);
auto* const ctrl_down_533890 = re::orig<int __cdecl(void*)>(0x533890);
auto* const sub_47fc30 = re::orig<int __cdecl(int, float*, int*, int*)>(0x47fc30);
auto* const va_format = re::orig<const char* __cdecl(const char*, ...)>(0x533ff0);
const char* str_at(uint32_t addr) {
    return reinterpret_cast<const char*>(static_cast<uintptr_t>(addr));
}
}  // namespace
void* __cdecl pick_object_at_cursor_47dab0(void*, int, int);  // Nachbau weiter unten (0x47dab0)

// Eintrag unter dem Punkt pos im Knoten global_5b7f20+0x28 (0x488dc0).
// FUNCTION: STTA 0x47f4b0
void* __cdecl hit_entry_at_5b7f20_47f4b0(const float* pos) {
    void* node = at<void*>(reinterpret_cast<void*>(global_5b7f20_get()), 0x28);
    return find_entry_containing_point_488dc0(node, pos);
}
RE_HOOK(0x47f4b0, hit_entry_at_5b7f20_47f4b0, "e8 eb 0b 07 00 8b 4c 24 04");

// Zustand 3 (+0 = 3, +4 = Startzeit, +8 = 0) des Zustandsblocks obj+8 setzen und über 0x404700 melden.
// FUNCTION: STTA 0x47a120
int __cdecl timed_state_3_begin_47a120(void* /*unbenutzt*/, void* obj) {
    void* s = at<void*>(obj, 8);
    at<float>(s, 4) = frame_start_seconds();
    at<int>(s, 8) = 0;
    at<int>(s, 0) = 3;
    return hit_test_dispatch_404700(display_get(), obj);
}
RE_HOOK(0x47a120, timed_state_3_begin_47a120, "56 57 8b 7c 24 10 8b 77 08");

// Neigung der Kamera zum Ziel: acos-artige Funktion (0x53c570) aus (+0x30 - +0x18) durch die Länge des Vektors
// +0x10/+0x14/+0x18 minus +0x28/+0x2c/+0x30, 1 - Ergebnis nach +0x44. x87 bitgleich.
// FUNCTION: STTA 0x47bda0
__declspec(naked) void __cdecl orbit_pitch_47bda0(void* p) {
    __asm {
        push esi
        mov esi, dword ptr [esp + 8]
        push ecx
        fld dword ptr [esi + 0x30]
        fsub dword ptr [esi + 0x18]
        fstp dword ptr [esp + 0xc]
        fld dword ptr [esi + 0x10]
        fsub dword ptr [esi + 0x28]
        fld dword ptr [esi + 0x14]
        fsub dword ptr [esi + 0x2c]
        fld dword ptr [esi + 0x18]
        fsub dword ptr [esi + 0x30]
        fld st(0)
        fmul st(0), st(1)
        fld st(2)
        fmul st(0), st(3)
        faddp st(1), st(0)
        fld st(3)
        fmul st(0), st(4)
        faddp st(1), st(0)
        fstp dword ptr [esp]
        fstp st(0)
        fstp st(0)
        fstp st(0)
        mov eax, 0x53c9f0
        call eax
        fld dword ptr [esp + 0xc]
        fdiv st(0), st(1)
        fstp dword ptr [esp]
        fstp st(0)
        mov eax, 0x53c570
        call eax
        fsubr dword ptr ds:[0x55c3c0]
        add esp, 4
        fstp dword ptr [esi + 0x44]
        pop esi
        ret
    }
}
RE_HOOK(0x47bda0, orbit_pitch_47bda0, "56 8b 74 24 08 51 d9 46 30");

// Versatz für die Kamera um das Ziel: out = (c3c0 - p+0x20, 0, p+0x1c + c338); gehört das Ziel (state+0x34+8) zu p,
// dann zusätzlich die Neigung (0x47bda0). Nichts bei gesetzten Bits 0 und 3 im Zustand p+8. x87 bitgleich.
// FUNCTION: STTA 0x47bd50
__declspec(naked) void __cdecl orbit_target_offset_47bd50(void* p, float* out) {
    __asm {
        mov eax, dword ptr [esp + 4]
        mov edx, dword ptr [eax + 8]
        test byte ptr [edx], 9
        jnz Lend
        fld dword ptr ds:[0x55c3c0]
        fsub dword ptr [eax + 0x20]
        mov ecx, dword ptr [esp + 8]
        mov dword ptr [ecx + 4], 0
        fstp dword ptr [ecx]
        fld dword ptr [eax + 0x1c]
        fadd dword ptr ds:[0x55c338]
        fstp dword ptr [ecx + 8]
        mov ecx, dword ptr [edx + 0x34]
        mov edx, dword ptr [ecx + 8]
        mov ecx, dword ptr [eax + 4]
        cmp edx, ecx
        jnz Lend
        push eax
        mov edx, 0x47bda0
        call edx
        pop ecx
    Lend:
        ret
    }
}
RE_HOOK(0x47bd50, orbit_target_offset_47bd50, "8b 44 24 04 8b 50 08 f6 02 09");

// Kamera anwenden: Vektor aus 0x47be70 plus p+0x34..0x3c in ein Quaternion (0x53d170, global_5b7f18+0x24), p+0x28..0x30
// nach global_5b7f18+0x18. Rückgabe: global_5b7f18+0x18. x87 bitgleich.
// FUNCTION: STTA 0x47be00
__declspec(naked) void* __cdecl camera_apply_view_47be00(void* p) {
    __asm {
        sub esp, 0xc
        push esi
        mov esi, dword ptr [esp + 0x14]
        lea eax, [esp + 4]
        push eax
        push esi
        mov edx, 0x47be70
        call edx
        fld dword ptr [esp + 0xc]
        fadd dword ptr [esi + 0x34]
        fstp dword ptr [esp + 0xc]
        fld dword ptr [esp + 0x10]
        fadd dword ptr [esi + 0x38]
        fstp dword ptr [esp + 0x10]
        fld dword ptr [esp + 0x14]
        fadd dword ptr [esi + 0x3c]
        fstp dword ptr [esp + 0x14]
        mov eax, 0x4f0090
        call eax
        add eax, 0x24
        lea ecx, [esp + 0xc]
        push eax
        push ecx
        mov eax, 0x53d170
        call eax
        add esp, 0x10
        add esi, 0x28
        mov eax, 0x4f0090
        call eax
        mov edx, dword ptr [esi]
        add eax, 0x18
        mov dword ptr [eax], edx
        mov ecx, dword ptr [esi + 4]
        mov dword ptr [eax + 4], ecx
        mov edx, dword ptr [esi + 8]
        pop esi
        mov dword ptr [eax + 8], edx
        add esp, 0xc
        ret
    }
}
RE_HOOK(0x47be00, camera_apply_view_47be00, "83 ec 0c 56 8b 74 24 14 8d 44 24 04");

// Neigungswinkel p+0x1c aus dem Mittelvektor der Liste (0x47bb20): asin-artige Funktion (0x53c580) von v1 durch |v|,
// bei v0 > c590 mit c3a8 multipliziert, plus c338. x87 bitgleich.
// FUNCTION: STTA 0x47c3f0
__declspec(naked) void __cdecl camera_pitch_from_list_47c3f0(void* p) {
    __asm {
        sub esp, 0xc
        lea eax, [esp]
        push esi
        mov esi, dword ptr [esp + 0x14]
        push eax
        push esi
        mov edx, 0x47bb20
        call edx
        add esp, 8
        test eax, eax
        jz Lend
        fld dword ptr [esp + 8]
        fstp dword ptr [esp + 0x14]
        fld dword ptr [esp + 0xc]
        fmul dword ptr [esp + 0xc]
        fld dword ptr [esp + 8]
        fmul dword ptr [esp + 8]
        push ecx
        faddp st(1), st(0)
        fld dword ptr [esp + 8]
        fmul dword ptr [esp + 8]
        faddp st(1), st(0)
        fstp dword ptr [esp]
        mov eax, 0x53c9f0
        call eax
        fdivr dword ptr [esp + 0x18]
        fstp dword ptr [esp]
        mov eax, 0x53c580
        call eax
        fld dword ptr [esp + 8]
        fcomp qword ptr ds:[0x55c590]
        add esp, 4
        fnstsw ax
        test ah, 0x41
        jnz Lskip
        fmul dword ptr ds:[0x55c3a8]
    Lskip:
        fadd dword ptr ds:[0x55c338]
        fstp dword ptr [esi + 0x1c]
    Lend:
        pop esi
        add esp, 0xc
        ret
    }
}
RE_HOOK(0x47c3f0, camera_pitch_from_list_47c3f0, "83 ec 0c 8d 44 24 00 56 8b 74 24 14");

// Winkel *a auf *b zu (beide vorher mit 0x47bce0 normalisiert, Differenz in den Bereich +-pi gebracht): bei Abstand
// innerhalb +-eps auf *b setzen und *cnt erhöhen, sonst *a += d * k (x87 bitgleich).
// FUNCTION: STTA 0x47c1a0
__declspec(naked) void __cdecl angle_approach_47c1a0(float* a, float* b, float eps, float k, int* cnt) {
    __asm {
        push esi
        mov esi, dword ptr [esp + 8]
        push edi
        push esi
        mov eax, 0x47bce0
        call eax
        mov edi, dword ptr [esp + 0x14]
        push edi
        mov eax, 0x47bce0
        call eax
        fld dword ptr [edi]
        fsub dword ptr [esi]
        add esp, 8
        fcom dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 1
        jnz Lneg
        fcom dword ptr ds:[0x55c338]
        fnstsw ax
        test ah, 0x41
        jnz Lcmp
        fsub dword ptr ds:[0x55c47c]
        jmp Lcmp
    Lneg:
        fcom dword ptr ds:[0x55c4e8]
        fnstsw ax
        test ah, 1
        jz Lcmp
        fadd dword ptr ds:[0x55c47c]
    Lcmp:
        fcom dword ptr [esp + 0x14]
        fnstsw ax
        test ah, 1
        jz Lstep
        fld dword ptr [esp + 0x14]
        fchs
        fld st(1)
        fcompp
        fnstsw ax
        test ah, 0x41
        jnz Lstep
        mov eax, dword ptr [edi]
        pop edi
        mov dword ptr [esi], eax
        mov eax, dword ptr [esp + 0x18]
        fstp st(0)
        mov ecx, dword ptr [eax]
        pop esi
        inc ecx
        mov dword ptr [eax], ecx
        ret
    Lstep:
        fmul dword ptr [esp + 0x18]
        pop edi
        fadd dword ptr [esi]
        fstp dword ptr [esi]
        pop esi
        ret
    }
}
RE_HOOK(0x47c1a0, angle_approach_47c1a0, "56 8b 74 24 08 57 56");

// Kamerawinkel +0x1c (Azimut, mit atan über 0x54e1c0, Spiegelung um c47c) und +0x20 (Höhe, 0x53c570) aus dem Abstand
// der Kamera global_5b7f18+0x18 zu p+0x10; bei Zugehörigkeit zum Zustand (+0x34+8 gleich p+4) Entfernung nach
// state+0x38. x87 bitgleich.
// FUNCTION: STTA 0x47c230
__declspec(naked) void __cdecl camera_angles_to_target_47c230(void* p) {
    __asm {
        sub esp, 0x14
        push ebx
        push esi
        mov esi, dword ptr [esp + 0x20]
        push edi
        mov ebx, dword ptr [esi + 8]
        mov eax, 0x4f0090
        call eax
        mov edi, eax
        push ecx
        add edi, 0x18
        fld dword ptr [edi]
        fsub dword ptr [esi + 0x10]
        fld dword ptr [edi + 4]
        fsub dword ptr [esi + 0x14]
        fstp dword ptr [esp + 0x1c]
        fld dword ptr [edi + 8]
        fsub dword ptr [esi + 0x18]
        fstp dword ptr [esp + 0x20]
        fld dword ptr [esp + 0x1c]
        fmul dword ptr [esp + 0x1c]
        fstp dword ptr [esp + 0x10]
        fld st(0)
        fmul st(0), st(1)
        fstp dword ptr [esp + 0x28]
        fstp st(0)
        fld dword ptr [esp + 0x28]
        fadd dword ptr [esp + 0x10]
        fstp dword ptr [esp]
        mov eax, 0x53c9f0
        call eax
        fst dword ptr [esp + 0x14]
        fcomp dword ptr ds:[0x55c324]
        add esp, 4
        fnstsw ax
        test ah, 0x40
        jnz Lz
        fld dword ptr [esp + 0x18]
        fdiv dword ptr [esp + 0x10]
        mov eax, 0x54e1c0
        call eax
        fld dword ptr [edi]
        fcomp dword ptr [esi + 0x10]
        fnstsw ax
        test ah, 0x41
        jnz Lstore
        fsubr dword ptr ds:[0x55c47c]
    Lstore:
        fstp dword ptr [esi + 0x1c]
    Lz:
        fld dword ptr [esp + 0x1c]
        fmul dword ptr [esp + 0x1c]
        push ecx
        fadd dword ptr [esp + 0x28]
        fadd dword ptr [esp + 0x10]
        fstp dword ptr [esp]
        mov eax, 0x53c9f0
        call eax
        fstp dword ptr [esp + 0x28]
        fld dword ptr [edi + 8]
        fsub dword ptr [esi + 0x18]
        fdiv dword ptr [esp + 0x28]
        fstp dword ptr [esp]
        mov eax, 0x53c570
        call eax
        fstp dword ptr [esi + 0x20]
        mov eax, dword ptr [ebx + 0x34]
        add esp, 4
        mov ecx, dword ptr [eax + 8]
        mov eax, dword ptr [esi + 4]
        cmp ecx, eax
        jnz Lend
        mov edx, dword ptr [esp + 0x24]
        mov dword ptr [ebx + 0x38], edx
    Lend:
        pop edi
        pop esi
        pop ebx
        add esp, 0x14
        ret
    }
}
RE_HOOK(0x47c230, camera_angles_to_target_47c230, "83 ec 14 53 56 8b 74 24 20 57");

// Kamera dem Ziel nachführen: Zeitanteil frame_seconds_avg, Zähler p+0x50; Winkel +0x20 gegen +0x40 (0x47c1a0), Höhe
// state+0x38 gegen +0x24 (0x47c160), danach Position über 0x47c790/0x47bd50 und +0x34/+0x38/+0x3c gegen
// +0x44/+0x48/+0x4c. Rückgabe 1, wenn die Zeit abgelaufen ist, zwei Schritte fertig oder alle fünf Schritte fertig
// sind. x87 bitgleich.
// FUNCTION: STTA 0x47c050
__declspec(naked) int __cdecl camera_follow_step_47c050(void* p) {
    __asm {
        push ecx
        push ebx
        push esi
        mov esi, dword ptr [esp + 0x10]
        push edi
        mov dword ptr [esp + 0x14], 0
        mov ebx, dword ptr [esi + 8]
        mov eax, 0x533f10
        call eax
        fmul dword ptr ds:[0x55c340]
        fstp dword ptr [esp + 0xc]
        mov eax, 0x533f10
        call eax
        fadd dword ptr [esi + 0x50]
        fst dword ptr [esi + 0x50]
        fcomp dword ptr ds:[0x55c340]
        fnstsw ax
        test ah, 0x41
        jnz Lgo
        pop edi
        pop esi
        mov eax, 1
        pop ebx
        pop ecx
        ret
    Lgo:
        mov edi, dword ptr [esp + 0xc]
        lea eax, [esp + 0x14]
        push eax
        push edi
        lea ecx, [esi + 0x40]
        push 0x3ca3d70a
        lea edx, [esi + 0x20]
        push ecx
        push edx
        mov eax, 0x47c1a0
        call eax
        mov eax, dword ptr [ebx + 0x34]
        add esp, 0x14
        mov ecx, dword ptr [eax + 8]
        mov eax, dword ptr [esi + 4]
        cmp ecx, eax
        jnz Lskip
        lea edx, [esp + 0x14]
        lea eax, [esi + 0x24]
        push edx
        push edi
        push 0x3e4ccccd
        add ebx, 0x38
        push eax
        push ebx
        mov eax, 0x47c160
        call eax
        add esp, 0x14
    Lskip:
        cmp dword ptr [esp + 0x14], 2
        jnz Lcont
        pop edi
        pop esi
        mov eax, 1
        pop ebx
        pop ecx
        ret
    Lcont:
        push esi
        mov eax, 0x47c790
        call eax
        lea ebx, [esi + 0x44]
        push ebx
        push esi
        mov eax, 0x47bd50
        call eax
        lea ecx, [esp + 0x20]
        lea edx, [esi + 0x34]
        push ecx
        push edi
        push 0x3ca3d70a
        push ebx
        push edx
        mov eax, 0x47c1a0
        call eax
        lea eax, [esp + 0x34]
        lea ecx, [esi + 0x48]
        push eax
        push edi
        push 0x3ca3d70a
        lea edx, [esi + 0x38]
        push ecx
        push edx
        mov eax, 0x47c1a0
        call eax
        lea eax, [esp + 0x48]
        lea ecx, [esi + 0x4c]
        push eax
        push edi
        push 0x3ca3d70a
        add esi, 0x3c
        push ecx
        push esi
        mov eax, 0x47c1a0
        call eax
        mov ecx, dword ptr [esp + 0x5c]
        add esp, 0x48
        xor eax, eax
        cmp ecx, 5
        pop edi
        pop esi
        setz al
        pop ebx
        pop ecx
        ret
    }
}
RE_HOOK(0x47c050, camera_follow_step_47c050, "51 53 56 8b 74 24 10 57");

// Kamera je Frame: Zustand p+8, Schwerpunkt/Entfernung (0x47c470, 0x47c670), Neigung (0x47c3f0); mit Bit 0 in +0xc die
// Winkel dem Ziel nachführen (0x47c230, 0x47c050), sonst Kreisbahn (0x47c790) mit Versatz (0x47bd50) nach +0x34;
// gehört der Zustand zu p, noch Begrenzung (0x47c310), Boden (0x47c390) und Ansicht (0x47be00).
// FUNCTION: STTA 0x47bfa0
void __cdecl camera_update_47bfa0(void* cam) {
    uint32_t* st = at<uint32_t*>(cam, 8);
    uint32_t flags = *st;
    if (!(flags & 1)) {
        centroid_or_cleanup_47c470(cam);
        list_max_dist_47c670(cam);
        flags = *st;
        if ((flags & 4) && !(at<uint8_t>(cam, 0xc) & 1)) st[0xe] = at<uint32_t>(cam, 0x24);
    }
    if (flags & 0x10) camera_pitch_from_list_47c3f0(cam);
    if (at<uint8_t>(cam, 0xc) & 1) {
        camera_angles_to_target_47c230(cam);
        if (camera_follow_step_47c050(cam) == 1) at<uint32_t>(cam, 0xc) &= ~1u;
    } else {
        orbit_pos_47c790(cam);
        orbit_target_offset_47bd50(cam, &at<float>(cam, 0x44));
        at<int>(cam, 0x34) = at<int>(cam, 0x44);
        at<int>(cam, 0x38) = at<int>(cam, 0x48);
        at<int>(cam, 0x3c) = at<int>(cam, 0x4c);
    }
    if (at<int>(at<void*>(st, 0x34), 8) == at<int>(cam, 4)) {
        clamp_xy_camera_points_47c310(cam);
        obj_raise_to_ground_47c390(cam);
        camera_apply_view_47be00(cam);
    }
}
RE_HOOK(0x47bfa0, camera_update_47bfa0, "55 56 8b 74 24 0c 8b 6e 08 8b 45 00");

// Zustandsblock obj+8 aus den Feldern der Quelle src (+0x28c/+0x290 als unsigned, +0x294/+0x298 als int in float,
// Startzeit) füllen und je nach Bits in +0x280/+0x284 die Zustände 4, 6, 5, 8, 7 über 0x404700 melden. x87 bitgleich.
// FUNCTION: STTA 0x47a000
__declspec(naked) void __cdecl timed_state_init_47a000(void* src, void* obj) {
    __asm {
        sub esp, 8
        push ebx
        push ebp
        push esi
        mov ebp, dword ptr [esp + 0x1c]
        push edi
        mov edi, dword ptr [esp + 0x1c]
        mov esi, dword ptr [ebp + 8]
        xor ebx, ebx
        mov eax, dword ptr [edi + 0x28c]
        mov dword ptr [esp + 0x14], ebx
        mov dword ptr [esp + 0x10], eax
        fild qword ptr [esp + 0x10]
        mov dword ptr [esp + 0x14], ebx
        fstp dword ptr [esi + 0x1c]
        mov ecx, dword ptr [edi + 0x290]
        mov dword ptr [esp + 0x10], ecx
        fild qword ptr [esp + 0x10]
        fstp dword ptr [esi + 0x20]
        fild dword ptr [edi + 0x294]
        fstp dword ptr [esi + 0x14]
        fild dword ptr [edi + 0x298]
        mov dword ptr [esi + 0xc], ebx
        mov dword ptr [esi + 0x10], ebx
        mov word ptr [esi + 0x24], bx
        fstp dword ptr [esi + 0x18]
        mov eax, 0x533ec0
        call eax
        fstp dword ptr [esi + 4]
        fld dword ptr [esi + 0x1c]
        fcomp dword ptr ds:[0x55c324]
        mov dword ptr [esi + 8], ebx
        fnstsw ax
        test ah, 0x40
        jz Lrun
        fld dword ptr [esi + 0x20]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x40
        jnz Lnext1
    Lrun:
        push ebp
        mov dword ptr [esi], 4
        mov eax, 0x402450
        call eax
        push eax
        mov eax, 0x404700
        call eax
        add esp, 8
    Lnext1:
        mov al, byte ptr [edi + 0x280]
        mov bl, 1
        test bl, al
        jz Lnext2
        push ebp
        mov dword ptr [esi], 6
        mov eax, 0x402450
        call eax
        push eax
        mov eax, 0x404700
        call eax
        add esp, 8
    Lnext2:
        test byte ptr [edi + 0x284], bl
        jz Lnext3
        push ebp
        mov dword ptr [esi], 5
        mov eax, 0x402450
        call eax
        push eax
        mov eax, 0x404700
        call eax
        add esp, 8
    Lnext3:
        mov al, byte ptr [edi + 0x280]
        mov bl, 2
        test bl, al
        jz Lnext4
        push ebp
        mov dword ptr [esi], 8
        mov eax, 0x402450
        call eax
        push eax
        mov eax, 0x404700
        call eax
        add esp, 8
    Lnext4:
        test byte ptr [edi + 0x284], bl
        jz Lend
        push ebp
        mov dword ptr [esi], 7
        mov eax, 0x402450
        call eax
        push eax
        mov eax, 0x404700
        call eax
        add esp, 8
    Lend:
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 8
        ret
    }
}
RE_HOOK(0x47a000, timed_state_init_47a000, "83 ec 08 53 55 56 8b 6c 24 1c 57");

// Ansichtspunkt vor dem Objekt: Vektor (0,-1,0) mit dem Quaternion von p+4 (+0x24) drehen, mit c744 skalieren und
// um p+4+0x18 verschieben (nach p+0x1c); liegt er in einem Knoten (0x488dc0 auf g_node_5d20fc), Bit 0x20 in +8
// löschen und Nachricht 0x1c15 (kein Ziel) bzw. 0x1c26 (Ziel aus +0x10) senden. x87 bitgleich.
// FUNCTION: STTA 0x477d70
__declspec(naked) void __cdecl view_ahead_hit_flag20_477d70(void* p) {
    __asm {
        sub esp, 0x10
        push esi
        mov esi, dword ptr [esp + 0x18]
        push edi
        lea eax, [esp + 0xc]
        mov ecx, dword ptr [esi + 4]
        lea edi, [esi + 0x1c]
        push edi
        add ecx, 0x24
        push eax
        push ecx
        mov dword ptr [esp + 0x18], 0
        mov dword ptr [esp + 0x1c], 0xbf800000
        mov dword ptr [esp + 0x20], 0
        mov eax, 0x53d050
        call eax
        fld dword ptr [edi]
        fmul dword ptr ds:[0x55c744]
        fst dword ptr [edi]
        fld dword ptr [esi + 0x20]
        fmul dword ptr ds:[0x55c744]
        mov eax, dword ptr [esi + 4]
        push edi
        fst dword ptr [esp + 0x2c]
        fstp dword ptr [esi + 0x20]
        fld dword ptr [esi + 0x24]
        fmul dword ptr ds:[0x55c744]
        fst dword ptr [esp + 0x18]
        fstp dword ptr [esi + 0x24]
        fadd dword ptr [eax + 0x18]
        fstp dword ptr [edi]
        fld dword ptr [esp + 0x2c]
        fadd dword ptr [eax + 0x1c]
        fstp dword ptr [esi + 0x20]
        fld dword ptr [esp + 0x18]
        fadd dword ptr [eax + 0x20]
        fstp dword ptr [esi + 0x24]
        mov edx, dword ptr ds:[0x5d20fc]
        push edx
        mov eax, 0x488dc0
        call eax
        add esp, 0x14
        test eax, eax
        jz Lend
        mov edx, dword ptr [esi + 8]
        mov eax, dword ptr [esi + 0x10]
        and edx, 0xffffffdf
        push eax
        mov dword ptr [esi + 8], edx
        mov eax, 0x49ad60
        call eax
        add esp, 4
        test eax, eax
        push 0
        jnz Lfound
        mov ecx, dword ptr [esi]
        push 0
        push 0x1c15
        mov edx, dword ptr [ecx + 0xcc]
        push edx
        mov ecx, 0x5381c0
        call ecx
        add esp, 0x10
        pop edi
        pop esi
        add esp, 0x10
        ret
    Lfound:
        mov eax, dword ptr [eax + 0xcc]
        push edi
        push 0x1c26
        push eax
        mov ecx, 0x5381c0
        call ecx
        add esp, 0x10
    Lend:
        pop edi
        pop esi
        add esp, 0x10
        ret
    }
}
RE_HOOK(0x477d70, view_ahead_hit_flag20_477d70, "83 ec 10 56 8b 74 24 18 57");

// Wie 0x477d70, aber mit Bit 0x40 in +8 und den Nachrichten 0x1c15 / 0x1c27 (vierter Wert: [p]+0x10). x87 bitgleich.
// FUNCTION: STTA 0x477e60
__declspec(naked) void __cdecl view_ahead_hit_flag40_477e60(void* p) {
    __asm {
        sub esp, 0x10
        push esi
        mov esi, dword ptr [esp + 0x18]
        push edi
        lea eax, [esp + 0xc]
        mov ecx, dword ptr [esi + 4]
        lea edi, [esi + 0x1c]
        push edi
        add ecx, 0x24
        push eax
        push ecx
        mov dword ptr [esp + 0x18], 0
        mov dword ptr [esp + 0x1c], 0xbf800000
        mov dword ptr [esp + 0x20], 0
        mov eax, 0x53d050
        call eax
        fld dword ptr [edi]
        fmul dword ptr ds:[0x55c744]
        fst dword ptr [edi]
        fld dword ptr [esi + 0x20]
        fmul dword ptr ds:[0x55c744]
        mov eax, dword ptr [esi + 4]
        push edi
        fst dword ptr [esp + 0x2c]
        fstp dword ptr [esi + 0x20]
        fld dword ptr [esi + 0x24]
        fmul dword ptr ds:[0x55c744]
        fst dword ptr [esp + 0x18]
        fstp dword ptr [esi + 0x24]
        fadd dword ptr [eax + 0x18]
        fstp dword ptr [edi]
        fld dword ptr [esp + 0x2c]
        fadd dword ptr [eax + 0x1c]
        fstp dword ptr [esi + 0x20]
        fld dword ptr [esp + 0x18]
        fadd dword ptr [eax + 0x20]
        fstp dword ptr [esi + 0x24]
        mov edx, dword ptr ds:[0x5d20fc]
        push edx
        mov eax, 0x488dc0
        call eax
        add esp, 0x14
        test eax, eax
        jz Lend
        mov edx, dword ptr [esi + 8]
        mov eax, dword ptr [esi + 0x10]
        and edx, 0xffffffbf
        push eax
        mov dword ptr [esi + 8], edx
        mov eax, 0x49ad60
        call eax
        add esp, 4
        test eax, eax
        jnz Lfound
        mov ecx, dword ptr [esi]
        push eax
        push eax
        push 0x1c15
        mov edx, dword ptr [ecx + 0xcc]
        push edx
        mov ecx, 0x5381c0
        call ecx
        add esp, 0x10
        pop edi
        pop esi
        add esp, 0x10
        ret
    Lfound:
        mov ecx, dword ptr [esi]
        mov eax, dword ptr [eax + 0xcc]
        mov edx, dword ptr [ecx + 0x10]
        push edx
        push edi
        push 0x1c27
        push eax
        mov ecx, 0x5381c0
        call ecx
        add esp, 0x10
    Lend:
        pop edi
        pop esi
        add esp, 0x10
        ret
    }
}
RE_HOOK(0x477e60, view_ahead_hit_flag40_477e60, "83 ec 10 56 8b 74 24 18 57");

// Bildschirmrechteck des Objekts p (aus fields_select_47f1a0, bei Bit 0x10000 in +0x5c wird es zurückgesetzt) ins Log
// schreiben; ist die Fläche nicht größer als g_scale_55c568, dann 0x47f4d0, sonst 0x47fe40; danach clear_pos_47f180.
// Rückgabe: Ergebnis von clear_pos_47f180. x87 bitgleich.
// FUNCTION: STTA 0x47f090
__declspec(naked) void* __cdecl screen_rect_update_47f090(void* p) {
    __asm {
        sub esp, 0x74
        push esi
        mov eax, 0x4f0000
        call eax
        push eax
        mov eax, 0x535150
        call eax
        mov eax, 0x402450
        call eax
        mov eax, dword ptr [eax + 0x74]
        lea ecx, [esp + 0x1c]
        push ecx
        mov eax, dword ptr [eax + 8]
        call dword ptr [eax + 0x78]
        mov esi, dword ptr [esp + 0x84]
        lea edx, [esp + 0x18]
        lea eax, [esp + 0x10]
        push edx
        push eax
        push esi
        mov eax, 0x47f1a0
        call eax
        mov eax, dword ptr [esi + 0x5c]
        add esp, 0x14
        test eax, 0x10000
        jz Lrect
        mov ecx, dword ptr [esp + 8]
        mov edx, dword ptr [esp + 0xc]
        and eax, 0xfffeffff
        mov dword ptr [esp + 0x10], ecx
        mov dword ptr [esp + 0x14], edx
        mov dword ptr [esi + 0x5c], eax
    Lrect:
        fld dword ptr [esp + 0x14]
        fsub dword ptr [esp + 0xc]
        fld dword ptr [esp + 0x10]
        fsub dword ptr [esp + 8]
        sub esp, 8
        fmulp st(1), st(0)
        sub esp, 8
        sub esp, 8
        fstp dword ptr [esp + 0x1c]
        fld dword ptr [esp + 0x24]
        fstp qword ptr [esp + 0x10]
        fld dword ptr [esp + 0x20]
        fstp qword ptr [esp + 8]
        fld dword ptr [esp + 0x2c]
        fstp qword ptr [esp]
        fld dword ptr [esp + 0x28]
        sub esp, 8
        fstp qword ptr [esp]
        push 0x568fc8
        mov eax, 0x531e00
        call eax
        fld dword ptr [esp + 0x28]
        fcomp dword ptr ds:[0x55c568]
        add esp, 0x24
        fnstsw ax
        test ah, 0x41
        jz Lbig
        push esi
        mov eax, 0x47f4d0
        call eax
        add esp, 4
        push esi
        mov eax, 0x47f180
        call eax
        add esp, 4
        pop esi
        add esp, 0x74
        ret
    Lbig:
        lea eax, [esp + 0x18]
        push eax
        push esi
        mov eax, 0x47fe40
        call eax
        add esp, 8
        push esi
        mov eax, 0x47f180
        call eax
        add esp, 4
        pop esi
        add esp, 0x74
        ret
    }
}
RE_HOOK(0x47f090, screen_rect_update_47f090, "83 ec 74 56 e8 67 0f 07 00");

// Namenstest für das Chat-Osterei: für jeden der 19 Namenseinträge ab 0x566920 (je 0x200 Byte, Text +0x100) prüfen, ob
// der Spielername (global_5b7e90 -> +0x94 -> +0x1f4) mit dem Namen beginnt (0x55ba20), dann "%s: %s" melden (0x4addc0).
// FUNCTION: STTA 0x47c840
void __cdecl name_easter_egg_47c840() {
    const char* player = at<const char*>(reinterpret_cast<void*>(global_5b7e90_field_94_4f0290()), 0x1f4);
    if (!player) return;
    for (uint32_t e = 0x566920; e < 0x568f20; e += 0x200) {
        const char* name = str_at(e);
        if (fn_55ba20(player, name, static_cast<int>(strlen(name))) == 0)
            send_72d_ftol_4addc0(va_format(str_at(0x568f24), name, str_at(e + 0x100), 0x40400000));
    }
}
RE_HOOK(0x47c840, name_easter_egg_47c840, "53 e8 4a 3a 07 00 8b 98 f4 01 00 00");

// Nach Bit 0 in +0x5c (und ohne Bit 1) zurücksetzen und je nach +0x68 (1, 2, sonst) 0x47c8b0 und Meldung 0x283 senden.
// Rückgabe: letzter Aufruf, sonst das Flag-Feld.
// FUNCTION: STTA 0x47dec0
int __cdecl state_flag1_clear_dispatch_47dec0(void* p) {
    const int flags = at<int>(p, 0x5c);
    if (!(flags & 1) || (flags & 2)) return flags;
    at<int>(p, 0x5c) = flags & ~1;
    const int mode = at<int>(p, 0x68);
    if (mode == 1) {
        sub_47c8b0(p, 0x266, 1, 0);
        at<int>(p, 0x50) = 0xb;
        return send_125_49ab80(0x283, 2, 0);
    }
    if (mode == 2) {
        const int r = sub_47c8b0(p, 0x26e, 1, 1);
        at<int>(p, 0x50) = 0xb;
        return r;
    }
    sub_47c8b0(p, 0x266, 1, 0);
    return send_125_49ab80(0x283, 2, 0);
}
RE_HOOK(0x47dec0, state_flag1_clear_dispatch_47dec0, "56 8b 74 24 08 8b 46 5c a8 01");

// Drei Tooltip-Boxen (Liste "ToolTipBox" aus common.b2d, je 0x34 Byte) nach obj+0x1e0, +0x214, +0x248 kopieren,
// obj+0x1dc = 0. Rückgabe 1.
// FUNCTION: STTA 0x47a2a0
int __cdecl tooltip_boxes_load_47a2a0(void* obj) {
    void* file = call_53a030_zero_53a010(str_at(0x56665c), display_get());
    void* list = list_4_find_by_name_539ed0(file, str_at(0x566650));
    uint8_t* dst = &at<uint8_t>(obj, 0x1e0);
    for (int i = 0; i < 3; ++i) {
        void* src = reinterpret_cast<void*>(list_58_find_next_by_key_539f20(reinterpret_cast<int>(list), 0, i));
        std::memcpy(dst, src, 0x34);
        dst += 0x34;
    }
    object_with_children_free_539ca0(file);
    at<int>(obj, 0x1dc) = 0;
    return 1;
}
RE_HOOK(0x47a2a0, tooltip_boxes_load_47a2a0, "83 ec 08 53 55 56 57 e8 a4 81 f8 ff");

// Strahl durch die Bildschirmposition (x, y) abfragen: Sicht-Matrix über den Anzeigeobjekt-Vtable (+0x78), Richtung
// über 0x47fac0, Ausgangspunkt aus +0x24 der Matrix (+0x30..0x38), Nachricht 0x121 an global_5b7ec4 mit
// Zeigerblock; Rückgabe: Ergebnisfeld des Blocks.
// FUNCTION: STTA 0x47eed0
int __cdecl screen_ray_query_47eed0(int x, int y) {
    struct Query121 {
        uint32_t max_dist_bits;  // 0x4cbebc20 (1e8)
        float* dir;
        float* out;
        float* origin;
        Query121* self;
        uint32_t result;
        float origin_v[3];
        float dir_v[3];
        float out_v[3];
    };
    view_vfunc_64_call_535150(global_5b7e94_get());
    uint8_t matrix[0x60];
    void* disp = reinterpret_cast<void*>(display_get());
    void* vt = at<void*>(at<void*>(disp, 0x74), 8);
    at<void(__cdecl*)(void*)>(vt, 0x78)(matrix);
    Query121 q = {};
    vec3_from_screen_47fac0(x, y, q.dir_v, matrix);
    void* m24 = at<void*>(matrix, 0x24);
    std::memcpy(q.origin_v, &at<uint8_t>(m24, 0x30), sizeof q.origin_v);
    q.max_dist_bits = 0x4cbebc20;
    q.dir = q.dir_v;
    q.out = q.out_v;
    q.origin = q.origin_v;
    q.self = &q;
    q.result = 0;
    input_dispatch(global_5b7ec4_get(), 0x121, reinterpret_cast<int>(&q.dir), 0);
    return static_cast<int>(q.result);
}
RE_HOOK(0x47eed0, screen_ray_query_47eed0, "81 ec 9c 00 00 00 e8 25 11 07 00");

// Bodenpunkt unter der Bildschirmposition screen (x, y): Höhe über das Gitter (0x544540) und Strahl nach unten
// (0x549420, Länge 1000); bei Treffer-Rückgabe 0 gilt die Höhe aus dem Gitter. Ergebnis nach out, Rückgabe: ob
// 0x47f4b0 an out einen Eintrag findet.
// FUNCTION: STTA 0x47fd70
int __cdecl pick_ground_point_47fd70(const float* screen, float* out) {
    float from[3] = {screen[0], screen[1], 500.0f};
    float probe[3] = {screen[0], screen[1], 500.0f};
    float down[3] = {0.0f, 0.0f, -1.0f};
    float max_dist = 1000000.0f;
    const int saved = global_5ad720_exchange(0x80);
    grid_tri_height_544540(global_5b7f14_get(), probe);
    if (ray_sphere_tree_trace_549420(global_5b7f14_get(), from, down, 1000.0f, out, &max_dist) == 0) {
        out[0] = probe[0];
        out[1] = probe[1];
        out[2] = probe[2];
    }
    global_5ad720_exchange(saved);
    return hit_entry_at_5b7f20_47f4b0(out) != nullptr;
}
RE_HOOK(0x47fd70, pick_ground_point_47fd70, "83 ec 24 8b 44 24 28 56");

// Auswahl beenden: bei Bit 0x10000000 in +0x18 mit gedrückter Strg-Taste (Gerät 1) und gesetztem Bit 0x800000 Nachricht
// 0x120, ohne Strg 0x11e und 0x11f (mit +0x14), sonst 0x11f; dazu 0x283 an +0xcc und 0x48ec20.
// FUNCTION: STTA 0x47fb50
void __cdecl select_release_47fb50(void* obj) {
    if (!(at<uint32_t>(obj, 0x18) & 0x10000000)) return;
    int ctrl = 0;
    uint32_t* dev = input_device_at(1);
    if (dev) ctrl = ctrl_down_533890(dev);
    if (!send_11b_49adc0()) return;
    const int self = reinterpret_cast<int>(obj);
    if (!ctrl) {
        input_dispatch(global_5b7ec4_get(), 0x11e, 0, 0);
        input_dispatch(global_5b7ec4_get(), 0x11f, self, at<int>(obj, 0x14));
    } else if (at<uint32_t>(obj, 0x18) & 0x800000) {
        input_dispatch(global_5b7ec4_get(), 0x120, self, 0);
        prog0_setup_48ec20(global_5b7ec4_get());
        return;
    } else {
        input_dispatch(global_5b7ec4_get(), 0x11f, self, 0);
    }
    input_dispatch(at<int>(obj, 0xcc), 0x283, 1, 0);
    prog0_setup_48ec20(global_5b7ec4_get());
}
RE_HOOK(0x47fb50, select_release_47fb50, "56 8b 74 24 08 57 33 ff");

// Ziel unter dem Zeiger bestimmen (0x47fc30), daraus +0xf4 (Ziel), +0x104 (Seite 1/2), +0x10c (Antwort auf 0x24f),
// +0x108 (1 oder 2) und +0xf8..0x100 (Vektor) setzen.
// FUNCTION: STTA 0x47dce0
void __cdecl hover_target_update_47dce0(void* obj, int arg2) {
    int slot = 0;
    float vec[3] = {};
    at<int>(obj, 0x104) = 0;
    at<int>(obj, 0x108) = 0;
    sub_47fc30(arg2, vec, &at<int>(obj, 0x110), &slot);
    void* fallback = nullptr;
    void* hovered = at<void*>(obj, 0x110);
    if (hovered) {
        void* a = at<void*>(hovered, 0xc8);
        if (a) {
            fallback = a;
        } else {
            void* b = at<void*>(hovered, 0xcc);
            if (b && at<float>(b, 0x84) > g_volume_min) fallback = b;
        }
    }
    void* target = pick_object_at_cursor_47dab0(obj, arg2, slot);
    if (!target) target = fallback;
    if (target) {
        void* viewer = send_11b_49adc0();
        if (viewer) at<int>(obj, 0x104) = (at<int>(target, 0x14) != at<int>(viewer, 8)) + 1;
        void* dest = at<void*>(target, 0xcc);
        if (dest)
            at<int>(obj, 0x10c) = input_dispatch(reinterpret_cast<int>(dest), 0x24f, 0, 0);
        else
            at<int>(obj, 0x10c) = 0;
    }
    at<void*>(obj, 0xf4) = target;
    void* entry = hit_entry_at_5b7f20_47f4b0(vec);
    at<int>(obj, 0x108) = 2;
    if (max_ftol_check_47de00(entry) == 1) at<int>(obj, 0x108) = 1;
    std::memcpy(&at<uint8_t>(obj, 0xf8), vec, sizeof vec);
}
RE_HOOK(0x47dce0, hover_target_update_47dce0, "83 ec 0c 8d 44 24 10 8d 4c 24 00 53");

// ---- Welle 15 (Paket w15_3)
// "Export/Pows/bugholeexplode2.pow" laden, Objekt an der Position von *(p+4) anlegen (+0x58), Animation
// "bugholeexplode" (+0x5c), Callback 0x46f270, Flags, Felder 0x128..0x134 nach p+0x68. Rückgabe: Zeiger +0x58.
// FUNCTION: STTA 0x470160
__declspec(naked) int __cdecl bughole_explosion_create_470160(void*) {
    __asm {
        sub esp, 0x2c
        push esi
        push edi
        lea eax, [esp + 0x8]
        push 0x40000000
        push eax
        mov eax, 0x402450  // display_get
        call eax
        push eax
        push 0x5644fc
        mov eax, 0x545d20
        call eax
        mov esi, dword ptr [esp + 0x48]
        mov ecx, 0x8
        xor eax, eax
        lea edi, [esp + 0x24]
        rep stosd
        mov ecx, dword ptr [esi + 0x4]
        add esp, 0x10
        add ecx, 0x20
        mov edx, dword ptr [ecx]
        mov dword ptr [esp + 0x14], edx
        lea edx, [esp + 0x14]
        mov eax, dword ptr [ecx + 0x4]
        push edx
        mov dword ptr [esp + 0x1c], eax
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [esp + 0x20], ecx
        mov eax, 0x4f0080  // global_5b7f14_get
        call eax
        push eax
        mov eax, 0x544540
        call eax
        mov ecx, dword ptr [esp + 0x10]
        add esp, 0x8
        lea eax, [esp + 0x14]
        mov dword ptr [esp + 0x20], 0x0
        push 0x0
        push eax
        push 0x0
        push 0x0
        push ecx
        mov dword ptr [esp + 0x38], 0x0
        mov dword ptr [esp + 0x3c], 0x3f800000
        mov dword ptr [esp + 0x40], 0x0
        mov dword ptr [esp + 0x44], 0x3f800000
        mov eax, 0x4f0080  // global_5b7f14_get
        call eax
        push eax
        mov eax, 0x5400b0
        call eax
        mov dword ptr [esi + 0x58], eax
        mov edx, dword ptr ds:[0x56567c]
        push edx
        push eax
        mov eax, 0x5401a0
        call eax
        mov dword ptr [esi + 0x5c], eax
        mov ecx, dword ptr [esi + 0x5c]
        mov edx, dword ptr [esi + 0x58]
        lea eax, [esp + 0x2c]
        push eax
        push 0x46f270
        push ecx
        push 0x0
        push edx
        mov dword ptr [esp + 0x40], esi
        mov eax, 0x5421a0
        call eax
        mov eax, dword ptr [esi + 0x5c]
        mov ecx, dword ptr [esi + 0x58]
        push 0x0
        push 0x9
        push 0x0
        push 0x53f5d0
        push -0x1
        push eax
        push ecx
        mov eax, 0x5405b0  // spw_entries_set_fields_flags_5405b0
        call eax
        mov edx, dword ptr [esi + 0x5c]
        mov eax, dword ptr [esi + 0x58]
        add esp, 0x50
        push 0x0
        push edx
        push eax
        mov eax, 0x5402d0  // spw_field_set_float_scaled_5402d0
        call eax
        mov eax, dword ptr [esi + 0x58]
        add esp, 0xc
        mov ecx, dword ptr [eax + 0xc]
        or ecx, 0x8000000
        mov dword ptr [eax + 0xc], ecx
        mov eax, dword ptr [esi + 0x58]
        mov edi, dword ptr [eax + 0xc]
        or edi, 0x40
        mov dword ptr [eax + 0xc], edi
        mov eax, dword ptr [esi + 0x58]
        mov edi, 0x128
        mov edx, dword ptr [eax + 0xc]
        or dh, 0x2
        mov dword ptr [eax + 0xc], edx
        mov eax, dword ptr [esi + 0x58]
        mov ecx, dword ptr [eax + 0xc]
        or ecx, 0x2000000
        mov dword ptr [eax + 0xc], ecx
        mov dword ptr [esi + 0x64], 0x42c80000
    L4702a4:
        mov eax, 0x4f0080  // global_5b7f14_get
        call eax
        mov ecx, dword ptr [esi + 0x58]
        mov edx, dword ptr [eax + edi*1 + 0x10]
        mov dword ptr [ecx + edi*1], edx
        mov eax, dword ptr [esi + 0x58]
        mov ecx, dword ptr [eax + edi*1]
        mov dword ptr [edi + esi*1 - 0xc0], ecx
        add edi, 0x4
        cmp edi, 0x138
        jl L4702a4
        pop edi
        pop esi
        add esp, 0x2c
        ret
    }
}
RE_HOOK(0x470160, bughole_explosion_create_470160, "83 ec 2c 56 57 8d 44 24 08");

// Pow "mitarg{blue,green,red}damaged" je nach Typ (0x2a, 0x2b, sonst) laden, Objekt anlegen (+0x50), zwei Animationen
// aus 0x565a64 nach +0x54/+0x58, Callback 0x46f270, Flags, Felder 0x128..0x134 nach p+0x64. Rückgabe: Zeiger +0x50.
// FUNCTION: STTA 0x474480
__declspec(naked) int __cdecl mitarg_damaged_effect_create_474480(void*) {
    __asm {
        sub esp, 0x90
        push ebx
        mov ebx, dword ptr [esp + 0x98]
        push esi
        push edi
        mov eax, dword ptr [ebx + 0x4]
        mov eax, dword ptr [eax + 0x1c]
        sub eax, 0x2a
        jz L4744c7
        dec eax
        jz L4744b2
        mov ecx, 0x8
        mov esi, 0x565b30
        lea edi, [esp + 0x38]
        dec eax
        rep movsd
        movsb
        jmp L4744d9
    L4744b2:
        mov ecx, 0x8
        mov esi, 0x565b0c
        lea edi, [esp + 0x38]
        rep movsd
        movsw
        movsb
        jmp L4744d9
    L4744c7:
        mov ecx, 0x8
        mov esi, 0x565ae8
        lea edi, [esp + 0x38]
        rep movsd
        movsw
    L4744d9:
        lea ecx, [esp + 0xc]
        push 0x3f800000
        push ecx
        mov eax, 0x402450  // display_get
        call eax
        lea edx, [esp + 0x40]
        push eax
        push edx
        mov eax, 0x545d20
        call eax
        mov ecx, 0x8
        xor eax, eax
        lea edi, [esp + 0x28]
        add esp, 0x10
        rep stosd
        mov eax, dword ptr [ebx + 0x4]
        add eax, 0x20
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x18], ecx
        lea ecx, [esp + 0x18]
        mov edx, dword ptr [eax + 0x4]
        push ecx
        mov dword ptr [esp + 0x20], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x24], eax
        mov eax, 0x4f0080  // global_5b7f14_get
        call eax
        push eax
        mov eax, 0x544540
        call eax
        mov eax, dword ptr [esp + 0x14]
        add esp, 0x8
        lea edx, [esp + 0x18]
        lea esi, [ebx + 0x18]
        push 0x0
        push edx
        mov ecx, 0x8
        lea edi, [esp + 0x20]
        push 0x0
        push 0x0
        rep movsd
        push eax
        mov eax, 0x4f0080  // global_5b7f14_get
        call eax
        push eax
        mov eax, 0x5400b0
        call eax
        add esp, 0x18
        mov dword ptr [ebx + 0x50], eax
        mov esi, 0x565a64
        lea edi, [ebx + 0x54]
    L474567:
        mov ecx, dword ptr [esi]
        mov edx, dword ptr [ebx + 0x50]
        push ecx
        push edx
        mov eax, 0x5401a0
        call eax
        mov dword ptr [edi], eax
        add esi, 0x4
        add esp, 0x8
        add edi, 0x4
        cmp esi, 0x565a6c
        jl L474567
        mov ecx, dword ptr [ebx + 0x58]
        mov edx, dword ptr [ebx + 0x50]
        lea eax, [esp + 0x10]
        mov dword ptr [esp + 0x10], ebx
        push eax
        push 0x46f270
        push ecx
        push 0x0
        push edx
        mov eax, 0x5421a0
        call eax
        mov eax, dword ptr [ebx + 0x58]
        mov ecx, dword ptr [ebx + 0x50]
        push 0x3f800000
        push 0x9
        push 0x0
        push 0x53f5d0
        push -0x1
        push eax
        push ecx
        mov eax, 0x5405b0  // spw_entries_set_fields_flags_5405b0
        call eax
        mov edx, dword ptr [ebx + 0x58]
        mov eax, dword ptr [ebx + 0x50]
        push 0x0
        push edx
        push eax
        mov eax, 0x5402d0  // spw_field_set_float_scaled_5402d0
        call eax
        mov eax, dword ptr [ebx + 0x50]
        add esp, 0x3c
        mov edi, dword ptr [eax + 0xc]
        or edi, 0x8000000
        mov dword ptr [eax + 0xc], edi
        mov eax, dword ptr [ebx + 0x50]
        mov esi, dword ptr [eax + 0xc]
        or esi, 0x40
        mov dword ptr [eax + 0xc], esi
        mov eax, dword ptr [ebx + 0x50]
        mov esi, 0x128
        mov edx, dword ptr [eax + 0xc]
        or dh, 0x2
        mov dword ptr [eax + 0xc], edx
        mov eax, dword ptr [ebx + 0x50]
        mov ecx, dword ptr [eax + 0xc]
        or ecx, 0x2000000
        mov dword ptr [eax + 0xc], ecx
        mov dword ptr [ebx + 0x60], 0x42c80000
    L474614:
        mov eax, 0x4f0080  // global_5b7f14_get
        call eax
        mov ecx, dword ptr [ebx + 0x50]
        mov edx, dword ptr [eax + esi*1 + 0x10]
        mov dword ptr [esi + ecx*1], edx
        mov eax, dword ptr [ebx + 0x50]
        mov ecx, dword ptr [esi + eax*1]
        mov dword ptr [esi + ebx*1 - 0xc4], ecx
        add esi, 0x4
        cmp esi, 0x138
        jl L474614
        pop edi
        pop esi
        pop ebx
        add esp, 0x90
        ret
    }
}
RE_HOOK(0x474480, mitarg_damaged_effect_create_474480, "81 ec 90 00 00 00");

// Liste +0x8c abarbeiten: für jeden Eintrag Ziel per send_11a_49ad60, Position verschieben (0x488fd0, Meldung 0x13),
// sonst Eintrag löschen; am Ende Meldungen 0x62c und 0x62b für das letzte Ziel. x87 bitgleich.
// FUNCTION: STTA 0x474e70
__declspec(naked) int __cdecl list_8c_process_474e70(void*, void*) {
    __asm {
        sub esp, 0x28
        push ebx
        push ebp
        mov ebp, dword ptr [esp + 0x34]
        push esi
        mov dword ptr [esp + 0xc], 0x0
        lea eax, [ebp + 0x8c]
        push eax
        mov eax, 0x53c140  // list_first
        call eax
        mov ebx, eax
        add esp, 0x4
        test ebx, ebx
        jz L474fd2
        push edi
        mov edi, dword ptr [esp + 0x40]
    L474ea0:
        mov eax, dword ptr [ebx + 0x8]
        push eax
        mov eax, 0x49ad60  // send_11a_49ad60
        call eax
        mov esi, eax
        add esp, 0x4
        test esi, esi
        jz L474f7a
        mov eax, dword ptr [esi + 0xc8]
        test eax, eax
        jz L474f7a
        mov ecx, dword ptr [esi + 0xc4]
        test ecx, ecx
        jz L474f7a
        mov eax, dword ptr [ebp + 0xc]
        push 0x0
        fld dword ptr [eax + 0x10]
        fsub dword ptr [ecx + 0x1c]
        fld dword ptr [eax + 0x14]
        fsub dword ptr [ecx + 0x20]
        fstp dword ptr [esp + 0x28]
        fld dword ptr [eax + 0x18]
        fsub dword ptr [ecx + 0x24]
        lea ecx, [ebp + 0xa4]
        fstp dword ptr [esp + 0x2c]
        fadd dword ptr [edi + 0x10]
        fstp dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x28]
        fadd dword ptr [edi + 0x14]
        mov edx, dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0x1c]
        fld dword ptr [esp + 0x2c]
        fadd dword ptr [edi + 0x18]
        mov eax, dword ptr [esp + 0x1c]
        mov dword ptr [ecx], edx
        fstp dword ptr [esp + 0x20]
        mov edx, dword ptr [esp + 0x20]
        mov dword ptr [ecx + 0x4], eax
        lea eax, [esp + 0x30]
        mov dword ptr [ecx + 0x8], edx
        mov edx, dword ptr ds:[0x5d20fc]  // g_node_5d20fc
        lea ecx, [esp + 0x18]
        push eax
        push ecx
        push edi
        push edx
        mov eax, 0x4f0080  // global_5b7f14_get
        call eax
        push eax
        mov eax, 0x488fd0
        call eax
        mov ecx, dword ptr [esi + 0xc8]
        lea eax, [esp + 0x2c]
        push 0x0
        push eax
        push 0x13
        push ecx
        mov eax, 0x5381c0  // input_dispatch
        call eax
        mov eax, dword ptr [esp + 0x3c]
        lea edx, [esi + 0x20]
        add esp, 0x28
        mov dword ptr [esp + 0x10], esi
        mov dword ptr [edx], eax
        mov ecx, dword ptr [esp + 0x18]
        mov dword ptr [edx + 0x4], ecx
        mov eax, dword ptr [esp + 0x1c]
        mov dword ptr [edx + 0x8], eax
        jmp L474f83
    L474f7a:
        push ebx
        mov eax, 0x53c010  // list_delete
        call eax
        add esp, 0x4
    L474f83:
        lea eax, [ebp + 0x8c]
        push eax
        mov eax, 0x53c140  // list_first
        call eax
        mov ebx, eax
        add esp, 0x4
        test ebx, ebx
        jnz L474ea0
        mov esi, dword ptr [esp + 0x10]
        pop edi
        test esi, esi
        jz L474fd2
        push eax
        push eax
        push 0x62c
        mov eax, 0x4f0030  // global_5b7ecc_get
        call eax
        push eax
        mov eax, 0x5381c0  // input_dispatch
        call eax
        mov ecx, dword ptr [esi + 0x10]
        add esp, 0x10
        push ebx
        push ecx
        push 0x62b
        mov eax, 0x4f0030  // global_5b7ecc_get
        call eax
        push eax
        mov eax, 0x5381c0  // input_dispatch
        call eax
        add esp, 0x10
    L474fd2:
        pop esi
        pop ebp
        pop ebx
        add esp, 0x28
        ret
    }
}
RE_HOOK(0x474e70, list_8c_process_474e70, "83 ec 28 53 55 8b 6c 24 34");

// Effekt über *(p+4) anlegen (Höhe + 0x55c3b4), in die Liste +0x30 hängen, Flags setzen und 0x4587e0 mit fester
// Beschreibung aufrufen. Rückgabe 1, 0 ohne Listeneintrag.
// FUNCTION: STTA 0x479370
__declspec(naked) int __cdecl effect_spawn_479370(void*) {
    __asm {
        sub esp, 0x6c
        push ebx
        push esi
        push edi
        mov eax, 0x49ab00  // send_122_49ab00
        call eax
        mov ebx, dword ptr [esp + 0x7c]
        mov eax, dword ptr [ebx + 0x4]
        add eax, 0x30
        push eax
        mov eax, 0x53c140  // list_first
        call eax
        add esp, 0x4
        test eax, eax
        jz L47939d
        mov eax, dword ptr [eax + 0x8]
        test eax, eax
        jz L47939d
        or dword ptr [eax + 0xc], 0x40
    L47939d:
        mov ecx, 0x8
        xor eax, eax
        lea edi, [esp + 0xc]
        push 0x0
        rep stosd
        mov ecx, dword ptr [ebx + 0x4]
        add ecx, 0x20
        mov edx, dword ptr [ecx]
        mov dword ptr [esp + 0x10], edx
        lea edx, [esp + 0x10]
        mov eax, dword ptr [ecx + 0x4]
        push edx
        mov dword ptr [esp + 0x18], eax
        mov eax, dword ptr [ebx + 0x10]
        mov ecx, dword ptr [ecx + 0x8]
        push 0x0
        mov dword ptr [esp + 0x20], ecx
        push 0x0
        fld dword ptr [esp + 0x24]
        fadd dword ptr ds:[0x55c3b4]  // g_float_55c3b4
        push eax
        mov dword ptr [esp + 0x2c], 0x0
        mov dword ptr [esp + 0x30], 0x0
        mov dword ptr [esp + 0x34], 0x3f800000
        mov dword ptr [esp + 0x38], 0x0
        mov dword ptr [esp + 0x3c], 0x3f800000
        fstp dword ptr [esp + 0x28]
        mov eax, 0x4f0080  // global_5b7f14_get
        call eax
        push eax
        mov eax, 0x5400b0
        call eax
        mov esi, eax
        add esp, 0x18
        test esi, esi
        jnz L479424
        pop edi
        pop esi
        pop ebx
        add esp, 0x6c
        ret
    L479424:
        or dword ptr [esi + 0xc], 0x8000000
        mov eax, 0x49ab00  // send_122_49ab00
        call eax
        push eax
        mov eax, 0x497330  // list_take_first_14_497330
        call eax
        add esp, 0x4
        test eax, eax
        jnz L47944f
        push esi
        mov eax, 0x53f970
        call eax
        add esp, 0x4
        xor eax, eax
        pop edi
        pop esi
        pop ebx
        add esp, 0x6c
        ret
    L47944f:
        mov dword ptr [eax + 0x8], esi
        mov ecx, dword ptr [ebx + 0x4]
        add ecx, 0x30
        push eax
        push ecx
        mov eax, 0x53c0e0  // list_push_back
        call eax
        mov edi, dword ptr [esi + 0xc]
        push 0x8
        and edi, 0xffffffbf
        push 0x0
        push esi
        mov dword ptr [esi + 0xc], edi
        mov eax, 0x540350  // spw_field_flags_or_540350
        call eax
        mov eax, dword ptr [ebx + 0x4]
        mov dword ptr [esp + 0x5c], 0x7
        mov dword ptr [esp + 0x6c], 0x159
        mov dword ptr [esp + 0x64], 0x41400000
        lea edx, [eax + 0x20]
        mov dword ptr [esp + 0x68], 0x0
        mov dword ptr [esp + 0x60], 0x3f800000
        push 0x3
        mov ecx, dword ptr [edx]
        mov dword ptr [esp + 0x84], ecx
        mov ecx, dword ptr [edx + 0x4]
        mov dword ptr [esp + 0x88], ecx
        lea ecx, [esp + 0x44]
        mov edx, dword ptr [edx + 0x8]
        push ecx
        mov dword ptr [esp + 0x90], edx
        mov edx, dword ptr [ebx + 0x54]
        mov eax, dword ptr [eax + 0xcc]
        push edx
        mov dword ptr [esp + 0x4c], eax
        mov dword ptr [esp + 0x54], 0x41400000
        mov dword ptr [esp + 0x50], 0x3
        mov dword ptr [esp + 0x80], 0x40400000
        mov dword ptr [esp + 0x88], 0x41f00000
        mov dword ptr [esp + 0x7c], 0x40000000
        mov dword ptr [esp + 0x84], 0x1
        mov eax, 0x4587e0
        call eax
        add esp, 0x20
        mov eax, 0x1
        pop edi
        pop esi
        pop ebx
        add esp, 0x6c
        ret
    }
}
RE_HOOK(0x479370, effect_spawn_479370, "83 ec 6c 53 56 57");

// Rahmen und Text eines Feldes zeichnen (0x53a900, 0x53ad60, 0x5386a0), Breite aus string_sum_table_1c_5384b0,
// Alpha aus +0x27c. x87 bitgleich.
// FUNCTION: STTA 0x47a330
__declspec(naked) int __cdecl text_box_draw_47a330(void*, void*, int, int, int, int, int) {
    __asm {
        sub esp, 0x10
        push ebx
        push ebp
        mov ebp, dword ptr [esp + 0x20]
        push esi
        push edi
        mov eax, dword ptr [ebp + 0x50]
        mov ecx, dword ptr [eax + 0x74]
        mov edx, dword ptr [ecx + 0x8]
        mov dword ptr [esp + 0x14], edx
        mov eax, 0x402da0  // global_5b1910_get
        call eax
        mov edi, eax
        mov eax, dword ptr [esp + 0x2c]
        push eax
        push edi
        mov dword ptr [esp + 0x24], edi
        mov eax, 0x5384b0  // string_sum_table_1c_5384b0
        call eax
        mov esi, dword ptr [esp + 0x2c]
        mov dword ptr [esp + 0x30], eax
        fild dword ptr [esp + 0x30]
        add esp, 0x8
        fstp dword ptr [esp + 0x10]
        fild dword ptr [esi + 0x22c]
        fild dword ptr [edi]
        fsubr st(0), st(1)
        fmul dword ptr ds:[0x55c308]  // x7_const_55c308
        fstp dword ptr [esp + 0x18]
        fild dword ptr [esi + 0x1f4]
        fadd dword ptr [esp + 0x10]
        fiadd dword ptr [esi + 0x25c]
        fst dword ptr [esp + 0x28]
        fadd dword ptr [esp + 0x30]
        fld st(1)
        fadd dword ptr [esp + 0x34]
        fstp dword ptr [esp + 0x24]
        fld dword ptr [esp + 0x30]
        fcomp dword ptr ds:[0x55c324]  // g_volume_min
        fnstsw ax
        test ah, 0x1
        jz L47a3c0
        mov dword ptr [esp + 0x30], 0x0
    L47a3c0:
        fld dword ptr [esp + 0x34]
        fcomp dword ptr ds:[0x55c324]  // g_volume_min
        fnstsw ax
        test ah, 0x1
        jz L47a3d9
        mov dword ptr [esp + 0x34], 0x0
    L47a3d9:
        mov ecx, dword ptr [ebp + 0x50]
        fcomp dword ptr [ecx + 0x10]
        fnstsw ax
        test ah, 0x41
        jnz L47a3f1
        fld dword ptr [ecx + 0x10]
        fsub dword ptr [esp + 0x28]
        fstp dword ptr [esp + 0x30]
    L47a3f1:
        fld dword ptr [esp + 0x24]
        fcomp dword ptr [ecx + 0x14]
        fnstsw ax
        test ah, 0x41
        jnz L47a408
        fld dword ptr [ecx + 0x14]
        fsub st(0), st(1)
        fstp dword ptr [esp + 0x34]
    L47a408:
        fstp st(0)
        fld dword ptr [esi + 0x27c]
        fmul dword ptr ds:[0x55c314]  // g_volume_scale
        mov eax, 0x54dd50  // __ftol
        call eax
        mov edi, dword ptr [esp + 0x3c]
        mov byte ptr [esp + 0x24], al
        mov ebx, dword ptr [esp + 0x24]
        mov ecx, dword ptr [esp + 0x38]
        mov edx, dword ptr [esp + 0x34]
        mov eax, dword ptr [esp + 0x30]
        and ebx, 0xff
        and edi, 0xffffff
        shl ebx, 0x18
        or edi, ebx
        push edi
        push ecx
        push edx
        lea ecx, [esi + 0x1e0]
        push eax
        push ecx
        push ebp
        mov eax, 0x53a900
        call eax
        fild dword ptr [esi + 0x22c]
        add esp, 0x18
        mov edx, dword ptr [esp + 0x10]
        mov eax, dword ptr [esp + 0x38]
        push edi
        push ecx
        mov ecx, dword ptr [esp + 0x3c]
        fstp dword ptr [esp]
        fild dword ptr [esi + 0x1f4]
        push edx
        push eax
        push ecx
        push ecx
        fadd dword ptr [esp + 0x48]
        lea edx, [esi + 0x214]
        fstp dword ptr [esp]
        push edx
        push ebp
        mov eax, 0x53ad60
        call eax
        fld dword ptr [esp + 0x48]
        fadd dword ptr [esp + 0x50]
        mov eax, dword ptr [esp + 0x58]
        mov ecx, dword ptr [esp + 0x54]
        add esp, 0x20
        lea edx, [esi + 0x248]
        fisub dword ptr [esi + 0x25c]
        push edi
        push eax
        push ecx
        push ecx
        fstp dword ptr [esp]
        push edx
        push ebp
        mov eax, 0x53a900
        call eax
        mov eax, dword ptr [ebp + 0x50]
        mov ecx, dword ptr [esp + 0x2c]
        push eax
        call dword ptr [ecx + 0x40]
        fld dword ptr [esp + 0x34]
        fadd dword ptr [esp + 0x50]
        add esp, 0x1c
        mov edx, dword ptr [esp + 0x2c]
        mov eax, dword ptr [esp + 0x1c]
        push ebx
        push 0x3f800000
        push ecx
        fstp dword ptr [esp]
        fild dword ptr [esi + 0x1f4]
        push ecx
        fadd dword ptr [esp + 0x40]
        fstp dword ptr [esp]
        push edx
        push eax
        push ebp
        mov eax, 0x5386a0
        call eax
        add esp, 0x1c
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x10
        ret
    }
}
RE_HOOK(0x47a330, text_box_draw_47a330, "83 ec 10 53 55 8b 6c 24 20");

// Richtung von +0xf8 nach +0x114 normieren; Länge 0: Meldung über 0x48f060 ohne Wert, sonst Entfernung
// (vec3_distance_53c990, Objekt aus global_5b7e94_get) auf [0x55c340, 0x55c30c] begrenzen (+0x134) und mit Vektor
// +0x128 senden. x87 bitgleich.
// FUNCTION: STTA 0x47c8b0
__declspec(naked) int __cdecl dir_dist_clamp_send_47c8b0(void*, int, int, int) {
    __asm {
        sub esp, 0x10
        push ebx
        push edi
        mov edi, dword ptr [esp + 0x1c]
        lea eax, [esp + 0xc]
        push eax
        mov dword ptr [esp + 0x18], 0x0
        fld dword ptr [edi + 0x114]
        fsub dword ptr [edi + 0xf8]
        lea ebx, [edi + 0x114]
        fstp dword ptr [esp + 0x10]
        fld dword ptr [edi + 0x118]
        fsub dword ptr [edi + 0xfc]
        fstp dword ptr [esp + 0x14]
        mov eax, 0x53ca50  // vec3_normalize_53ca50
        call eax
        fst dword ptr [esp + 0xc]
        fcomp dword ptr ds:[0x55c324]  // g_volume_min
        add esp, 0x4
        fnstsw ax
        test ah, 0x40
        jz L47c932
        mov ecx, dword ptr [esp + 0x28]
        mov edx, dword ptr [esp + 0x24]
        push 0x1
        push ecx
        mov ecx, dword ptr [esp + 0x28]
        push edx
        lea eax, [esp + 0x18]
        push 0x0
        push eax
        push ebx
        push ecx
        mov eax, 0x4f0020  // global_5b7ec4_get
        call eax
        push eax
        mov eax, 0x48f060
        call eax
        add esp, 0x20
        pop edi
        pop ebx
        add esp, 0x10
        ret
    L47c932:
        push ebp
        push esi
        mov eax, 0x4f0000  // global_5b7e94_get
        call eax
        mov edx, dword ptr [eax + 0x54]
        push ebx
        mov esi, dword ptr [edx + 0x8]
        lea ebp, [esi + 0x4c]
        push ebp
        mov eax, 0x53c990  // vec3_distance_53c990
        call eax
        fstp dword ptr [esp + 0x2c]
        fld dword ptr [esi + 0x10]
        fcomp dword ptr [esp + 0x2c]
        add esp, 0x8
        fnstsw ax
        test ah, 0x1
        jnz L47c965
        fld dword ptr [esi + 0x10]
        fstp dword ptr [esp + 0x24]
    L47c965:
        fld dword ptr [esi + 0xc]
        fcomp dword ptr [esp + 0x24]
        fnstsw ax
        test ah, 0x41
        jz L47c97a
        fld dword ptr [esi + 0xc]
        fstp dword ptr [esp + 0x24]
    L47c97a:
        lea eax, [edi + 0xf8]
        push eax
        push ebp
        mov eax, 0x53c990  // vec3_distance_53c990
        call eax
        fstp st(0)
        fld dword ptr [esp + 0x2c]
        fmul dword ptr ds:[0x55c308]  // x7_const_55c308
        add esp, 0x8
        fdivr dword ptr [esi + 0x10]
        pop esi
        pop ebp
        fmul dword ptr [esp + 0x8]
        fadd st(0), st(0)
        fcom dword ptr ds:[0x55c30c]  // g_volume_max
        fnstsw ax
        test ah, 0x41
        jz L47c9b8
        fstp st(0)
        fld dword ptr ds:[0x55c30c]  // g_volume_max
        jmp L47c9cd
    L47c9b8:
        fcom dword ptr ds:[0x55c340]  // g_float_55c340
        fnstsw ax
        test ah, 0x1
        jnz L47c9cd
        fstp st(0)
        fld dword ptr ds:[0x55c340]  // g_float_55c340
    L47c9cd:
        mov edx, dword ptr [esp + 0xc]
        lea eax, [edi + 0x128]
        mov ecx, eax
        push 0x1
        fstp dword ptr [edi + 0x134]
        mov dword ptr [ecx], edx
        mov edx, dword ptr [esp + 0x14]
        mov dword ptr [ecx + 0x4], edx
        mov edx, dword ptr [esp + 0x18]
        mov dword ptr [ecx + 0x8], edx
        mov edx, dword ptr [esp + 0x2c]
        push edx
        mov edx, dword ptr [esp + 0x2c]
        lea ecx, [edi + 0x134]
        push edx
        push ecx
        push eax
        mov eax, dword ptr [esp + 0x34]
        push ebx
        push eax
        mov eax, 0x4f0020  // global_5b7ec4_get
        call eax
        push eax
        mov eax, 0x48f060
        call eax
        add esp, 0x20
        pop edi
        pop ebx
        add esp, 0x10
        ret
    }
}
RE_HOOK(0x47c8b0, dir_dist_clamp_send_47c8b0, "83 ec 10 53 57 8b 7c 24 1c");

// Eingabe je Bild: 0x47dfe0, 0x47f430/0x47dce0, Flag 0x80 in +0x5c, Zustandswahl 0x47e910/0x47e0f0, Bildrand-Prüfung
// (Meldung 0x62a), danach send_626_by_sign_47ece0. x87 bitgleich.
// FUNCTION: STTA 0x47ed40
__declspec(naked) int __cdecl input_update_47ed40(void*, void*) {
    __asm {
        sub esp, 0x10
        push esi
        push edi
        mov edi, dword ptr [esp + 0x20]
        mov esi, dword ptr [esp + 0x1c]
        push edi
        push esi
        mov eax, dword ptr [edi + 0x28c]
        mov ecx, dword ptr [edi + 0x290]
        mov dword ptr [esp + 0x10], eax
        xor eax, eax
        mov dword ptr [esp + 0x14], eax
        fild qword ptr [esp + 0x10]
        mov dword ptr [esp + 0x10], ecx
        mov dword ptr [esp + 0x14], eax
        fstp dword ptr [esp + 0x18]
        fild qword ptr [esp + 0x10]
        fstp dword ptr [esp + 0x1c]
        mov eax, 0x47dfe0
        call eax
        add esp, 0x8
        test eax, eax
        jnz L47eec6
        push edi
        push esi
        mov eax, 0x47f430
        call eax
        add esp, 0x8
        cmp eax, 0x1
        jz L47edaa
        lea edx, [esp + 0x10]
        push edx
        push esi
        mov eax, 0x47dce0
        call eax
        add esp, 0x8
    L47edaa:
        test byte ptr [esi + 0x5c], 0x80
        jz L47edc2
        mov dword ptr ds:[0x568f20], 0xffffffff
        mov eax, dword ptr [esi + 0x5c]
        and al, 0x7f
        mov dword ptr [esi + 0x5c], eax
    L47edc2:
        push 0x568f20
        push edi
        push esi
        mov eax, 0x47e910
        call eax
        push 0x568f20
        push edi
        push esi
        mov dword ptr [esi + 0x13c], 0x1
        mov eax, 0x47e0f0  // state_select_47e0f0
        call eax
        add esp, 0x18
        test eax, eax
        jnz L47ee1f
        lea eax, [esp + 0x1c]
        push 0x1
        push eax
        push 0x132
        mov eax, 0x4f0020  // global_5b7ec4_get
        call eax
        push eax
        mov eax, 0x5381c0  // input_dispatch
        call eax
        add esp, 0x10
        test eax, eax
        push 0x568f20
        push edi
        push esi
        jle L47ee17
        mov eax, 0x47e220
        call eax
        jmp L47ee1c
    L47ee17:
        mov eax, 0x47e8a0  // mode_set_47e8a0
        call eax
    L47ee1c:
        add esp, 0xc
    L47ee1f:
        push 0x568f20
        push edi
        push esi
        mov eax, 0x47ec40  // input_flags_dispatch_47ec40
        call eax
        mov al, byte ptr [esi]
        add esp, 0xc
        test al, 0x1
        jz L47eebc
        test byte ptr [edi + 0x27c], 0x3
        jnz L47eebc
        fild dword ptr [esi + 0x4c]
        fst dword ptr [esp + 0x20]
        fcomp dword ptr ds:[0x55c324]  // g_volume_min
        fnstsw ax
        test ah, 0x41
        jnz L47ee9b
        mov eax, 0x402450  // display_get
        call eax
        fld dword ptr [eax + 0x14]
        fsub dword ptr ds:[0x55c30c]  // g_volume_max
        fcomp dword ptr [esp + 0x20]
        fnstsw ax
        test ah, 0x41
        jnz L47ee9b
        fild dword ptr [esi + 0x48]
        fst dword ptr [esp + 0x20]
        fcomp dword ptr ds:[0x55c324]  // g_volume_min
        fnstsw ax
        test ah, 0x41
        jnz L47ee9b
        mov eax, 0x402450  // display_get
        call eax
        fld dword ptr [eax + 0x10]
        fsub dword ptr ds:[0x55c30c]  // g_volume_max
        fcomp dword ptr [esp + 0x20]
        fnstsw ax
        test ah, 0x41
        jz L47eebc
    L47ee9b:
        lea ecx, [edi + 0x298]
        lea edx, [edi + 0x294]
        push ecx
        push edx
        push 0x62a
        mov eax, 0x4f0030  // global_5b7ecc_get
        call eax
        push eax
        mov eax, 0x5381c0  // input_dispatch
        call eax
        add esp, 0x10
    L47eebc:
        push edi
        push esi
        mov eax, 0x47ece0  // send_626_by_sign_47ece0
        call eax
        add esp, 0x8
    L47eec6:
        pop edi
        pop esi
        add esp, 0x10
        ret
    }
}
RE_HOOK(0x47ed40, input_update_47ed40, "83 ec 10 56 57 8b 7c 24 20");

// Auswahlrahmen zeichnen, wenn +0x28 gesetzt und die Fläche größer als 0x55c568 ist: Ecken per screen_ray_dir_481330,
// vier Eckpunkte (Farbe 0x19960000), Fläche und vier Linien über die Grafik-Schnittstelle. x87 bitgleich.
// FUNCTION: STTA 0x47f250
__declspec(naked) int __cdecl drag_rect_draw_47f250(void*) {
    __asm {
        mov eax, dword ptr [esp + 0x4]
        sub esp, 0x100
        mov ecx, dword ptr [eax + 0x28]
        test ecx, ecx
        jz L47f41f
        lea ecx, [esp]
        lea edx, [esp + 0x14]
        push ecx
        push edx
        push eax
        mov eax, 0x47f1a0  // fields_select_47f1a0
        call eax
        fld dword ptr [esp + 0x10]
        fsub dword ptr [esp + 0x24]
        fld dword ptr [esp + 0xc]
        fsub dword ptr [esp + 0x20]
        add esp, 0xc
        fmulp st(1), st(0)
        fstp dword ptr [esp + 0x1c]
        fld dword ptr [esp]
        fcomp dword ptr ds:[0x55c324]  // g_volume_min
        fnstsw ax
        test ah, 0x41
        jz L47f2b4
        fld dword ptr [esp + 0x4]
        fcomp dword ptr ds:[0x55c324]  // g_volume_min
        fnstsw ax
        test ah, 0x41
        jnz L47f41f
    L47f2b4:
        mov eax, 0x402450  // display_get
        call eax
        test eax, eax
        jz L47f41f
        mov eax, 0x402450  // display_get
        call eax
        mov ecx, dword ptr [eax + 0x74]
        test ecx, ecx
        jz L47f41f
        mov eax, 0x402450  // display_get
        call eax
        mov eax, dword ptr [eax + 0x74]
        mov ecx, dword ptr [eax + 0x8]
        test ecx, ecx
        jz L47f41f
        fld dword ptr [esp + 0x1c]
        fcomp dword ptr ds:[0x55c568]  // g_scale_55c568
        fnstsw ax
        test ah, 0x41
        jnz L47f41f
        push esi
        push edi
        mov eax, 0x402450  // display_get
        call eax
        mov ecx, dword ptr [eax + 0x74]
        lea edx, [esp + 0xa8]
        push edx
        mov edi, dword ptr [ecx + 0x8]
        call dword ptr [edi + 0x78]
        mov eax, 0x4f0000  // global_5b7e94_get
        call eax
        push eax
        mov eax, 0x535150
        call eax
        mov ecx, dword ptr [esp + 0x28]
        mov edx, dword ptr [esp + 0x24]
        lea eax, [esp + 0x18]
        push eax
        push ecx
        push edx
        mov eax, 0x481330  // screen_ray_dir_481330
        call eax
        mov ecx, dword ptr [esp + 0x20]
        mov edx, dword ptr [esp + 0x1c]
        lea eax, [esp + 0x40]
        push eax
        push ecx
        push edx
        mov eax, 0x481330  // screen_ray_dir_481330
        call eax
        mov eax, dword ptr [esp + 0x30]
        mov ecx, dword ptr [esp + 0x50]
        mov edx, dword ptr [esp + 0x38]
        mov dword ptr [esp + 0x60], eax
        mov eax, dword ptr [esp + 0x4c]
        mov dword ptr [esp + 0x64], ecx
        mov dword ptr [esp + 0x7c], eax
        mov dword ptr [esp + 0x80], ecx
        mov ecx, dword ptr [esp + 0x34]
        mov dword ptr [esp + 0x98], eax
        mov eax, dword ptr [esp + 0x30]
        mov dword ptr [esp + 0x68], edx
        mov dword ptr [esp + 0x84], edx
        mov dword ptr [esp + 0x9c], ecx
        mov dword ptr [esp + 0xa0], edx
        mov dword ptr [esp + 0xb4], eax
        mov dword ptr [esp + 0xb8], ecx
        mov dword ptr [esp + 0xbc], edx
        add esp, 0x20
        lea eax, [esp + 0x3d]
        mov ecx, 0x4
        mov dl, 0x19
    L47f3b2:
        mov byte ptr [eax - 0x1], 0x0
        mov byte ptr [eax], 0x0
        mov byte ptr [eax + 0x1], 0x96
        mov byte ptr [eax + 0x2], dl
        add eax, 0x1c
        dec ecx
        jnz L47f3b2
        push 0x0
        push 0x0
        push 0x0
        push 0x1
        lea eax, [esp + 0x48]
        push 0x4
        push eax
        mov dword ptr [esp + 0x40], 0xffff0000
        mov eax, 0x402450  // display_get
        call eax
        push eax
        call dword ptr [edi + 0xd4]
        add esp, 0x1c
        xor esi, esi
        mov eax, 0x54
    L47f3f3:
        lea ecx, [esp + 0x28]
        push 0x0
        lea edx, [esp + eax*1 + 0x44]
        push ecx
        lea eax, [esp + esi*1 + 0x48]
        push edx
        push eax
        mov eax, 0x402450  // display_get
        call eax
        push eax
        call dword ptr [edi + 0xe8]
        mov eax, esi
        add esi, 0x1c
        add esp, 0x14
        cmp esi, 0x70
        jl L47f3f3
        pop edi
        pop esi
    L47f41f:
        add esp, 0x100
        ret
    }
}
RE_HOOK(0x47f250, drag_rect_draw_47f250, "8b 44 24 04 81 ec 00 01 00 00");

// Strahl unter dem Zeiger arg2 bilden (vec3_from_scale_481300, matrix_transform_vec3_53c7d0), Treffer per 0x54a280
// und 0x549420 (Reichweite 1000), *arg4 = Ergebnis. Rückgabe 1 bei Treffer, sonst Ergebnis von 0x54a280. x87 bitgleich.
// FUNCTION: STTA 0x47fc30
__declspec(naked) int __cdecl pick_under_cursor_47fc30(int, float*, int*, int*) {
    __asm {
        sub esp, 0x8c
        push ebx
        push ebp
        push esi
        push edi
        mov eax, 0x4f0000  // global_5b7e94_get
        call eax
        push eax
        mov eax, 0x535150
        call eax
        mov eax, 0x402450  // display_get
        call eax
        mov eax, dword ptr [eax + 0x74]
        lea ecx, [esp + 0x40]
        push ecx
        mov eax, dword ptr [eax + 0x8]
        call dword ptr [eax + 0x78]
        mov eax, 0x402450  // display_get
        call eax
        mov esi, dword ptr [esp + 0xa8]
        fld dword ptr [eax + 0x18]
        fmul dword ptr [esi]
        fadd st(0), st(0)
        fsub dword ptr ds:[0x55c30c]  // g_volume_max
        fstp dword ptr [esp + 0x1c]
        mov eax, 0x402450  // display_get
        call eax
        fld dword ptr [eax + 0x1c]
        fmul dword ptr [esi + 0x4]
        mov ecx, dword ptr [esp + 0x1c]
        lea edx, [esp + 0x38]
        push edx
        lea edx, [esp + 0x48]
        fadd st(0), st(0)
        fsub dword ptr ds:[0x55c30c]  // g_volume_max
        fstp dword ptr [esp + 0x1c]
        mov eax, dword ptr [esp + 0x1c]
        push eax
        push ecx
        push edx
        mov eax, 0x481300  // vec3_from_scale_481300
        call eax
        lea eax, [esp + 0x48]
        push eax
        mov eax, 0x53ca50  // vec3_normalize_53ca50
        call eax
        mov eax, dword ptr [esp + 0x7c]
        fstp st(0)
        mov ecx, dword ptr [eax + 0x30]
        mov dword ptr [esp + 0x34], ecx
        mov edx, dword ptr [eax + 0x34]
        mov dword ptr [esp + 0x38], edx
        mov ecx, dword ptr [eax + 0x38]
        mov dword ptr [esp + 0x3c], ecx
        lea edx, [esp + 0x40]
        lea ecx, [esp + 0x4c]
        push edx
        push ecx
        push eax
        mov eax, 0x53c7d0  // matrix_transform_vec3_53c7d0
        call eax
        mov esi, dword ptr [esp + 0xd4]
        push 0x80
        mov dword ptr [esi], 0x49742400
        mov eax, 0x54a4a0  // global_5ad720_exchange
        call eax
        mov ebx, dword ptr [esp + 0xd0]
        add esp, 0x2c
        mov edi, eax
        lea edx, [esp + 0x24]
        push esi
        push ebx
        push 0x447a0000
        lea eax, [esp + 0x24]
        push edx
        push eax
        mov eax, 0x4f0080  // global_5b7f14_get
        call eax
        push eax
        mov eax, 0x54a280
        call eax
        add esp, 0x18
        lea ecx, [esp + 0x24]
        lea edx, [esp + 0x18]
        mov ebp, eax
        push esi
        push ebx
        push 0x447a0000
        push ecx
        push edx
        mov eax, 0x4f0080  // global_5b7f14_get
        call eax
        push eax
        mov eax, 0x549420
        call eax
        mov esi, dword ptr [esp + 0xc0]
        push edi
        mov dword ptr [esi], eax
        mov eax, 0x54a4a0  // global_5ad720_exchange
        call eax
        mov eax, dword ptr [esi]
        add esp, 0x1c
        test eax, eax
        mov eax, 0x1
        jnz L47fd59
        mov eax, ebp
    L47fd59:
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x8c
        ret
    }
}
RE_HOOK(0x47fc30, pick_under_cursor_47fc30, "81 ec 8c 00 00 00");

// ---- Paket w16_3 (0x47xxxx): Teleporter, Vierecke an Kindknoten, Zielverfolgung, Ausrichtung, Eingabezustand

namespace {
auto* const bt_log = re::orig<int __cdecl(const char*, ...)>(0x531e00);
auto* const file_load_dispatch_wrapper_545d20 = re::orig<int __cdecl(const char*, void*, int*, float)>(0x545d20);
auto* const dynamic_object_create_5400b0 = re::orig<void* __cdecl(int, int, int, int, const void*, int)>(0x5400b0);
auto* const send_122_49ab00 = re::orig<void* __cdecl()>(0x49ab00);
auto* const list_take_first_14_497330 = re::orig<void* __cdecl(void*)>(0x497330);
auto* const spw_find_trace_by_name_5401a0 = re::orig<int __cdecl(void*, const char*)>(0x5401a0);
auto* const event_insert_type_field_5421a0 = re::orig<int __cdecl(void*, int, int, uint32_t, void*)>(0x5421a0);
auto* const crt_sscanf_54d6d9 = re::orig<int __cdecl(const char*, const char*, ...)>(0x54d6d9);
auto* const stack_top_53c8f0 = re::orig<void* __cdecl(void*)>(0x53c8f0);
auto* const matrix_transform_vec3_53c7d0 = re::orig<void __cdecl(const float*, const float*, float*)>(0x53c7d0);
auto* const crt_rand_54e0bf = re::orig<int __cdecl()>(0x54e0bf);
auto* const spw_find_named_child_then_541430_541a60 =
    re::orig<int __cdecl(int handle, const char* name, void* out, int* scratch)>(0x541a60);
auto* const table_5bb148_int = re::orig<int __cdecl(int)>(0x4febf0);
auto* const list_d0_add_entry_538f00 =
    re::orig<void* __cdecl(int, int, const int*, int, int, int, const int*, uint32_t)>(0x538f00);
auto* const fpu_atan2 = re::orig<double __cdecl(float, float)>(0x53c590);
auto* const fpu_sin = re::orig<double __cdecl(float)>(0x53c9e0);
auto* const fpu_cos = re::orig<double __cdecl(float)>(0x53c9d0);
auto* const quat_mul_53cef0 = re::orig<void __cdecl(const float*, const float*, float*)>(0x53cef0);
auto* const sqrt_guarded_53c9f0 = re::orig<double __cdecl(float)>(0x53c9f0);
auto* const frame_rate_avg = re::orig<double __cdecl()>(0x533f20);  // Rückgabe in ST0
auto* const spw_set_slot_speed = re::orig<int __cdecl(void*, uint32_t, float)>(0x540300);
auto* const alt_down_5338d0 = re::orig<int __cdecl(void*)>(0x5338d0);
auto* const global_5b7f08_thunk_4a71c0 = re::orig<int __cdecl()>(0x4a71c0);
auto* const obj_5b7f08_field30 = re::orig<int __cdecl()>(0x4a7250);

const float& g_float_one = re::global<const float>(0x55c30c);
const float& g_float_55c338 = re::global<const float>(0x55c338);
const float& g_float_55c340 = re::global<const float>(0x55c340);
const float& const_55c34c = re::global<const float>(0x55c34c);
const float& g_float_55c360 = re::global<const float>(0x55c360);
const float& g_const_55c32c = re::global<const float>(0x55c32c);
const float& g_const_55c388 = re::global<const float>(0x55c388);
const float& g_float_55c3f4 = re::global<const float>(0x55c3f4);
const float& g_float_55c460 = re::global<const float>(0x55c460);
const float& g_float_55c4a8 = re::global<const float>(0x55c4a8);
const float& g_float_55c4e0 = re::global<const float>(0x55c4e0);
const float& const_55c55c = re::global<const float>(0x55c55c);
const float& g_float_55c754 = re::global<const float>(0x55c754);

int fbits_w16(float f) {
    int i;
    std::memcpy(&i, &f, sizeof i);
    return i;
}
float float_from_bits_w16(uint32_t v) {
    float f;
    std::memcpy(&f, &v, sizeof f);
    return f;
}
float u32_to_float_w16(uint32_t v) {
    return static_cast<float>(static_cast<double>(v));
}

// Effekt 8 am Punkt slot (z + 1) mit Größe aus rand % 20 (0x55c460), Werte t * 0x55c3f4 + add4 und t * 0x55c4a8 + add5
// (0x538f00). Gemeinsamer Teil von 0x477150 und 0x4774b0.
void spark_effect_w16(void* slot, float add4, float add5) {
    const int rnd = crt_rand_54e0bf() % 20;
    uint32_t src[7] = {at<uint32_t>(slot, 0), at<uint32_t>(slot, 4), 0, 0, 0, 0, 0x3f800000};
    const float t = static_cast<float>(static_cast<double>(rnd) * static_cast<double>(g_float_55c460));
    const float z = static_cast<float>(static_cast<double>(at<float>(slot, 8)) + static_cast<double>(g_float_one));
    std::memcpy(&src[2], &z, sizeof z);
    const float a5 =
        static_cast<float>(static_cast<double>(t) * static_cast<double>(g_float_55c4a8) + static_cast<double>(add5));
    const float a4 =
        static_cast<float>(static_cast<double>(t) * static_cast<double>(g_float_55c3f4) + static_cast<double>(add4));
    const int tbl = table_5bb148_int(8);
    const int g = global_5b7f14_get();
    list_d0_add_entry_538f00(g, tbl, reinterpret_cast<const int*>(src), fbits_w16(a4), fbits_w16(a5), 0x3f99999a,
                             nullptr, 0x180888);
}

// Gemeinsamer Ablauf von 0x477150 und 0x4774b0: Blickrichtung (0, 0, -1) durch Matrix 0x5d0760; ist o+0x16c gesetzt
// (wird gelöscht), je Kindknoten (Griff o+h, Name) Strecke o+0x174/+0x18c (Matrixzeile 3) nach o+0x180/+0x198
// (Zeile 0 bzw. negierte Zeile 1) setzen, Viereck 0x477820, bei rand % 3 == 0 Funken. Ist o+0x168 gesetzt:
// o+0x170 += frame_seconds_avg * 0x55c340 und beide Slots über 0x477ac0 zeichnen.
void child_quads_update_w16(void* obj, void* o, const int* hoff, const uint32_t* name, bool row1_neg, float add4,
                            float add5) {
    void* const dev = at<void*>(at<void*>(at<void*>(obj, 8), 0x10), 0x50);
    const int table = at<int>(at<void*>(dev, 0x74), 8);
    float v[3] = {0.0f, 0.0f, -1.0f};
    void* const m1 = stack_top_53c8f0(reinterpret_cast<void*>(0x5d0760));
    void* const m2 = stack_top_53c8f0(reinterpret_cast<void*>(0x5cee40));
    matrix_transform_vec3_53c7d0(static_cast<const float*>(m1), v, v);
    if (at<int>(o, 0x16c) != 0) {
        const bool spark = crt_rand_54e0bf() % 3 == 0;
        at<int>(o, 0x16c) = 0;
        for (int s = 0; s < 2; ++s) {
            float m[16] = {};
            int scratch[4] = {};
            if (spw_find_named_child_then_541430_541a60(at<int>(o, hoff[s]), str_at(name[s]), m, scratch) == 0)
                continue;
            uint8_t* const a = static_cast<uint8_t*>(o) + 0x174 + s * 0x18;
            float* const b = reinterpret_cast<float*>(a + 0xc);
            std::memcpy(a, &m[12], 12);
            if (row1_neg) {
                b[0] = -m[4];
                b[1] = -m[5];
                b[2] = -m[6];
            } else {
                std::memcpy(b, &m[0], 12);
            }
            draw_quad_vec_477820(reinterpret_cast<const float*>(a), b, v, table, reinterpret_cast<int>(dev), m2, o);
            if (spark) spark_effect_w16(a, add4, add5);
        }
    }
    if (at<int>(o, 0x168) != 0) {
        at<float>(o, 0x170) =
            static_cast<float>(static_cast<double>(frame_seconds_avg()) * static_cast<double>(g_float_55c340) +
                               static_cast<double>(at<float>(o, 0x170)));
        draw_quad_slot_477ac0(0, v, table, reinterpret_cast<int>(dev), m2, o);
        draw_quad_slot_477ac0(1, v, table, reinterpret_cast<int>(dev), m2, o);
    }
}
}  // namespace

// Teleporter einrichten (Meldungen "[TELEPORTER]"): Pad aus src+0x38 nach t+8, Effekt "teleportereffect.pow" laden und
// als Objekt t+0xbc anlegen (Spur "activate" nach t+0xc0, Rückruf 0x475730 mit Kontext t), Ziel t+0xc = Kind des Pads
// mit Typbyte 0 und Bit 0x2000000, dessen Name (+0x44) nach (*t)+0x100. Je Kind des Ziels, dessen Name (+0xb4)+0x1c
// nicht "TelePort Gate" ist (strcmpi != 0), Schalter-Eintrag (0x18 Byte ab t+0x10, Zähler t+0x88) mit Kind vom Typ 6,
// Rückruf 0x474870 über 0x48d950 und Wert per sscanf 0x563e9c (sonst -1). 0 bei Fehler, sonst 1.
// FUNCTION: STTA 0x475370
int __cdecl teleporter_init_475370(void** t, void* src) {
    t[2] = at<void*>(src, 0x38);
    if (t[2] == nullptr) {
        bt_log(str_at(0x565d54));
        return 0;
    }
    int* const slot = &at<int>(t, 0xb8);
    file_load_dispatch_wrapper_545d20(str_at(0x565d30), reinterpret_cast<void*>(display_get()), slot, 1.0f);
    void* const pd = at<void*>(t[2], 8);
    const uint32_t block[8] = {
        at<uint32_t>(pd, 0x5c), at<uint32_t>(pd, 0x60), at<uint32_t>(pd, 0x64), 0, 0, 0, 0x3f800000, 0x3f800000};
    const int g = global_5b7f14_get();
    at<void*>(t, 0xbc) = dynamic_object_create_5400b0(g, *slot, 0, 0, block, 0);
    if (at<void*>(t, 0xbc) == nullptr) bt_log(str_at(0x565cf0));
    void* const n = list_take_first_14_497330(send_122_49ab00());
    if (n != nullptr) {
        at<void*>(n, 8) = at<void*>(t, 0xbc);
        list_push_back(static_cast<uint8_t*>(t[0]) + 0x30, n);
    }
    at<uint32_t>(at<void*>(t, 0xbc), 0xc) |= 0x200;
    at<uint32_t>(at<void*>(t, 0xbc), 0xc) |= 0x40;
    const int trace =
        spw_find_trace_by_name_5401a0(at<void*>(t, 0xbc), *reinterpret_cast<const char* const*>(0x565b64));
    at<int>(t, 0xc0) = trace;
    void* ctx[2] = {t, nullptr};
    event_insert_type_field_5421a0(at<void*>(t, 0xbc), 0, trace, 0x475730, ctx);
    spw_entries_set_fields_flags_5405b0(at<void*>(t, 0xbc), at<int>(t, 0xc0), 0xffffffff, 0x53f5d0, 0, 9, 0);
    spw_field_set_float_scaled_5402d0(at<void*>(t, 0xbc), at<int>(t, 0xc0), 0.0f);
    for (uint32_t i = 0; i < at<uint32_t>(at<void*>(t[2], 8), 0x24); ++i) {
        void* const c = at<void**>(at<void*>(t[2], 8), 0x28)[i];
        const uint32_t f = at<uint32_t>(c, 0xc);
        if ((f & 0xff0000) == 0 && (f & 0x2000000) != 0) t[3] = c;
    }
    if (t[3] == nullptr) {
        bt_log(str_at(0x565c9c));
        return 0;
    }
    {
        const char* const name = static_cast<const char*>(t[3]) + 0x44;
        std::memcpy(static_cast<uint8_t*>(t[0]) + 0x100, name, std::strlen(name) + 1);
    }
    const uint32_t* kids = at<uint32_t*>(t[3], 0x28);
    if (kids == nullptr) {
        bt_log(str_at(0x565b84));
        return 0;
    }
    uint8_t* const base = reinterpret_cast<uint8_t*>(t);
    if (kids[0] != 0) {
        uint32_t i = 0;
        do {
            void* const e = reinterpret_cast<void*>(static_cast<uintptr_t>(kids[i + 1]));
            if (strcmpi_crt(at<const char*>(e, 0xb4) + 0x1c, str_at(0x565b74)) != 0) {
                at<void*>(e, 0xc8) = t[0];
                at<void*>(base + at<int>(t, 0x88) * 0x18, 0x10) = e;
                void* const rec = base + at<int>(t, 0x88) * 0x18 + 0x10;
                void* const sw = at<void*>(rec, 0);
                const uint32_t cnt = at<uint32_t>(sw, 0x24);
                if (cnt == 0) {
                    bt_log(str_at(0x565c04));
                    return 0;
                }
                void* const* arr = at<void**>(sw, 0x28);
                void* found = nullptr;
                for (uint32_t j = 0;;) {
                    if ((at<uint32_t>(arr[j], 0xc) & 0xff0000) == 0x60000) {
                        found = arr[j];
                        break;
                    }
                    if (++j >= cnt) {
                        bt_log(str_at(0x565c04));
                        return 0;
                    }
                }
                if (found == nullptr) {
                    bt_log(str_at(0x565c04));
                    return 0;
                }
                list_foreach_others_48d950(g_node_5d20fc, found, reinterpret_cast<void*>(0x474870),
                                           reinterpret_cast<int>(rec));
                uint8_t* const r = base + at<int>(t, 0x88) * 0x18;
                if (at<int>(r, 0x1c) == 0) {
                    bt_log(str_at(0x565c48));
                    return 0;
                }
                at<uint32_t>(r, 0x20) |= 1;
                int val = 0;
                const int sc = crt_sscanf_54d6d9(static_cast<const char*>(found) + 0x44, str_at(0x563e9c), &val);
                at<int>(base + at<int>(t, 0x88) * 0x18, 0x24) = sc == 1 ? val : -1;
                at<int>(t, 0x88) += 1;
            }
            ++i;
            kids = at<uint32_t*>(t[3], 0x28);
        } while (i < kids[0]);
    }
    if (at<int>(t, 0x88) == 0) bt_log(str_at(0x565bb4));
    return 1;
}
RE_HOOK(0x475370, teleporter_init_475370, "8b 44 24 08 83 ec 2c 8b 40 38");

// Kindknoten o+4 / 0x565e64 und 0x565e60, Strecke Zeile 3 nach Zeile 0, Funken mit 0x55c32c/0x55c320. Rückgabe im
// Original ohne Bedeutung (Statuswort aus 0x477ac0).
// FUNCTION: STTA 0x477150
void __cdecl child_quads_update_477150(void* obj, void* o) {
    static const int hoff[2] = {4, 4};
    static const uint32_t name[2] = {0x565e64, 0x565e60};
    child_quads_update_w16(obj, o, hoff, name, false, g_const_55c32c, g_float_55c320);
}
RE_HOOK(0x477150, child_quads_update_477150, "83 ec 74 8b 44 24 78 53 55 56");

// Wie 0x477150 mit Kindknoten o+0x1b8 / o+0x1bc (Name 0x561128), Strecke Zeile 3 nach negierter Zeile 1, Funken mit
// 0x55c308/0x55c388.
// FUNCTION: STTA 0x4774b0
void __cdecl child_quads_update_4774b0(void* obj, void* o) {
    static const int hoff[2] = {0x1b8, 0x1bc};
    static const uint32_t name[2] = {0x561128, 0x561128};
    child_quads_update_w16(obj, o, hoff, name, true, x7_const_55c308, g_const_55c388);
}
RE_HOOK(0x4774b0, child_quads_update_4774b0, "83 ec 74 8b 44 24 78 53 55 56");

// Ziel verfolgen: Geschwindigkeit der Spuren p+0x1b8/+0x1bc auf 0, Ziel über das Raster (0x4a6e40, Rückruf 0x478310)
// suchen; mit Ziel: Richtung zum Zielpunkt (Meldung 0x24d) vom Mittelpunkt der Kindknoten 0x565dcc (sonst p[1]+0x18),
// Neigung per asin (0x54e390) minus p+0x1c0, Drehung per atan2 gegen die gedrehte Vorwärtsachse, beides auf
// frame_seconds_avg * 0.5 begrenzt, Meldung 0x1c22; liegt die Drehung zwischen 0x55c750 und 0x55c74c, stattdessen 0 und
// Meldung 0x1c23 (bei 1 Spurgeschwindigkeit 1.0). x87 bitgleich (Befehlsfolge des Originals).
// FUNCTION: STTA 0x477f50
__declspec(naked) int __cdecl aim_track_target_477f50(void* p) {
    __asm {
        sub esp, 0xac
        push esi
        mov esi, dword ptr [esp + 0xb4]
        push edi
        push 0x0
        mov eax, dword ptr [esi + 0x1b8]
        push 0x0
        push eax
        mov eax, 0x540300  // spw_set_slot_speed
        call eax
        mov ecx, dword ptr [esi + 0x1bc]
        push 0x0
        push 0x0
        push ecx
        mov eax, 0x540300  // spw_set_slot_speed
        call eax
        mov edx, dword ptr [esi + 0xc]
        add esp, 0x18
        push 0x0
        push edx
        push 0x123
        mov eax, 0x4f0020  // global_5b7ec4_get
        call eax
        push eax
        mov eax, 0x5381c0  // input_dispatch
        call eax
        mov eax, dword ptr [eax + 0x18]
        mov dword ptr [esp + 0x6c], 0x5bb1a2bc
        mov dword ptr [esp + 0x68], eax
        mov eax, dword ptr [esi + 0x4]
        add eax, 0x18
        mov dword ptr [esp + 0x70], 0x0
        mov ecx, eax
        add esp, 0x10
        mov edx, dword ptr [ecx]
        push 0x80
        mov dword ptr [esp + 0x68], edx
        push 0x400000
        mov edx, dword ptr [ecx + 0x4]
        mov dword ptr [esp + 0x70], edx
        mov edx, dword ptr [esi]
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [esp + 0x78], esi
        mov dword ptr [esp + 0x74], ecx
        mov ecx, dword ptr [edx + 0x88]
        push ecx
        push eax
        push 0x0
        mov eax, 0x4f0370  // global_5b7ff4_get
        call eax
        lea edx, [esp + 0x6c]
        push eax
        push edx
        push 0x478310
        mov eax, 0x4a6e40  // grid_visit_cells_4a6e40
        call eax
        mov edi, dword ptr [esp + 0x80]
        add esp, 0x20
        test edi, edi
        jz L_4782f8
        mov eax, dword ptr [esi + 0x4]
        test eax, eax
        jz L_4782f8
        mov ecx, dword ptr [esi + 0x1b8]
        test ecx, ecx
        jz L_4782f8
        mov ecx, dword ptr [esi + 0x1bc]
        test ecx, ecx
        jz L_4782f8
        lea ecx, [esp + 0x40]
        lea edx, [esp + 0x4c]
        push ecx
        add eax, 0x24
        push edx
        push eax
        mov dword ptr [esp + 0x58], 0x0
        mov dword ptr [esp + 0x5c], 0xbf800000
        mov dword ptr [esp + 0x60], 0x0
        mov eax, 0x53d050  // quat_rotate_vec3_53d050
        call eax
        mov ecx, dword ptr [edi + 0xcc]
        lea eax, [esp + 0x40]
        push 0x0
        push eax
        push 0x24d
        push ecx
        mov eax, 0x5381c0  // input_dispatch
        call eax
        mov ecx, dword ptr [esi + 0x1b8]
        lea edx, [esp + 0x4c]
        lea eax, [esp + 0x90]
        push edx
        push eax
        push 0x565dcc
        push ecx
        mov eax, 0x541a60  // spw_find_named_child_then_541430_541a60
        call eax
        add esp, 0x2c
        test eax, eax
        jz L_478132
        mov edx, dword ptr [esp + 0xa4]
        mov eax, dword ptr [esp + 0xa8]
        mov ecx, dword ptr [esp + 0xac]
        mov dword ptr [esp + 0xc], edx
        mov dword ptr [esp + 0x10], eax
        lea edx, [esp + 0x30]
        lea eax, [esp + 0x74]
        mov dword ptr [esp + 0x14], ecx
        mov ecx, dword ptr [esi + 0x1bc]
        push edx
        push eax
        push 0x565dcc
        push ecx
        mov eax, 0x541a60  // spw_find_named_child_then_541430_541a60
        call eax
        add esp, 0x10
        test eax, eax
        jz L_478132
        fld dword ptr [esp + 0xc]
        fadd dword ptr [esp + 0xa4]
        fld dword ptr [esp + 0x10]
        fadd dword ptr [esp + 0xa8]
        fstp dword ptr [esp + 0x10]
        fld dword ptr [esp + 0x14]
        fadd dword ptr [esp + 0xac]
        fstp dword ptr [esp + 0x14]
        fmul dword ptr ds:[0x55c308]  // x7_const_55c308
        fstp dword ptr [esp + 0xc]
        fld dword ptr [esp + 0x10]
        fmul dword ptr ds:[0x55c308]
        fld dword ptr [esp + 0x14]
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [esp + 0x14]
        jmp L_478150
    L_478132:
        mov edx, dword ptr [esi + 0x4]
        add edx, 0x18
        mov eax, dword ptr [edx]
        mov dword ptr [esp + 0xc], eax
        mov ecx, dword ptr [edx + 0x4]
        mov dword ptr [esp + 0x10], ecx
        mov edx, dword ptr [edx + 0x8]
        fld dword ptr [esp + 0x10]
        mov dword ptr [esp + 0x14], edx
    L_478150:
        fld dword ptr [esp + 0x34]
        fsub dword ptr [esp + 0xc]
        lea eax, [esp + 0x24]
        push eax
        fstp dword ptr [esp + 0x28]
        fld dword ptr [esp + 0x3c]
        fsub st(0), st(1)
        fstp dword ptr [esp + 0x2c]
        fstp st(0)
        fld dword ptr [esp + 0x40]
        fsub dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0x30]
        mov eax, 0x53ca50  // vec3_normalize_53ca50
        call eax
        fst dword ptr [esp + 0xc]
        fcomp dword ptr ds:[0x55c324]  // g_volume_min
        add esp, 0x4
        fnstsw ax
        test ah, 0x40
        jnz L_4782f8
        fld dword ptr [esp + 0x3c]
        fsub dword ptr [esp + 0x14]
        fdiv dword ptr [esp + 0x8]
        mov eax, 0x54e390  // crt_asin_54e390 (Argument in ST0)
        call eax
        fchs
        fsub dword ptr [esi + 0x1c0]
        fstp dword ptr [esp + 0x8]
        mov eax, 0x533f10  // frame_seconds_avg
        call eax
        fmul dword ptr ds:[0x55c308]
        fld dword ptr [esp + 0x8]
        fcomp st(1)
        fnstsw ax
        test ah, 0x41
        jnz L_4781d1
        fstp dword ptr [esp + 0x20]
        jmp L_4781f0
    L_4781d1:
        fchs
        fld dword ptr [esp + 0x8]
        fcomp st(1)
        fnstsw ax
        test ah, 0x1
        jz L_4781e6
        fstp dword ptr [esp + 0x20]
        jmp L_4781f0
    L_4781e6:
        fstp st(0)
        mov dword ptr [esp + 0x20], 0x0
    L_4781f0:
        fld dword ptr [esp + 0x44]
        fmul dword ptr [esp + 0x24]
        fld dword ptr [esp + 0x40]
        fmul dword ptr [esp + 0x28]
        fsubp st(1), st(0)
        fchs
        fld dword ptr [esp + 0x44]
        fmul dword ptr [esp + 0x28]
        fld dword ptr [esp + 0x40]
        fmul dword ptr [esp + 0x24]
        faddp st(1), st(0)
        fpatan
        fst dword ptr [esp + 0x18]
        fcomp dword ptr ds:[0x55c750]
        fnstsw ax
        test ah, 0x41
        jnz L_478291
        fld dword ptr [esp + 0x18]
        fcomp dword ptr ds:[0x55c74c]
        fnstsw ax
        test ah, 0x1
        jz L_478291
        mov eax, dword ptr [esi]
        mov edx, dword ptr [edi + 0x10]
        lea ecx, [esp + 0x34]
        mov dword ptr [esp + 0x1c], 0x0
        push ecx
        mov ecx, dword ptr [eax + 0xcc]
        push edx
        push 0x1c23
        push ecx
        mov eax, 0x5381c0  // input_dispatch
        call eax
        add esp, 0x10
        cmp eax, 0x1
        jnz L_4782d8
        mov edx, dword ptr [esi + 0x1b8]
        push 0x3f800000
        push 0x0
        push edx
        mov eax, 0x540300  // spw_set_slot_speed
        call eax
        mov eax, dword ptr [esi + 0x1bc]
        push 0x3f800000
        push 0x0
        push eax
        mov eax, 0x540300  // spw_set_slot_speed
        call eax
        add esp, 0x18
        jmp L_4782d8
    L_478291:
        mov eax, 0x533f10  // frame_seconds_avg
        call eax
        fmul dword ptr ds:[0x55c308]
        fst dword ptr [esp + 0x8]
        fchs
        fld dword ptr [esp + 0x18]
        fcomp st(1)
        fnstsw ax
        test ah, 0x1
        jz L_4782b5
        fstp dword ptr [esp + 0x1c]
        jmp L_4782d8
    L_4782b5:
        fstp st(0)
        fld dword ptr [esp + 0x18]
        fcomp dword ptr [esp + 0x8]
        fnstsw ax
        test ah, 0x41
        jnz L_4782d0
        mov ecx, dword ptr [esp + 0x8]
        mov dword ptr [esp + 0x1c], ecx
        jmp L_4782d8
    L_4782d0:
        mov dword ptr [esp + 0x1c], 0x0
    L_4782d8:
        mov ecx, dword ptr [esi]
        lea edx, [esp + 0x20]
        lea eax, [esp + 0x1c]
        push edx
        mov edx, dword ptr [ecx + 0xcc]
        push eax
        push 0x1c22
        push edx
        mov eax, 0x5381c0  // input_dispatch
        call eax
        add esp, 0x10
    L_4782f8:
        pop edi
        pop esi
        add esp, 0xac
        ret
    }
}
RE_HOOK(0x477f50, aim_track_target_477f50, "81 ec ac 00 00 00");

// Folgeobjekt p+8 an p[1]+0xc4 ausrichten: Gierwinkel aus der Richtung (+0x54, +0x58) per atan2 als Quaternion
// (0x53cef0) nach +0x24, Position +0x1c nach +0x18, +0x34 = 1. p+0x1c..+0x24 = Mittel aus altem Wert und Meldung 0x1a.
// Alle 0x55c360 s (Zähler p+0x30): weicht die Richtung um mehr als cos(0x3c8efa35) von der gemerkten (p+0x34) ab,
// Animation 1/2 (Spuren p+0x4c/p+0x50, Zustand p+0x28) je nach Seite, sonst Animation 0 (p+0x48) mit Geschwindigkeit
// Weg * frame_rate_avg * 0x55c55c. Alle 0x55c32c s (Zähler p+0x2c) Richtung nach p+0x34 merken.
// FUNCTION: STTA 0x478fb0
void __cdecl follow_heading_anim_478fb0(void* p) {
    void* const o = at<void*>(at<void*>(p, 4), 0xc4);
    const double ang = fpu_atan2(-at<float>(o, 0x54), at<float>(o, 0x58));
    const float a =
        static_cast<float>((ang + static_cast<double>(g_float_55c338)) * static_cast<double>(x7_const_55c308));
    float q1[4] = {0.0f, 0.0f, 0.0f, 0.0f};
    q1[2] = static_cast<float>(fpu_sin(a));
    q1[3] = static_cast<float>(fpu_cos(a));
    const float* const v = reinterpret_cast<const float*>(input_dispatch(at<int>(at<void*>(p, 4), 0xc8), 0x1a, 0, 0));
    const float v0 = v[0];
    const float v1 = v[1];
    const float v2 = v[2];
    const double half = static_cast<double>(x7_const_55c308);
    at<float>(p, 0x1c) = static_cast<float>((static_cast<double>(v0) + static_cast<double>(at<float>(p, 0x1c))) * half);
    at<float>(p, 0x20) = static_cast<float>((static_cast<double>(v1) + static_cast<double>(at<float>(p, 0x20))) * half);
    at<float>(p, 0x24) = static_cast<float>((static_cast<double>(v2) + static_cast<double>(at<float>(p, 0x24))) * half);
    const uint32_t q0[4] = {0, 0, 0, 0x3f800000};
    float q[4];
    quat_mul_53cef0(reinterpret_cast<const float*>(q0), q1, q);
    std::memcpy(static_cast<uint8_t*>(at<void*>(p, 8)) + 0x24, q, sizeof q);
    {
        void* const src = at<void*>(at<void*>(p, 4), 0xc4);
        void* const dst = at<void*>(p, 8);
        at<uint32_t>(dst, 0x18) = at<uint32_t>(src, 0x1c);
        at<uint32_t>(dst, 0x1c) = at<uint32_t>(src, 0x20);
        at<uint32_t>(dst, 0x20) = at<uint32_t>(src, 0x24);
    }
    at<uint32_t>(at<void*>(p, 8), 0x34) = 0x3f800000;
    void* const o2 = at<void*>(at<void*>(p, 4), 0xc4);
    const float dot =
        static_cast<float>(static_cast<double>(at<float>(o2, 0x5c)) * static_cast<double>(at<float>(p, 0x3c)) +
                           static_cast<double>(at<float>(o2, 0x54)) * static_cast<double>(at<float>(p, 0x34)) +
                           static_cast<double>(at<float>(o2, 0x58)) * static_cast<double>(at<float>(p, 0x38)));
    // Animation wählen: Spur p+field, Zustand st, Wert (p+8)+0xe0 +8 (inv: 0x55c4e0 minus Wert)
    auto anim = [p](int field, int st, bool inv) {
        spw_entries_set_fields_flags_5405b0(at<void*>(p, 8), at<int>(p, field), 0xffffffff, 0x53f5d0, 0, 1, 0x3f800000);
        at<int>(p, 0x28) = st;
        void* const o8 = at<void*>(p, 8);
        const float x = at<float>(at<void*>(o8, 0xe0), 8);
        spw_field_set_float_scaled_5402d0(
            o8, at<int>(p, field),
            inv ? static_cast<float>(static_cast<double>(g_float_55c4e0) - static_cast<double>(x)) : x);
    };
    const double t = static_cast<double>(frame_seconds_avg()) + static_cast<double>(at<float>(p, 0x30));
    at<float>(p, 0x30) = static_cast<float>(t);
    if (t > static_cast<double>(g_float_55c360)) {
        at<int>(p, 0x30) = 0;
        const double c = fpu_cos(float_from_bits_w16(0x3c8efa35));
        if (c > static_cast<double>(dot)) {
            void* const oc = at<void*>(at<void*>(p, 4), 0xc4);
            const double diff = static_cast<double>(at<float>(p, 0x38)) - static_cast<double>(at<float>(oc, 0x58));
            if (at<float>(oc, 0x54) > g_float_55c3f4) {
                if (diff >= static_cast<double>(g_volume_min)) {
                    if (at<int>(p, 0x28) != 2) anim(0x50, 2, false);
                } else {
                    if (at<int>(p, 0x28) != 1) anim(0x4c, 1, true);
                }
            } else if (!(at<float>(oc, 0x54) >= g_float_55c754)) {
                if (diff >= static_cast<double>(g_volume_min)) {
                    if (at<int>(p, 0x28) != 1) anim(0x4c, 1, false);
                } else {
                    if (at<int>(p, 0x28) != 2) anim(0x50, 2, false);
                }
            }
        } else {
            if (at<int>(p, 0x28) != 0) anim(0x48, 0, false);
            void* const ob = at<void*>(at<void*>(p, 4), 0xc4);
            const float d2 = static_cast<float>(vec3_dist_sq_53c960(&at<float>(ob, 0x28), &at<float>(ob, 0x1c)));
            const float s = static_cast<float>(sqrt_guarded_53c9f0(d2));
            const double fr = frame_rate_avg();
            spw_set_slot_speed(at<void*>(p, 8), at<uint32_t>(p, 0x48),
                               static_cast<float>(fr * static_cast<double>(s) * static_cast<double>(const_55c55c)));
        }
    }
    const double t2 = static_cast<double>(frame_seconds_avg()) + static_cast<double>(at<float>(p, 0x2c));
    at<float>(p, 0x2c) = static_cast<float>(t2);
    if (t2 > static_cast<double>(g_const_55c32c)) {
        at<int>(p, 0x2c) = 0;
        void* const oe = at<void*>(at<void*>(p, 4), 0xc4);
        at<uint32_t>(p, 0x34) = at<uint32_t>(oe, 0x54);
        at<uint32_t>(p, 0x38) = at<uint32_t>(oe, 0x58);
        at<uint32_t>(p, 0x3c) = at<uint32_t>(oe, 0x5c);
    }
}
RE_HOOK(0x478fb0, follow_heading_anim_478fb0, "83 ec 3c 53 56 8b 74 24 48");

// Zustandswahl der Eingabe je Bild (Aufrufer 0x47ed40): Umschalt (Tasten 0x2a/0x36), Treffer 0x47f430. Ohne Treffer bei
// Klick (b+0x280 Bit 0): Ziehen beginnen (+0x5c Bit 2, Startpunkt +0x114 aus +0xf8, Maus nach +0x120/+0x124, +0x60
// = 1.4 bei Typ 1/2 oder Alt), Bit 0x10000 bei Umschalt, Größe 0x47ef90, Typ 0x1c mit +0x104 == 2 übernimmt Ziel +0xf4.
// Loslassen (Bit 0 in +0x284) beendet das Ziehen, rechte Taste (Bit 1) setzt/löscht Bit 4 mit Mausposition, Bit 2 in
// +0x280 Meldung 0x727. Zuletzt Bit 0x200 in +0x5c = Bit 1 von b+0x27c. Rückgabe: neues Feld +0x5c.
// FUNCTION: STTA 0x47e910
int __cdecl input_state_select_47e910(void* p, void* b) {
    int shift = 0;
    {
        void* const dev = input_device_at(1);
        if (table280_bit7_533480(dev, 0x2a) == 1 || table280_bit7_533480(dev, 0x36) == 1) shift = 1;
    }
    uint32_t& flags = at<uint32_t>(p, 0x5c);
    if (point_hit_47f430(p, b) == 1) {
        if (at<uint8_t>(b, 0x284) & 1) {
            if (at<uint8_t>(b, 0x27c) & 2) {
                flags |= 0x200;
                return static_cast<int>(flags);
            }
            flags &= ~2u;
            state_flag1_clear_dispatch_47dec0(p);
            if (at<int>(p, 0x28) != 0) screen_rect_update_47f090(p);
        }
    } else {
        if ((at<uint8_t>(b, 0x280) & 1) && (!(at<uint8_t>(b, 0x27c) & 2) || shift == 1)) {
            if (at<int>(p, 0x104) == 0) {
                if (at<int>(p, 0x108) == 1) {
                    const int type = at<int>(p, 0x68);
                    if ((at<int>(p, 0x50) == 0 || type == 1 || type == 2) && obj_5b7f08_field30() != 0) {
                        void* const dev = input_device_at(1);
                        at<int>(p, 0x60) = 0;
                        const int type2 = at<int>(p, 0x68);
                        if (type2 == 1 || type2 == 2) at<uint32_t>(p, 0x60) = 0x3fb33333;
                        if (dev != nullptr && alt_down_5338d0(dev) == 1) at<uint32_t>(p, 0x60) = 0x3fb33333;
                        at<int>(p, 0x58) = at<int>(p, 0x50);
                        flags |= 2;
                        at<uint32_t>(p, 0x114) = at<uint32_t>(p, 0xf8);
                        at<uint32_t>(p, 0x118) = at<uint32_t>(p, 0xfc);
                        at<uint32_t>(p, 0x11c) = at<uint32_t>(p, 0x100);
                        at<float>(p, 0x120) = u32_to_float_w16(at<uint32_t>(b, 0x28c));
                        at<float>(p, 0x124) = u32_to_float_w16(at<uint32_t>(b, 0x290));
                    }
                }
                if (at<int>(p, 0x104) == 0 && at<int>(p, 0x108) == 1 && (at<uint8_t>(b, 0x27c) & 2) && shift == 1) {
                    flags |= 0x10000;
                }
            }
            if (!(at<uint8_t>(p, 0x5c) & 2)) set_size_from_47ef90(p, b);
            if (at<int>(p, 0x68) == 0x1c && at<int>(p, 0x104) == 2) {
                void* const q = at<void*>(p, 0xf4);
                if (q != nullptr) {
                    at<uint32_t>(p, 0x74) = at<uint32_t>(q, 0x20);
                    at<uint32_t>(p, 0x78) = at<uint32_t>(q, 0x24);
                    const uint32_t z = at<uint32_t>(q, 0x28);
                    at<int>(p, 0x50) = 0xb;
                    at<uint32_t>(p, 0x7c) = z;
                }
            }
        }
        if (at<uint8_t>(b, 0x284) & 1) {
            flags &= ~2u;
            state_flag1_clear_dispatch_47dec0(p);
            // FCOMP 0x55c34c, TEST AH,1: kleiner oder NaN
            if (!(at<float>(p, 0x60) >= const_55c34c) && at<int>(p, 0x28) == 0) copy_pos_47efe0(p);
            if (at<int>(p, 0x28) != 0) screen_rect_update_47f090(p);
        }
        if (at<uint8_t>(b, 0x280) & 2) {
            state_flag1_clear_dispatch_47dec0(p);
            clear_pos_47f180(p);
            const uint32_t f = flags;
            if ((f & 8) && !(f & 4)) {
                at<int>(p, 0x64) = 0;
                flags = (f & ~0x10u) | 4;
                at<float>(p, 0x120) = u32_to_float_w16(at<uint32_t>(b, 0x28c));
                at<float>(p, 0x124) = u32_to_float_w16(at<uint32_t>(b, 0x290));
            }
        }
        if (at<uint8_t>(b, 0x284) & 2) {
            const uint32_t f = flags & ~4u;
            flags = f;
            if (f & 8) {
                at<int>(p, 0x64) = 0;
                flags = f & ~0x10u;
                at<float>(p, 0x120) = u32_to_float_w16(at<uint32_t>(b, 0x28c));
                at<float>(p, 0x124) = u32_to_float_w16(at<uint32_t>(b, 0x290));
            }
        }
        if (at<uint8_t>(b, 0x280) & 4) {
            input_dispatch(global_5b7f08_thunk_4a71c0(), 0x727, 0, 0x10);
        }
    }
    if (at<uint8_t>(b, 0x27c) & 2) {
        flags |= 0x200;
    } else {
        flags &= ~0x200u;
    }
    return static_cast<int>(flags);
}
RE_HOOK(0x47e910, input_state_select_47e910, "83 ec 0c 53 55 56 bd 01 00 00 00");

// ---- Welle 18, Paket w18_0 (Adressen 0x47xxxx): Ebenen-Slot mit Objekt und zwei Effekten 0x1313

namespace {
void* w18_ptr(int v) {
    return reinterpret_cast<void*>(static_cast<intptr_t>(v));
}
int w18_int(const void* p) {
    return static_cast<int>(reinterpret_cast<intptr_t>(p));
}
// __ftol der Exe: abschneiden über einen 64-Bit-Wert, EAX = unteres Wort.
int w18_ftol(float f) {
    return static_cast<int>(static_cast<int64_t>(f));
}
auto* const bt_fatal = re::orig<void __cdecl(const char*, ...)>(0x531f30);
auto* const global_5b7ef4_get = re::orig<int __cdecl()>(0x4effb0);
auto* const node_add_pos_pair_4a46f0 = re::orig<int __cdecl(void*, const int*, const int*)>(0x4a46f0);
const float& g_float_55c3a8 = re::global<const float>(0x55c3a8);  // -1.0
const float& g_float_55c3bc = re::global<const float>(0x55c3bc);  // 30.0
const float& g_float_55c40c = re::global<const float>(0x55c40c);  // 0.333
const float& g_float_55c670 = re::global<const float>(0x55c670);  // 0.48
const float& g_float_55c674 = re::global<const float>(0x55c674);  // 0.065
const float& g_float_55c678 = re::global<const float>(0x55c678);  // -0.0325
const float& g_float_55c680 = re::global<const float>(0x55c680);  // -8.0
const float& g_float_55c734 = re::global<const float>(0x55c734);  // -500.0

// Farbanteil wie im Original: __ftol(f) + 0x1fe als vorzeichenloses 64-Bit-Wort (FILD qword), mal 0.333, __ftol.
uint32_t w18_color_part(float f) {
    const uint32_t u = static_cast<uint32_t>(w18_ftol(f)) + 0x1feu;
    return static_cast<uint32_t>(
        w18_ftol(static_cast<float>(static_cast<double>(u) * static_cast<double>(g_float_55c40c))));
}
}  // namespace

// Slot idx des Ebenen-Objekts p (Art p+8: 0, 1 oder 2) einrichten: Ziel (x, y) zufällig aus den Kamerapunkten
// (rand % 4: 1 x, 2 y, 3 beide, sonst 0), Richtung n = normalize(p+0x20 - Ziel, z 0), n * p+0x48 nach +0x88+12*idx,
// Start +0x64+12*idx = n * -500 + p+0x20 (z bei Art 2 = p+0x28, sonst plus 30). Slot 1 und 2 versetzen +0x70 bzw. +0x7c
// seitlich (10) und nach hinten (-8). Bei Art 2 Schluss, sonst Objekt über 0x5400b0 (+0x4c+4*idx, Eintrag 0x4703d0 mit
// Art 0 -> 1, 1 -> 0, sonst "Unknown plane type!"), Knoten in die Liste p+0x10, Richtung -n an 0x4712e0, bei Art 1
// 0x471350. Nur Art 0: Versatzwerte +0x26c/+0x290+12*idx, Farben aus global_5b7f14 +0x138..+0x140 und zwei Effekte
// 0x1313 (Ergebnis nach +0x250+8*idx, Paar über 0x4a46f0); nicht gesetzte Felder der Beschreibung hier 0.
// Rückgabe: EAX des Originals (Art 2: 0 bzw. idx - 2; Art 1: im Original der Wert von 0x471350, hier 1; sonst Art bzw.
// p+0x294+12*idx).
// FUNCTION: STTA 0x470c10
int __cdecl plane_slot_spawn_470c10(void* p, int idx) {
    float hi[3];
    float lo[3];
    camera_points_4f02a0(hi, lo);
    const int r = crt_rand_54e0bf() % 4;  // AND 0x80000003 mit Vorzeichenkorrektur
    float tx = 0.0f;
    float ty = 0.0f;
    if (r == 1 || r == 3) tx = lo[0];
    if (r == 2 || r == 3) ty = lo[1];
    float v[3];
    v[0] = at<float>(p, 0x20) - tx;
    v[1] = at<float>(p, 0x24) - ty;
    v[2] = 0.0f;
    vec3_normalize_53ca50(v);
    float n[3] = {v[0], v[1], v[2]};
    float s[3];
    s[0] = at<float>(p, 0x48) * v[0];
    s[1] = at<float>(p, 0x48) * v[1];
    s[2] = at<float>(p, 0x48) * v[2];
    uint8_t* const q = static_cast<uint8_t*>(p) + idx * 12;
    at<float>(q, 0x88) = s[0];
    at<float>(q, 0x8c) = s[1];
    at<float>(q, 0x90) = s[2];
    const float f = g_float_55c734 / at<float>(p, 0x48);
    s[0] = f * s[0];
    s[1] = f * s[1];
    s[2] = f * s[2];
    at<float>(q, 0x64) = s[0] + at<float>(p, 0x20);
    at<float>(q, 0x68) = s[1] + at<float>(p, 0x24);
    const float z = s[2] + at<float>(p, 0x28);
    if (at<int>(p, 8) == 2) {
        at<uint32_t>(q, 0x6c) = at<uint32_t>(p, 0x28);
    } else {
        at<float>(q, 0x6c) = z + g_float_55c3bc;
    }
    if (idx == 1 || idx == 2) {
        float t0;
        float t1;
        int off;
        if (idx == 2) {
            t0 = g_volume_min - n[1];
            t1 = n[0] - g_volume_min;
            off = 0x7c;
        } else {
            t0 = n[1] - g_volume_min;
            t1 = g_volume_min - n[0];
            off = 0x70;
        }
        t0 = t0 * g_float_55c3ec;
        t1 = t1 * g_float_55c3ec;
        const float tz = 0.0f * g_float_55c3ec;
        at<float>(p, off) = t0 + at<float>(p, off);
        at<float>(p, off + 4) = t1 + at<float>(p, off + 4);
        at<float>(p, off + 8) = tz + at<float>(p, off + 8);
        const float bx = n[0] * g_float_55c680;
        const float by = n[1] * g_float_55c680;
        const float bz = n[2] * g_float_55c680;
        at<float>(p, off) = bx + at<float>(p, off);
        at<float>(p, off + 4) = by + at<float>(p, off + 4);
        at<float>(p, off + 8) = bz + at<float>(p, off + 8);
    }
    if (at<int>(p, 8) == 2) return idx == 1 ? 0 : idx - 2;
    float m[8] = {at<float>(q, 0x64), at<float>(q, 0x68), at<float>(q, 0x6c), 0.0f, 0.0f, 0.0f, 0.0f, 1.0f};
    const int kind = at<int>(p, 4);
    void* const obj = dynamic_object_create_5400b0(global_5b7f14_get(), kind, 0, 0, m, 0);
    at<void*>(p, 0x4c + idx * 4) = obj;
    const int type = at<int>(p, 8);
    if (type == 0) {
        entry_find_or_create_4703d0(w18_int(obj), &at<int>(p, 0x58 + idx * 4), 1);
    } else if (type == 1) {
        entry_find_or_create_4703d0(w18_int(obj), &at<int>(p, 0x58 + idx * 4), 0);
    } else {
        bt_fatal(reinterpret_cast<const char*>(0x5657f4));
    }
    void* const node = list_take_first_14_497330(send_122_49ab00());
    if (node) {
        at<void*>(node, 8) = at<void*>(p, 0x4c + idx * 4);
        list_push_back(static_cast<uint8_t*>(p) + 0x10, node);
    }
    n[0] = n[0] * g_float_55c3a8;
    n[1] = n[1] * g_float_55c3a8;
    n[2] = n[2] * g_float_55c3a8;
    dir_sincos_set_4712e0(p, idx, n);
    const int t8 = at<int>(p, 8);
    if (t8 == 1) node_slot_acquire_471350(at<int>(p, 0x1c), p, 1);
    if (at<int>(p, 8) != 0) return t8;
    uint8_t* const g = static_cast<uint8_t*>(w18_ptr(global_5b7f14_get()));
    at<int>(p, 0x268) = 0;
    float a0 = n[1] - g_volume_min;
    float a1 = g_volume_min - n[0];
    a0 = a0 * g_float_55c3ec;
    a1 = a1 * g_float_55c3ec;
    const float a2 = 0.0f * g_float_55c3ec;
    at<float>(q, 0x26c) = a0 * g_float_55c678;
    at<float>(q, 0x270) = a1 * g_float_55c678;
    at<float>(q, 0x274) = a2 * g_float_55c678;
    at<float>(q, 0x290) = a0 * g_float_55c674;
    at<float>(q, 0x294) = a1 * g_float_55c674;
    at<float>(q, 0x298) = a2 * g_float_55c674;
    at<float>(q, 0x274) = at<float>(q, 0x274) + g_float_55c670;
    const float lift = at<float>(q, 0x274);  // bleibt im Original auf dem x87-Stapel und geht in die z-Position ein
    const uint32_t cr = w18_color_part(at<float>(g, 0x138));
    const uint32_t cg = w18_color_part(at<float>(g, 0x13c));
    const uint32_t cb = w18_color_part(at<float>(g, 0x140));
    uint32_t d[22] = {};
    float* const df = reinterpret_cast<float*>(d);
    df[0] = at<float>(q, 0x26c) + at<float>(q, 0x64);
    df[1] = at<float>(q, 0x68) + at<float>(q, 0x270);
    df[2] = lift + at<float>(q, 0x6c);
    df[3] = at<float>(q, 0x88) * g_const_55c388;
    df[4] = at<float>(q, 0x8c) * g_const_55c388;
    df[5] = at<float>(q, 0x90) * g_const_55c388;
    d[6] = 0x3d99999a;
    d[7] = 0x3ecccccd;
    d[10] = 2;
    d[11] = 0x40800000;
    d[12] = 0x3f2b851f;
    d[14] = (((cr | 0xffffdc00u) << 8 | cg) << 8) | cb;
    d[15] = ((cr << 8 | cg) << 8) | cb;
    d[18] = 3;
    d[19] = 6;
    d[21] = 0xc0e4;
    for (int k = 0; k < 2; ++k) {
        const int fx = input_dispatch(global_5b7ef4_get(), 0x1313, w18_int(d), 0);
        at<int>(p, 0x250 + idx * 8 + k * 4) = fx;
        if (reinterpret_cast<uintptr_t>(p) + 0x250 != 0) {
            node_add_pos_pair_4a46f0(w18_ptr(fx), reinterpret_cast<const int*>(df),
                                     reinterpret_cast<const int*>(df + 3));
        }
        df[0] = df[0] + at<float>(q, 0x290);
        df[1] = df[1] + at<float>(q, 0x294);
        df[2] = df[2] + at<float>(q, 0x298);
    }
    return w18_int(q + 0x294);
}
RE_HOOK(0x470c10, plane_slot_spawn_470c10, "81 ec c8 00 00 00");

// ---- Welle 19, Paket w19_1 (0x4713d0)

// Schubflammen eines Objekts zeichnen (Zeichen-Rückruf, kein direkter Aufrufer), nur bei mode == 1, sonst Rückgabe
// mode. Bildzähler obj+0x23c/+0x238 (alle 2 Aufrufe ein Bild weiter, 6 Bilder), Zeitgeber obj+0x24c -=
// frame_seconds_avg (unter g_volume_min neu 0.15); zweites Viereck, solange der Zeitgeber unter dem Float bei 0x55c628
// liegt. Je Namenspaar aus 0x56579c/0x5657a4 (2 Paare) Anfang und Ende über 0x541a60 am Modell obj+0x4c suchen
// (obj+0x220, obj+0x22c), Flammenviereck quer zur Blickrichtung (Matrix 0x5d0760, (0,0,-1)) mit Zufallszittern, UV aus
// dem Bildzähler, mit Matrix 0x5cee40 transformiert, über Gerät+0xf0 (Textur obj+0x214) zeichnen; zweites kurzes
// Viereck mit Textur obj+0x240. x87 mit Zwischenwerten im Register, darum 1:1 aus dem Maschinencode als naked asm.
// FUNCTION: STTA 0x4713d0
__declspec(naked) int __cdecl thrust_flames_draw_4713d0(void* /*scene*/, void* /*obj*/, int /*mode*/) {
    __asm {
        sub esp, 0x130
        push ebp
        push esi
        mov esi, dword ptr [esp + 0x140]
        push edi
        mov edx, dword ptr [esi + 0x23c]
        inc edx
        mov eax, edx
        mov dword ptr [esi + 0x23c], edx
        cmp eax, 0x2
        jnz L_47140b
        mov eax, dword ptr [esi + 0x238]
        inc eax
        xor ebp, ebp
        mov dword ptr [esi + 0x238], eax
        mov dword ptr [esi + 0x23c], ebp
        jmp L_47140d
    L_47140b:
        xor ebp, ebp
    L_47140d:
        cmp dword ptr [esi + 0x238], 0x6
        jnz L_47141c
        mov dword ptr [esi + 0x238], ebp
    L_47141c:
        mov eax, dword ptr [esp + 0x140]
        push 0x5d0760
        mov ecx, dword ptr [eax + 0x8]
        mov edx, dword ptr [ecx + 0x10]
        mov eax, dword ptr [edx + 0x50]
        mov dword ptr [esp + 0xd0], eax
        mov eax, dword ptr [eax + 0x74]
        mov ecx, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0xf4], 0x0
        mov dword ptr [esp + 0xcc], ecx
        mov dword ptr [esp + 0xf8], 0x0
        mov dword ptr [esp + 0xfc], 0xbf800000
        mov eax, 0x53c8f0
        call eax  // stack_top_53c8f0
        push 0x5cee40
        mov edi, eax
        mov eax, 0x53c8f0
        call eax  // stack_top_53c8f0
        mov dword ptr [esp + 0xcc], eax
        lea edx, [esp + 0x30]
        lea eax, [esp + 0xf8]
        push edx
        push eax
        push edi
        mov eax, 0x53c7d0
        call eax  // matrix_transform_vec3_53c7d0
        mov eax, dword ptr [esp + 0x15c]
        mov edi, 0x1
        add esp, 0x14
        cmp eax, edi
        jnz L_471c16
        mov eax, 0x533f10
        call eax  // frame_seconds_avg
        fsubr dword ptr [esi + 0x24c]
        fcom dword ptr ds:[0x0055c324]
        fst dword ptr [esi + 0x24c]
        fnstsw ax
        test ah, 0x1
        jz L_4714d8
        fstp st(0)
        mov dword ptr [esi + 0x24c], 0x3e19999a
        mov dword ptr [esp + 0x44], edi
        jmp L_4714ed
    L_4714d8:
        fcomp dword ptr ds:[0x0055c628]
        mov dword ptr [esp + 0x44], edi
        fnstsw ax
        test ah, 0x1
        jnz L_4714ed
        mov dword ptr [esp + 0x44], ebp
    L_4714ed:
        mov edi, 0x5657a4
        push ebx
        lea ebx, [esi + 0x220]
        mov dword ptr [esp + 0x44], edi
    L_4714fd:
        mov eax, dword ptr [edi - 0x8]
        lea ecx, [esp + 0xe0]
        lea edx, [esp + 0x100]
        push ecx
        mov ecx, dword ptr [esi + 0x4c]
        push edx
        push eax
        push ecx
        mov eax, 0x541a60
        call eax  // spw_find_named_child_then_541430_541a60
        add esp, 0x10
        test eax, eax
        jz L_471544
        mov edx, dword ptr [esp + 0x130]
        mov eax, dword ptr [esp + 0x134]
        mov ecx, dword ptr [esp + 0x138]
        mov dword ptr [ebx], edx
        mov dword ptr [esi + 0x224], eax
        mov dword ptr [esi + 0x228], ecx
    L_471544:
        mov ecx, dword ptr [edi]
        lea edx, [esp + 0xe0]
        lea eax, [esp + 0x100]
        push edx
        mov edx, dword ptr [esi + 0x4c]
        push eax
        push ecx
        push edx
        mov eax, 0x541a60
        call eax  // spw_find_named_child_then_541430_541a60
        add esp, 0x10
        test eax, eax
        jz L_47158e
        mov eax, dword ptr [esp + 0x130]
        mov ecx, dword ptr [esp + 0x134]
        mov edx, dword ptr [esp + 0x138]
        mov dword ptr [esi + 0x22c], eax
        mov dword ptr [esi + 0x230], ecx
        mov dword ptr [esi + 0x234], edx
    L_47158e:
        fld dword ptr [esi + 0x22c]
        fsub dword ptr [ebx]
        lea eax, [esp + 0x38]
        push eax
        fstp dword ptr [esp + 0x14]
        fld dword ptr [esi + 0x230]
        fsub dword ptr [esi + 0x224]
        fstp dword ptr [esp + 0x18]
        fld dword ptr [esi + 0x234]
        fsub dword ptr [esi + 0x228]
        fstp dword ptr [esp + 0x1c]
        fld dword ptr [esp + 0x38]
        fmul dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x34]
        fmul dword ptr [esp + 0x1c]
        fsubp st(1), st
        fstp dword ptr [esp + 0x3c]
        fld dword ptr [esp + 0x30]
        fmul dword ptr [esp + 0x1c]
        fld dword ptr [esp + 0x38]
        fmul dword ptr [esp + 0x14]
        fsubp st(1), st
        fstp dword ptr [esp + 0x40]
        fld dword ptr [esp + 0x34]
        fmul dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x30]
        fmul dword ptr [esp + 0x18]
        fsubp st(1), st
        fstp dword ptr [esp + 0x44]
        mov eax, 0x53ca50
        call eax  // vec3_normalize_53ca50
        fcomp dword ptr ds:[0x0055c324]
        add esp, 0x4
        fnstsw ax
        test ah, 0x40
        jnz L_4718d9
        mov ecx, ebx
        mov edx, dword ptr [ecx]
        mov dword ptr [esp + 0x60], edx
        mov edx, ebx
        mov eax, dword ptr [ecx + 0x4]
        mov dword ptr [esp + 0x64], eax
        mov eax, dword ptr [edx]
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [esp + 0x7c], eax
        mov dword ptr [esp + 0x68], ecx
        mov ecx, dword ptr [edx + 0x4]
        lea eax, [esp + 0x10]
        mov dword ptr [esp + 0x80], ecx
        mov edx, dword ptr [edx + 0x8]
        push eax
        mov dword ptr [esp + 0x88], edx
        mov eax, 0x53ca50
        call eax  // vec3_normalize_53ca50
        add esp, 0x4
        fstp st(0)
        mov eax, 0x54e0bf
        call eax  // crt_rand_54e0bf
        and eax, 0x80000001
        jns L_47166c
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_47166c:
        mov dword ptr [esp + 0x28], eax
        fild dword ptr [esp + 0x28]
        fadd dword ptr ds:[0x0055c570]
        fmul dword ptr [esp + 0x10]
        fstp dword ptr [esp + 0x4c]
        mov eax, 0x54e0bf
        call eax  // crt_rand_54e0bf
        and eax, 0x80000001
        jns L_471693
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_471693:
        mov dword ptr [esp + 0x28], eax
        fild dword ptr [esp + 0x28]
        fadd dword ptr ds:[0x0055c570]
        fmul dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0x50]
        mov eax, 0x54e0bf
        call eax  // crt_rand_54e0bf
        and eax, 0x80000001
        jns L_4716ba
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_4716ba:
        mov dword ptr [esp + 0x28], eax
        fild dword ptr [esp + 0x28]
        fadd dword ptr ds:[0x0055c570]
        fmul dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x60]
        fadd dword ptr [esp + 0x4c]
        fstp dword ptr [esp + 0x98]
        fld dword ptr [esp + 0x64]
        fadd dword ptr [esp + 0x50]
        fstp dword ptr [esp + 0x9c]
        fld dword ptr [esp + 0x68]
        fadd st(0), st(1)
        fstp dword ptr [esp + 0xa0]
        fld dword ptr [esp + 0x7c]
        fadd dword ptr [esp + 0x4c]
        fstp dword ptr [esp + 0xb4]
        fld dword ptr [esp + 0x80]
        fadd dword ptr [esp + 0x50]
        fstp dword ptr [esp + 0xb8]
        fadd dword ptr [esp + 0x84]
        fld dword ptr [esp + 0x38]
        fmul dword ptr ds:[0x0055c330]
        fld dword ptr [esp + 0x3c]
        fmul dword ptr ds:[0x0055c330]
        fstp dword ptr [esp + 0x20]
        fld dword ptr [esp + 0x40]
        fmul dword ptr ds:[0x0055c330]
        fstp dword ptr [esp + 0x24]
        fld st(0)
        fadd dword ptr [esp + 0x60]
        fstp dword ptr [esp + 0x60]
        fld dword ptr [esp + 0x20]
        fadd dword ptr [esp + 0x64]
        fstp dword ptr [esp + 0x64]
        fld dword ptr [esp + 0x24]
        fadd dword ptr [esp + 0x68]
        fstp dword ptr [esp + 0x68]
        fld dword ptr [esp + 0x7c]
        fsub st(0), st(1)
        fstp dword ptr [esp + 0x7c]
        fld dword ptr [esp + 0x80]
        fsub dword ptr [esp + 0x20]
        fstp dword ptr [esp + 0x80]
        fld dword ptr [esp + 0x84]
        fsub dword ptr [esp + 0x24]
        fstp dword ptr [esp + 0x84]
        fld dword ptr [esp + 0x98]
        fsub st(0), st(1)
        fstp dword ptr [esp + 0x98]
        fld dword ptr [esp + 0x9c]
        fsub dword ptr [esp + 0x20]
        fstp dword ptr [esp + 0x9c]
        fld dword ptr [esp + 0xa0]
        fsub dword ptr [esp + 0x24]
        fstp dword ptr [esp + 0xa0]
        fadd dword ptr [esp + 0xb4]
        fstp dword ptr [esp + 0xb4]
        fld dword ptr [esp + 0x20]
        fadd dword ptr [esp + 0xb8]
        mov eax, dword ptr [esi + 0x238]
        mov dword ptr [esp + 0xf0], ebp
        fstp dword ptr [esp + 0xb8]
        fld dword ptr [esp + 0x24]
        fadd st(0), st(1)
        mov ecx, eax
        mov dword ptr [esp + 0xe8], ebp
        and ecx, 0x1
        lea edi, [esp + 0x60]
        fstp dword ptr [esp + 0xbc]
        mov dword ptr [esp + 0xec], ecx
        mov ebp, 0x4
        fstp st(0)
        fild qword ptr [esp + 0xec]
        shr eax, 0x1
        mov dword ptr [esp + 0xe4], eax
        fmul dword ptr ds:[0x0055c458]
        fmul dword ptr ds:[0x0055c454]
        fst dword ptr [esp + 0x88]
        fst dword ptr [esp + 0x6c]
        fadd dword ptr ds:[0x0055c450]
        fst dword ptr [esp + 0xc0]
        fstp dword ptr [esp + 0xa4]
        fild qword ptr [esp + 0xe4]
        fmul dword ptr ds:[0x0055c44c]
        fmul dword ptr ds:[0x0055c454]
        fst dword ptr [esp + 0xc4]
        fst dword ptr [esp + 0x70]
        fadd dword ptr ds:[0x0055c448]
        fst dword ptr [esp + 0xa8]
        fstp dword ptr [esp + 0x8c]
    L_47188e:
        mov eax, dword ptr [esp + 0xc8]
        lea edx, [esp + 0xd4]
        push edx
        push edi
        push eax
        mov eax, 0x53c760
        call eax  // vec3_transform
        mov edx, dword ptr [esp + 0xe0]
        mov eax, dword ptr [esp + 0xe4]
        mov ecx, edi
        add esp, 0xc
        add edi, 0x1c
        dec ebp
        mov dword ptr [ecx], edx
        mov edx, dword ptr [esp + 0xdc]
        mov dword ptr [ecx + 0x4], eax
        mov dword ptr [ecx + 0x8], edx
        mov dword ptr [edi - 0x20], 0xffffffff
        jnz L_47188e
        mov edi, dword ptr [esp + 0x44]
        xor ebp, ebp
    L_4718d9:
        mov ecx, dword ptr [esi + 0x214]
        lea eax, [esp + 0x2c]
        push -1
        push eax
        mov eax, dword ptr [esp + 0xd8]
        push ecx
        mov ecx, dword ptr [esp + 0xd8]
        push 0x1
        lea edx, [esp + 0x68]
        push 0x4
        push edx
        push eax
        call dword ptr [ecx + 0xf0]
        mov eax, dword ptr [esp + 0x64]
        add esp, 0x1c
        cmp eax, 0x1
        jnz L_471c02
        fld dword ptr [esi + 0x228]
        fadd dword ptr ds:[0x0055c30c]
        mov edx, ebx
        lea eax, [esi + 0x22c]
        mov ecx, eax
        mov edi, dword ptr [edx]
        mov dword ptr [ecx], edi
        mov edi, dword ptr [edx + 0x4]
        mov dword ptr [ecx + 0x4], edi
        mov edx, dword ptr [edx + 0x8]
        fst dword ptr [esi + 0x228]
        mov dword ptr [ecx + 0x8], edx
        fld dword ptr [eax]
        fsub dword ptr [ebx]
        mov eax, ebx
        fstp dword ptr [esp + 0x10]
        fld dword ptr [esi + 0x230]
        fsub dword ptr [esi + 0x224]
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x60], ecx
        mov ecx, ebx
        fstp dword ptr [esp + 0x14]
        fld dword ptr [esi + 0x234]
        fsub st(0), st(1)
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x64], edx
        mov edx, dword ptr [ecx]
        fstp dword ptr [esp + 0x18]
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x7c], edx
        fstp st(0)
        fld dword ptr [esp + 0x34]
        fmul dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x30]
        fmul dword ptr [esp + 0x18]
        mov dword ptr [esp + 0x68], eax
        mov eax, dword ptr [ecx + 0x4]
        mov dword ptr [esp + 0x80], eax
        fsubp st(1), st
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [esp + 0x84], ecx
        fstp dword ptr [esp + 0x38]
        fld dword ptr [esp + 0x2c]
        fmul dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x34]
        fmul dword ptr [esp + 0x10]
        fsubp st(1), st
        fstp dword ptr [esp + 0x3c]
        fld dword ptr [esp + 0x30]
        fmul dword ptr [esp + 0x10]
        fld dword ptr [esp + 0x2c]
        fmul dword ptr [esp + 0x14]
        fsubp st(1), st
        fstp dword ptr [esp + 0x40]
        fld dword ptr [esp + 0x10]
        fmul dword ptr ds:[0x0055c514]
        fld dword ptr [esp + 0x14]
        fmul dword ptr ds:[0x0055c514]
        fstp dword ptr [esp + 0x50]
        fld dword ptr [esp + 0x18]
        fmul dword ptr ds:[0x0055c514]
        fstp dword ptr [esp + 0x54]
        fld dword ptr [esp + 0x60]
        fadd st(0), st(1)
        fstp dword ptr [esp + 0x98]
        fld dword ptr [esp + 0x64]
        fadd dword ptr [esp + 0x50]
        fstp dword ptr [esp + 0x9c]
        fld dword ptr [esp + 0x68]
        fadd dword ptr [esp + 0x54]
        fstp dword ptr [esp + 0xa0]
        mov dword ptr [esp + 0x88], 0x0
        mov dword ptr [esp + 0x6c], 0x0
        fadd dword ptr [esp + 0x7c]
        fld dword ptr [esp + 0x80]
        fadd dword ptr [esp + 0x50]
        mov dword ptr [esp + 0xc0], 0x3f000000
        mov dword ptr [esp + 0xa4], 0x3f000000
        fstp dword ptr [esp + 0xb8]
        fld dword ptr [esp + 0x84]
        fadd dword ptr [esp + 0x54]
        mov dword ptr [esp + 0xc4], 0x0
        mov dword ptr [esp + 0x70], 0x0
        mov dword ptr [esp + 0xa8], 0x3f000000
        mov dword ptr [esp + 0x8c], 0x3f000000
        fstp dword ptr [esp + 0xbc]
        fld dword ptr [esp + 0x38]
        fmul dword ptr ds:[0x0055c354]
        fld dword ptr [esp + 0x3c]
        fmul dword ptr ds:[0x0055c354]
        lea edi, [esp + 0x60]
        mov ebp, 0x4
        fstp dword ptr [esp + 0x20]
        fld dword ptr [esp + 0x40]
        fmul dword ptr ds:[0x0055c354]
        fstp dword ptr [esp + 0x24]
        fld st(0)
        fadd dword ptr [esp + 0x60]
        fstp dword ptr [esp + 0x60]
        fld dword ptr [esp + 0x20]
        fadd dword ptr [esp + 0x64]
        fstp dword ptr [esp + 0x64]
        fld dword ptr [esp + 0x24]
        fadd dword ptr [esp + 0x68]
        fstp dword ptr [esp + 0x68]
        fld dword ptr [esp + 0x7c]
        fsub st(0), st(1)
        fstp dword ptr [esp + 0x7c]
        fld dword ptr [esp + 0x80]
        fsub dword ptr [esp + 0x20]
        fstp dword ptr [esp + 0x80]
        fld dword ptr [esp + 0x84]
        fsub dword ptr [esp + 0x24]
        fstp dword ptr [esp + 0x84]
        fld dword ptr [esp + 0x98]
        fsub st(0), st(1)
        fstp dword ptr [esp + 0x98]
        fld dword ptr [esp + 0x9c]
        fsub dword ptr [esp + 0x20]
        fstp dword ptr [esp + 0x9c]
        fld dword ptr [esp + 0xa0]
        fsub dword ptr [esp + 0x24]
        fstp dword ptr [esp + 0xa0]
        fadd st(0), st(1)
        fstp dword ptr [esp + 0xb4]
        fstp st(0)
        fld dword ptr [esp + 0x20]
        fadd dword ptr [esp + 0xb8]
        fstp dword ptr [esp + 0xb8]
        fld dword ptr [esp + 0x24]
        fadd dword ptr [esp + 0xbc]
        fstp dword ptr [esp + 0xbc]
    L_471b88:
        mov eax, dword ptr [esp + 0xc8]
        lea edx, [esp + 0xd4]
        push edx
        push edi
        push eax
        mov eax, 0x53c760
        call eax  // vec3_transform
        mov edx, dword ptr [esp + 0xe0]
        mov eax, dword ptr [esp + 0xe4]
        mov ecx, edi
        add esp, 0xc
        add edi, 0x1c
        dec ebp
        mov dword ptr [ecx], edx
        mov edx, dword ptr [esp + 0xdc]
        mov dword ptr [ecx + 0x4], eax
        mov dword ptr [ecx + 0x8], edx
        mov dword ptr [edi - 0x20], 0xffffffff
        jnz L_471b88
        mov ecx, dword ptr [esi + 0x240]
        lea eax, [esp + 0x2c]
        push -1
        push eax
        mov eax, dword ptr [esp + 0xd8]
        push ecx
        mov ecx, dword ptr [esp + 0xd8]
        push 0x1
        lea edx, [esp + 0x68]
        push 0x4
        push edx
        push eax
        call dword ptr [ecx + 0xf0]
        mov edi, dword ptr [esp + 0x60]
        add esp, 0x1c
        xor ebp, ebp
    L_471c02:
        add edi, 0x4
        cmp edi, 0x5657ac
        mov dword ptr [esp + 0x44], edi
        jc L_4714fd
        pop ebx
    L_471c16:
        pop edi
        pop esi
        pop ebp
        add esp, 0x130
        ret
    }
}
RE_HOOK(0x4713d0, thrust_flames_draw_4713d0, "81 ec 30 01 00 00 55 56");

// ---- Welle 20, Paket w20_2 (0x47ca70, 0x47fe40): große Funktionen als naked asm 1:1
namespace {
auto* const shift_down_533860 = re::orig<int __cdecl(void*)>(0x533860);
auto* const table_284_not_280_5334a0 = re::orig<int __cdecl(void*, uint32_t)>(0x5334a0);
auto* const table_58cd38_get4 = re::orig<int __cdecl(int)>(0x52b950);
auto* const global_5b7e88_get = re::orig<int __cdecl()>(0x4effd0);
auto* const table_280_not_284_5334d0 = re::orig<int __cdecl(void*, uint32_t)>(0x5334d0);
auto* const send_715_4a7210 = re::orig<int __cdecl()>(0x4a7210);
auto* const sound_play_slot_plain_4f4870 = re::orig<int __cdecl(int, const void*)>(0x4f4870);
auto* const send_72c_4adda0 = re::orig<int __cdecl(int arg)>(0x4adda0);
auto* const dispatch_73e_4ae2c0 = re::orig<int __cdecl()>(0x4ae2c0);
auto* const global_5b82c8_get = re::orig<int __cdecl()>(0x4f0cc0);
auto* const input_dispatch_1718_530d00 = re::orig<int __cdecl(int)>(0x530d00);
auto* const send_b17_via_5b7efc_4f78d0 = re::orig<int __cdecl()>(0x4f78d0);
auto* const send_b16_via_5b7f00_4f59c0 = re::orig<int __cdecl()>(0x4f59c0);
auto* const send_b29_via_5b7efc_4f9f00 = re::orig<int __cdecl()>(0x4f9f00);
auto* const global_5b7f00_get = re::orig<int __cdecl()>(0x4f0070);
auto* const __ftol = re::orig<int __cdecl()>(0x54dd50);
auto* const vec3_cross_53ca10 = re::orig<void* __cdecl(const float* a, const float* b, float* out)>(0x53ca10);
auto* const global_5b7f18_get = re::orig<int __cdecl()>(0x4f0090);
auto* const is_33_36_or_39_3b_4a5730 = re::orig<int __cdecl(int)>(0x4a5730);
auto* const vec_test4_480ca0 =
    re::orig<int __cdecl(void* a, const float* b, const float* c, const float* d, const float* e, const float* f)>(
        0x480ca0);
auto* const always_true = re::orig<int __cdecl()>(0x5383d0);
auto* const slot_by_field40_164_4b03a0 = re::orig<int __cdecl(void*, int)>(0x4b03a0);
auto* const add_slot_block_4b1470 = re::orig<int __cdecl(void*, float*)>(0x4b1470);
auto* const entry_flag20000_check_4f2160 = re::orig<int __cdecl(int)>(0x4f2160);
auto* const in_range_33_36_or_3b_4a5760 = re::orig<int __cdecl(uint32_t x)>(0x4a5760);
}  // namespace

// Tastatureingabe für den Zustand st (erstes Argument, Eingabegerät zweites Argument): Strg/Umschalt/Alt, Tasten über
// table_284_not_280_5334a0/table_280_not_284_5334d0, "Cancel command" (state_reset_47ca20), Moduswechsel mit den
// Meldungen "st_UserInput(...)" über bt_log, Nachrichten 0x934/0x925 an global_5b7e88_get; Sprungtabelle 0x47da7c (2
// Ziele, Bytetabelle 0x47da84 nach st+0x68) als cmp/je-Kette. Rückgabe: EAX wie im Original. x87/Ablauf als naked asm
// 1:1 (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen; abweichend nur DS-Präfix, call über Zeiger und
// Sprungtabelle als cmp/je-Kette).
// FUNCTION: STTA 0x47ca70
__declspec(naked) int __cdecl st_user_input_47ca70(uint32_t* /*st*/, void* /*input*/) {
    __asm {
        sub esp, 0x8
        push ebx
        push ebp
        push esi
        push edi
        call dword ptr [send_122_49ab00]
        mov esi, dword ptr [esp + 0x20]
        mov dword ptr [esp + 0x14], eax
        push esi
        call dword ptr [ctrl_down_533890]
        mov ebp, eax
        push esi
        mov dword ptr [esp + 0x18], ebp
        call dword ptr [shift_down_533860]
        push esi
        mov dword ptr [esp + 0x2c], eax
        call dword ptr [alt_down_5338d0]
        push 0x35
        push esi
        mov ebx, eax
        call dword ptr [table_284_not_280_5334a0]
        mov edi, dword ptr [esp + 0x30]
        add esp, 0x14
        test eax, eax
        jz L_47cb15
        push 0x4
        call dword ptr [table_58cd38_get4]
        add esp, 0x4
        cmp eax, 0x1
        jz L_47cac9
        test byte ptr [edi], 0x40
        jnz L_47cb15
    L_47cac9:
        test byte ptr [edi], 0x2
        jz L_47cada
        call dword ptr [send_11b_49adc0]
        mov ecx, dword ptr [edi]
        and ecx, 0xfffffffd
        jmp L_47caf9
    L_47cada:
        push 0x0
        push 0x56107c
        push 0x124
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [edi]
        add esp, 0x10
        or ecx, 0x2
    L_47caf9:
        test eax, eax
        mov dword ptr [edi], ecx
        jz L_47cb15
        push 0x0
        push eax
        push 0x63b
        call dword ptr [global_5b7ecc_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_47cb15:
        mov eax, dword ptr [edi]
        test ah, 0x2
        jz L_47cb4e
        push 0x1
        push esi
        call dword ptr [table_284_not_280_5334a0]
        add esp, 0x8
        test eax, eax
        jz L_47da73
        push 0x0
        push 0x0
        push 0x934
        call dword ptr [global_5b7e88_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x8
        ret
    L_47cb4e:
        push 0x39
        push esi
        call dword ptr [table_284_not_280_5334a0]
        add esp, 0x8
        test eax, eax
        jz L_47cb7b
        cmp dword ptr [edi + 0x68], 0x1e
        jnz L_47cb7b
        push 0x568fb8
        call dword ptr [bt_log]
        push edi
        call state_reset_47ca20
        add esp, 0x8
        call dword ptr [obj_5b7f08_clear1d14]
    L_47cb7b:
        push 0x1
        push esi
        call dword ptr [table_284_not_280_5334a0]
        add esp, 0x8
        test eax, eax
        jz L_47cbec
        push 0x0
        push 0x0
        push 0x934
        call dword ptr [global_5b7e88_get]
        push eax
        call dword ptr [input_dispatch]
        mov eax, dword ptr [edi + 0x68]
        add esp, 0x10
        add eax, -0x2
        cmp eax, 0x1f
        ja L_47cbd5
        xor ecx, ecx
        mov cl, byte ptr [eax + re_sw_47da84]
        cmp ecx, 0
        je L_47cbbb
        cmp ecx, 1
        je L_47cbd5
        int 3  // Sprungtabelle 0x47da7c (2 Einträge), ecx vorher geprüft
    L_47cbbb:
        push 0x568fb8
        call dword ptr [bt_log]
        push edi
        call state_reset_47ca20
        add esp, 0x8
        call dword ptr [obj_5b7f08_clear1d14]
        jmp L_47cbec
    L_47cbd5:
        push 0x0
        push 0x0
        push 0x925
        call dword ptr [global_5b7e88_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_47cbec:
        push 0x4a
        push esi
        call dword ptr [table_284_not_280_5334a0]
        add esp, 0x8
        test eax, eax
        jz L_47cc01
        mov eax, dword ptr [edi]
        and al, 0x7f
        mov dword ptr [edi], eax
    L_47cc01:
        push 0x4a
        push esi
        call dword ptr [table_280_not_284_5334d0]
        add esp, 0x8
        test eax, eax
        jz L_47cc16
        mov eax, dword ptr [edi]
        or al, 0x80
        mov dword ptr [edi], eax
    L_47cc16:
        push 0x4e
        push esi
        call dword ptr [table_284_not_280_5334a0]
        add esp, 0x8
        test eax, eax
        jz L_47cc2c
        mov eax, dword ptr [edi]
        and ah, 0xfe
        mov dword ptr [edi], eax
    L_47cc2c:
        push 0x4e
        push esi
        call dword ptr [table_280_not_284_5334d0]
        add esp, 0x8
        test eax, eax
        jz L_47cc42
        mov eax, dword ptr [edi]
        or ah, 0x1
        mov dword ptr [edi], eax
    L_47cc42:
        mov eax, dword ptr [edi + 0x50]
        cmp eax, 0xf
        jz L_47da73
        cmp eax, 0x10
        jz L_47da73
        push 0xf
        push esi
        call dword ptr [table_284_not_280_5334a0]
        add esp, 0x8
        test eax, eax
        jz L_47cc6b
        call dword ptr [send_715_4a7210]
    L_47cc6b:
        push 0x39
        push esi
        call dword ptr [table_284_not_280_5334a0]
        add esp, 0x8
        test eax, eax
        jz L_47cc91
        push 0x0
        push 0x0
        push 0x62c
        call dword ptr [global_5b7ecc_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_47cc91:
        push 0x9c
        push esi
        call dword ptr [table_284_not_280_5334a0]
        add esp, 0x8
        test eax, eax
        jz L_47ccba
        push 0x0
        push 0x0
        push 0x62d
        call dword ptr [global_5b7ecc_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_47ccba:
        push 0x4a
        push esi
        call dword ptr [table_280_not_284_5334d0]
        add esp, 0x8
        test eax, eax
        jz L_47cce0
        push 0x0
        push 0x0
        push 0x62e
        call dword ptr [global_5b7ecc_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_47cce0:
        push 0x4e
        push esi
        call dword ptr [table_280_not_284_5334d0]
        add esp, 0x8
        test eax, eax
        jz L_47cd06
        push 0x0
        push 0x0
        push 0x62f
        call dword ptr [global_5b7ecc_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_47cd06:
        push esi
        call dword ptr [shift_down_533860]
        add esp, 0x4
        test eax, eax
        push 0x0
        jz L_47cd19
        push 0x1
        jmp L_47cd1b
    L_47cd19:
        push 0x0
    L_47cd1b:
        push 0x630
        call dword ptr [global_5b7ecc_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        push 0x4f
        push esi
        call dword ptr [table_280_not_284_5334d0]
        add esp, 0x8
        test eax, eax
        jz L_47cd54
        push 0x0
        push 0x1
        push 0x631
        call dword ptr [global_5b7ecc_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_47cd54:
        push 0x50
        push esi
        call dword ptr [table_280_not_284_5334d0]
        add esp, 0x8
        test eax, eax
        jz L_47cd7a
        push 0x0
        push 0x2
        push 0x631
        call dword ptr [global_5b7ecc_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_47cd7a:
        push 0x51
        push esi
        call dword ptr [table_280_not_284_5334d0]
        add esp, 0x8
        test eax, eax
        jz L_47cda0
        push 0x0
        push 0x3
        push 0x631
        call dword ptr [global_5b7ecc_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_47cda0:
        push 0x4b
        push esi
        call dword ptr [table_280_not_284_5334d0]
        add esp, 0x8
        test eax, eax
        jz L_47cdc6
        push 0x0
        push 0x4
        push 0x631
        call dword ptr [global_5b7ecc_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_47cdc6:
        push 0x4c
        push esi
        call dword ptr [table_280_not_284_5334d0]
        add esp, 0x8
        test eax, eax
        jz L_47cdec
        push 0x0
        push 0x5
        push 0x631
        call dword ptr [global_5b7ecc_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_47cdec:
        push 0x4d
        push esi
        call dword ptr [table_280_not_284_5334d0]
        add esp, 0x8
        test eax, eax
        jz L_47ce12
        push 0x0
        push 0x6
        push 0x631
        call dword ptr [global_5b7ecc_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_47ce12:
        push 0x47
        push esi
        call dword ptr [table_280_not_284_5334d0]
        add esp, 0x8
        test eax, eax
        jz L_47ce38
        push 0x0
        push 0x7
        push 0x631
        call dword ptr [global_5b7ecc_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_47ce38:
        push 0x48
        push esi
        call dword ptr [table_280_not_284_5334d0]
        add esp, 0x8
        test eax, eax
        jz L_47ce5e
        push 0x0
        push 0x8
        push 0x631
        call dword ptr [global_5b7ecc_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_47ce5e:
        push 0x49
        push esi
        call dword ptr [table_280_not_284_5334d0]
        add esp, 0x8
        test eax, eax
        jz L_47ce84
        push 0x0
        push 0x9
        push 0x631
        call dword ptr [global_5b7ecc_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_47ce84:
        push 0x1e
        push esi
        call dword ptr [table_284_not_280_5334a0]
        add esp, 0x8
        test eax, eax
        jz L_47ced6
        cmp ebp, 0x1
        jnz L_47ceb7
        push 0xd
        push 0x0
        push 0x727
        call dword ptr [global_5b7f08_thunk_4a71c0]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x8
        ret
    L_47ceb7:
        push 0x2
        push 0x1
        push 0x727
        call dword ptr [global_5b7f08_thunk_4a71c0]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x8
        ret
    L_47ced6:
        push 0x30
        push esi
        call dword ptr [table_284_not_280_5334a0]
        add esp, 0x8
        test eax, eax
        jz L_47cf04
        push 0xa
        push 0x1
        push 0x727
        call dword ptr [global_5b7f08_thunk_4a71c0]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x8
        ret
    L_47cf04:
        push 0x20
        push esi
        call dword ptr [table_284_not_280_5334a0]
        add esp, 0x8
        test eax, eax
        jz L_47cf32
        push 0x9
        push 0x0
        push 0x727
        call dword ptr [global_5b7f08_thunk_4a71c0]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x8
        ret
    L_47cf32:
        push 0x12
        push esi
        call dword ptr [table_284_not_280_5334a0]
        add esp, 0x8
        test eax, eax
        jz L_47cf84
        cmp ebp, 0x1
        jnz L_47cf65
        push 0x2
        push 0x0
        push 0x727
        call dword ptr [global_5b7f08_thunk_4a71c0]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x8
        ret
    L_47cf65:
        push 0xe
        push 0x0
        push 0x727
        call dword ptr [global_5b7f08_thunk_4a71c0]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x8
        ret
    L_47cf84:
        push 0x21
        push esi
        call dword ptr [table_284_not_280_5334a0]
        add esp, 0x8
        test eax, eax
        jz L_47cfb2
        push 0x10
        push 0x0
        push 0x727
        call dword ptr [global_5b7f08_thunk_4a71c0]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x8
        ret
    L_47cfb2:
        push 0x22
        push esi
        call dword ptr [table_284_not_280_5334a0]
        add esp, 0x8
        test eax, eax
        jz L_47d003
        cmp ebp, 0x1
        jnz L_47cfe4
        push 0x3
        push ebp
        push 0x727
        call dword ptr [global_5b7f08_thunk_4a71c0]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x8
        ret
    L_47cfe4:
        push 0x4
        push 0x1
        push 0x727
        call dword ptr [global_5b7f08_thunk_4a71c0]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x8
        ret
    L_47d003:
        push 0x23
        push esi
        call dword ptr [table_284_not_280_5334a0]
        add esp, 0x8
        test eax, eax
        jz L_47d06c
        cmp ebp, 0x1
        jnz L_47d036
        push 0x7
        push 0x0
        push 0x727
        call dword ptr [global_5b7f08_thunk_4a71c0]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x8
        ret
    L_47d036:
        push 0x0
        push 0x0
        push 0x727
        call dword ptr [global_5b7f08_thunk_4a71c0]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        push 0x1
        push 0x0
        push 0x727
        call dword ptr [global_5b7f08_thunk_4a71c0]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x8
        ret
    L_47d06c:
        push 0x17
        push esi
        call dword ptr [table_284_not_280_5334a0]
        add esp, 0x8
        test eax, eax
        jz L_47d09a
        push 0x5
        push 0x1
        push 0x727
        call dword ptr [global_5b7f08_thunk_4a71c0]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x8
        ret
    L_47d09a:
        push 0x24
        push esi
        call dword ptr [table_284_not_280_5334a0]
        add esp, 0x8
        test eax, eax
        jz L_47d0df
        push 0xa
        push 0x0
        push 0x727
        call dword ptr [global_5b7f08_thunk_4a71c0]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        push 0x5
        push 0x0
        push 0x727
        call dword ptr [global_5b7f08_thunk_4a71c0]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x8
        ret
    L_47d0df:
        push 0x25
        push esi
        call dword ptr [table_284_not_280_5334a0]
        add esp, 0x8
        test eax, eax
        jz L_47d10d
        push 0x3
        push 0x0
        push 0x727
        call dword ptr [global_5b7f08_thunk_4a71c0]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x8
        ret
    L_47d10d:
        push 0x26
        push esi
        call dword ptr [table_284_not_280_5334a0]
        add esp, 0x8
        test eax, eax
        jz L_47d13b
        push 0x6
        push 0x0
        push 0x727
        call dword ptr [global_5b7f08_thunk_4a71c0]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x8
        ret
    L_47d13b:
        push 0x32
        push esi
        call dword ptr [table_284_not_280_5334a0]
        add esp, 0x8
        test eax, eax
        jz L_47d169
        push 0x0
        push 0x1
        push 0x727
        call dword ptr [global_5b7f08_thunk_4a71c0]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x8
        ret
    L_47d169:
        push 0x31
        push esi
        call dword ptr [table_284_not_280_5334a0]
        add esp, 0x8
        test eax, eax
        jz L_47d197
        push 0x8
        push 0x0
        push 0x727
        call dword ptr [global_5b7f08_thunk_4a71c0]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x8
        ret
    L_47d197:
        push 0x18
        push esi
        call dword ptr [table_284_not_280_5334a0]
        add esp, 0x8
        test eax, eax
        jz L_47d1c1
        push 0x0
        push 0x3b
        call dword ptr [sound_play_slot_plain_4f4870]
        push 0x1
        call dword ptr [send_72c_4adda0]
        add esp, 0xc
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x8
        ret
    L_47d1c1:
        push 0x19
        push esi
        call dword ptr [table_284_not_280_5334a0]
        add esp, 0x8
        test eax, eax
        jz L_47d212
        cmp ebp, 0x1
        jnz L_47d1f3
        push 0x8
        push ebp
        push 0x727
        call dword ptr [global_5b7f08_thunk_4a71c0]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x8
        ret
    L_47d1f3:
        push 0x6
        push 0x1
        push 0x727
        call dword ptr [global_5b7f08_thunk_4a71c0]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x8
        ret
    L_47d212:
        push 0x10
        push esi
        call dword ptr [table_284_not_280_5334a0]
        add esp, 0x8
        test eax, eax
        jz L_47d257
        push 0xb
        push 0x0
        push 0x727
        call dword ptr [global_5b7f08_thunk_4a71c0]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        push 0x4
        push 0x0
        push 0x727
        call dword ptr [global_5b7f08_thunk_4a71c0]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x8
        ret
    L_47d257:
        push 0x13
        push esi
        call dword ptr [table_284_not_280_5334a0]
        add esp, 0x8
        test eax, eax
        jz L_47d2cc
        cmp ebp, 0x1
        jnz L_47d28a
        push 0xc
        push 0x0
        push 0x727
        call dword ptr [global_5b7f08_thunk_4a71c0]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x8
        ret
    L_47d28a:
        cmp ebx, 0x1
        jnz L_47d2ad
        push 0xb
        push ebx
        push 0x727
        call dword ptr [global_5b7f08_thunk_4a71c0]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x8
        ret
    L_47d2ad:
        push 0x9
        push 0x1
        push 0x727
        call dword ptr [global_5b7f08_thunk_4a71c0]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x8
        ret
    L_47d2cc:
        push 0x1f
        push esi
        call dword ptr [table_284_not_280_5334a0]
        add esp, 0x8
        test eax, eax
        jz L_47d2fa
        push 0x1
        push 0x1
        push 0x727
        call dword ptr [global_5b7f08_thunk_4a71c0]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x8
        ret
    L_47d2fa:
        push 0x16
        push esi
        call dword ptr [table_284_not_280_5334a0]
        add esp, 0x8
        test eax, eax
        jz L_47d328
        push 0x7
        push 0x1
        push 0x727
        call dword ptr [global_5b7f08_thunk_4a71c0]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x8
        ret
    L_47d328:
        push 0x11
        push esi
        call dword ptr [table_284_not_280_5334a0]
        add esp, 0x8
        test eax, eax
        jz L_47d344
        call dword ptr [dispatch_73e_4ae2c0]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x8
        ret
    L_47d344:
        push 0x15
        push esi
        call dword ptr [table_284_not_280_5334a0]
        add esp, 0x8
        test eax, eax
        jz L_47d372
        push 0xf
        push 0x0
        push 0x727
        call dword ptr [global_5b7f08_thunk_4a71c0]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x8
        ret
    L_47d372:
        push 0x2
        push esi
        call dword ptr [table_284_not_280_5334a0]
        add esp, 0x8
        test eax, eax
        jz L_47d3d3
        cmp ebx, 0x1
        jnz L_47d3a4
        push 0x0
        push ebx
        push 0x71c
        call dword ptr [global_5b7f08_thunk_4a71c0]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x8
        ret
    L_47d3a4:
        cmp ebp, 0x1
        jnz L_47d3b1
        push 0x0
        push ebp
        jmp L_47d6c1
    L_47d3b1:
        mov edx, dword ptr [esp + 0x20]
        push edx
        push 0x1
        push 0x71a
        call dword ptr [global_5b7f08_thunk_4a71c0]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x8
        ret
    L_47d3d3:
        push 0x3
        push esi
        call dword ptr [table_284_not_280_5334a0]
        add esp, 0x8
        test eax, eax
        jz L_47d436
        cmp ebx, 0x1
        jnz L_47d406
        push 0x0
        push 0x2
        push 0x71c
        call dword ptr [global_5b7f08_thunk_4a71c0]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x8
        ret
    L_47d406:
        cmp ebp, 0x1
        jnz L_47d414
        push 0x0
        push 0x2
        jmp L_47d6c1
    L_47d414:
        mov eax, dword ptr [esp + 0x20]
        push eax
        push 0x2
        push 0x71a
        call dword ptr [global_5b7f08_thunk_4a71c0]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x8
        ret
    L_47d436:
        push 0x4
        push esi
        call dword ptr [table_284_not_280_5334a0]
        add esp, 0x8
        test eax, eax
        jz L_47d499
        cmp ebx, 0x1
        jnz L_47d469
        push 0x0
        push 0x3
        push 0x71c
        call dword ptr [global_5b7f08_thunk_4a71c0]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x8
        ret
    L_47d469:
        cmp ebp, 0x1
        jnz L_47d477
        push 0x0
        push 0x3
        jmp L_47d6c1
    L_47d477:
        mov ecx, dword ptr [esp + 0x20]
        push ecx
        push 0x3
        push 0x71a
        call dword ptr [global_5b7f08_thunk_4a71c0]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x8
        ret
    L_47d499:
        push 0x5
        push esi
        call dword ptr [table_284_not_280_5334a0]
        add esp, 0x8
        test eax, eax
        jz L_47d4fc
        cmp ebx, 0x1
        jnz L_47d4cc
        push 0x0
        push 0x4
        push 0x71c
        call dword ptr [global_5b7f08_thunk_4a71c0]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x8
        ret
    L_47d4cc:
        cmp ebp, 0x1
        jnz L_47d4da
        push 0x0
        push 0x4
        jmp L_47d6c1
    L_47d4da:
        mov edx, dword ptr [esp + 0x20]
        push edx
        push 0x4
        push 0x71a
        call dword ptr [global_5b7f08_thunk_4a71c0]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x8
        ret
    L_47d4fc:
        push 0x6
        push esi
        call dword ptr [table_284_not_280_5334a0]
        add esp, 0x8
        test eax, eax
        jz L_47d55f
        cmp ebx, 0x1
        jnz L_47d52f
        push 0x0
        push 0x5
        push 0x71c
        call dword ptr [global_5b7f08_thunk_4a71c0]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x8
        ret
    L_47d52f:
        cmp ebp, 0x1
        jnz L_47d53d
        push 0x0
        push 0x5
        jmp L_47d6c1
    L_47d53d:
        mov eax, dword ptr [esp + 0x20]
        push eax
        push 0x5
        push 0x71a
        call dword ptr [global_5b7f08_thunk_4a71c0]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x8
        ret
    L_47d55f:
        push 0x7
        push esi
        call dword ptr [table_284_not_280_5334a0]
        add esp, 0x8
        test eax, eax
        jz L_47d5c2
        cmp ebx, 0x1
        jnz L_47d592
        push 0x0
        push 0x6
        push 0x71c
        call dword ptr [global_5b7f08_thunk_4a71c0]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x8
        ret
    L_47d592:
        cmp ebp, 0x1
        jnz L_47d5a0
        push 0x0
        push 0x6
        jmp L_47d6c1
    L_47d5a0:
        mov ecx, dword ptr [esp + 0x20]
        push ecx
        push 0x6
        push 0x71a
        call dword ptr [global_5b7f08_thunk_4a71c0]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x8
        ret
    L_47d5c2:
        push 0x8
        push esi
        call dword ptr [table_284_not_280_5334a0]
        add esp, 0x8
        test eax, eax
        jz L_47d625
        cmp ebx, 0x1
        jnz L_47d5f5
        push 0x0
        push 0x7
        push 0x71c
        call dword ptr [global_5b7f08_thunk_4a71c0]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x8
        ret
    L_47d5f5:
        cmp ebp, 0x1
        jnz L_47d603
        push 0x0
        push 0x7
        jmp L_47d6c1
    L_47d603:
        mov edx, dword ptr [esp + 0x20]
        push edx
        push 0x7
        push 0x71a
        call dword ptr [global_5b7f08_thunk_4a71c0]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x8
        ret
    L_47d625:
        push 0x9
        push esi
        call dword ptr [table_284_not_280_5334a0]
        add esp, 0x8
        test eax, eax
        jz L_47d685
        cmp ebx, 0x1
        jnz L_47d658
        push 0x0
        push 0x8
        push 0x71c
        call dword ptr [global_5b7f08_thunk_4a71c0]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x8
        ret
    L_47d658:
        cmp ebp, 0x1
        jnz L_47d663
        push 0x0
        push 0x8
        jmp L_47d6c1
    L_47d663:
        mov eax, dword ptr [esp + 0x20]
        push eax
        push 0x8
        push 0x71a
        call dword ptr [global_5b7f08_thunk_4a71c0]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x8
        ret
    L_47d685:
        push 0xa
        push esi
        call dword ptr [table_284_not_280_5334a0]
        add esp, 0x8
        test eax, eax
        jz L_47d6ea
        cmp ebx, 0x1
        jnz L_47d6b8
        push 0x0
        push 0x9
        push 0x71c
        call dword ptr [global_5b7f08_thunk_4a71c0]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x8
        ret
    L_47d6b8:
        cmp ebp, 0x1
        jnz L_47d6dc
        push 0x0
        push 0x9
    L_47d6c1:
        push 0x71b
    L_47d6c6:
        call dword ptr [global_5b7f08_thunk_4a71c0]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x8
        ret
    L_47d6dc:
        mov ecx, dword ptr [esp + 0x20]
        push ecx
        push 0x9
        push 0x71a
        jmp L_47d6c6
    L_47d6ea:
        push 0x3b
        push esi
        call dword ptr [table_284_not_280_5334a0]
        add esp, 0x8
        test eax, eax
        jz L_47d704
        push 0x0
        push 0x0
        push 0x731
        jmp L_47d6c6
    L_47d704:
        push 0x3c
        push esi
        call dword ptr [table_284_not_280_5334a0]
        add esp, 0x8
        test eax, eax
        jz L_47d71e
        push 0x0
        push 0x1
        push 0x731
        jmp L_47d6c6
    L_47d71e:
        push 0x3d
        push esi
        call dword ptr [table_284_not_280_5334a0]
        add esp, 0x8
        test eax, eax
        jz L_47d738
        push 0x0
        push 0x2
        push 0x731
        jmp L_47d6c6
    L_47d738:
        push 0x3e
        push esi
        call dword ptr [table_284_not_280_5334a0]
        add esp, 0x8
        test eax, eax
        jz L_47d755
        push 0x0
        push 0x3
        push 0x731
        jmp L_47d6c6
    L_47d755:
        push 0x3f
        push esi
        call dword ptr [table_284_not_280_5334a0]
        add esp, 0x8
        test eax, eax
        jz L_47d772
        push 0x0
        push 0x4
        push 0x731
        jmp L_47d6c6
    L_47d772:
        push 0x40
        push esi
        call dword ptr [table_284_not_280_5334a0]
        add esp, 0x8
        test eax, eax
        jz L_47d78f
        push 0x0
        push 0x5
        push 0x731
        jmp L_47d6c6
    L_47d78f:
        push 0x41
        push esi
        call dword ptr [table_284_not_280_5334a0]
        add esp, 0x8
        test eax, eax
        jz L_47d7ac
        push 0x0
        push 0x6
        push 0x731
        jmp L_47d6c6
    L_47d7ac:
        push 0x42
        push esi
        call dword ptr [table_284_not_280_5334a0]
        add esp, 0x8
        test eax, eax
        jz L_47d7c9
        push 0x0
        push 0x7
        push 0x731
        jmp L_47d6c6
    L_47d7c9:
        push 0x29
        push esi
        call dword ptr [table_284_not_280_5334a0]
        add esp, 0x8
        test eax, eax
        jz L_47d7e6
        push 0x0
        push 0x0
        push 0x725
        jmp L_47d6c6
    L_47d7e6:
        push 0x2f
        push esi
        call dword ptr [table_284_not_280_5334a0]
        add esp, 0x8
        test eax, eax
        jz L_47d803
        push 0x0
        push 0x0
        push 0x728
        jmp L_47d6c6
    L_47d803:
        push 0x2e
        push esi
        call dword ptr [table_284_not_280_5334a0]
        add esp, 0x8
        test eax, eax
        jz L_47d820
        push 0x0
        push 0x1
        push 0x728
        jmp L_47d6c6
    L_47d820:
        push 0x2d
        push esi
        call dword ptr [table_284_not_280_5334a0]
        add esp, 0x8
        test eax, eax
        jz L_47d83d
        push 0x0
        push 0x2
        push 0x728
        jmp L_47d6c6
    L_47d83d:
        push 0x2c
        push esi
        call dword ptr [table_284_not_280_5334a0]
        add esp, 0x8
        test eax, eax
        jz L_47d85a
        push 0x0
        push 0x3
        push 0x728
        jmp L_47d6c6
    L_47d85a:
        push 0x44
        push esi
        call dword ptr [table_284_not_280_5334a0]
        add esp, 0x8
        test eax, eax
        jz L_47d955
        call dword ptr [global_5b82c8_get]
        push eax
        call dword ptr [input_dispatch_1718_530d00]
        add esp, 0x4
        cmp eax, 0x1
        jz L_47d955
        test byte ptr [edi + 0x5c], 0x40
        jnz L_47d955
        call dword ptr [send_b17_via_5b7efc_4f78d0]
        mov edi, eax
        call dword ptr [send_b16_via_5b7f00_4f59c0]
        mov ebx, eax
        call dword ptr [send_b29_via_5b7efc_4f9f00]
        push 0x0
        push 0x3b
        mov ebp, eax
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        test edi, edi
        jnz L_47d8e1
        test ebx, ebx
        jnz L_47d8be
        push 0x568f9c
        jmp L_47d92b
    L_47d8be:
        push 0x568f80
        call dword ptr [bt_log]
        call dword ptr [send_b14_via_5b7f00_4f5980]
        mov eax, dword ptr [esp + 0x20]
        push 0x1
        or dword ptr [eax + 0x5c], 0x20
        call dword ptr [send_b2a_via_5b7efc_4f78b0]
        add esp, 0x8
        jmp L_47d942
    L_47d8e1:
        test ebx, ebx
        jz L_47d8f7
        push 0x568f64
        call dword ptr [bt_log]
        add esp, 0x4
        call dword ptr [send_b14_via_5b7f00_4f5980]
    L_47d8f7:
        test ebp, ebp
        jz L_47d926
        push 0x568f48
        call dword ptr [bt_log]
        add esp, 0x4
        call dword ptr [send_b14_via_5b7efc_4f7870]
        push 0x0
        push 0x1
        push 0xb13
        call dword ptr [global_5b7f00_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_47d942
    L_47d926:
        push 0x568f2c
    L_47d92b:
        call dword ptr [bt_log]
        push 0x0
        call dword ptr [send_b2a_via_5b7efc_4f78b0]
        mov eax, dword ptr [esp + 0x24]
        add esp, 0x8
        and dword ptr [eax + 0x5c], 0xffffffdf
    L_47d942:
        mov eax, dword ptr [esp + 0x1c]
        mov ebp, dword ptr [esp + 0x10]
        mov edi, eax
        mov ecx, dword ptr [eax + 0x5c]
        or cl, 0x80
        mov dword ptr [eax + 0x5c], ecx
    L_47d955:
        push 0x43
        push esi
        call dword ptr [table_284_not_280_5334a0]
        add esp, 0x8
        test eax, eax
        jz L_47d972
        push 0x1
        push 0x1
        push 0x732
        jmp L_47d6c6
    L_47d972:
        push 0x57
        push esi
        call dword ptr [table_284_not_280_5334a0]
        add esp, 0x8
        test eax, eax
        jz L_47d9a4
        push 0x0
        push 0x3b
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        push 0x0
        push 0x1
        push 0x734
        call dword ptr [global_5b7f08_thunk_4a71c0]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_47d9a4:
        push 0xd2
        push esi
        call dword ptr [table_284_not_280_5334a0]
        add esp, 0x8
        test eax, eax
        jz L_47d9c0
        cmp ebp, 0x1
        jnz L_47d9c0
        call name_easter_egg_47c840
    L_47d9c0:
        mov ebx, dword ptr [esp + 0x14]
        xor eax, eax
        cmp ebx, eax
        jz L_47da73
        mov dword ptr [ebx + 0x84], eax
        mov dword ptr [ebx + 0x88], eax
        test byte ptr [edi], 0x2
        jz L_47da73
        push 0xc8
        push esi
        call dword ptr [table280_bit7_533480]
        add esp, 0x8
        test eax, eax
        jz L_47da07
        fld dword ptr [ebx + 0x84]
        fsub dword ptr ds:[0x55c30c]
        fstp dword ptr [ebx + 0x84]
    L_47da07:
        push 0xd0
        push esi
        call dword ptr [table280_bit7_533480]
        add esp, 0x8
        test eax, eax
        jz L_47da2b
        fld dword ptr [ebx + 0x84]
        fadd dword ptr ds:[0x55c30c]
        fstp dword ptr [ebx + 0x84]
    L_47da2b:
        push 0xcb
        push esi
        call dword ptr [table280_bit7_533480]
        add esp, 0x8
        test eax, eax
        jz L_47da4f
        fld dword ptr [ebx + 0x88]
        fsub dword ptr ds:[0x55c30c]
        fstp dword ptr [ebx + 0x88]
    L_47da4f:
        push 0xcd
        push esi
        call dword ptr [table280_bit7_533480]
        add esp, 0x8
        test eax, eax
        jz L_47da73
        fld dword ptr [ebx + 0x88]
        fadd dword ptr ds:[0x55c30c]
        fstp dword ptr [ebx + 0x88]
    L_47da73:
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x8
        ret
    }
}
RE_HOOK(0x47ca70, st_user_input_47ca70, "83 ec 08 53 55 56 57");

// Auswahl über ein großes Bildschirmrechteck (Aufrufer screen_rect_update_47f090, Fläche größer als g_scale_55c568):
// die vier Ecken aus fields_select_47f1a0 über vec3_from_screen_47fac0 (zweites Argument wird durchgereicht) in
// Strahlen, Seitenebenen per vec3_cross_53ca10/vec3_normalize_53ca50, Objekte der Liste mit vec_test4_480ca0 prüfen;
// bei p+0x68 in 8..10 oder 0x11 Ziel nach Modus (Sprungtabelle 0x480bfc, 5 Ziele, Bytetabelle 0x480c10, als
// cmp/je-Kette), sonst bis zu 50 Objekte auswählen (Nachrichten 0x11e/0x11f/0x120, Strg ergänzt). Rückgabe: EAX wie im
// Original. x87/Ablauf als naked asm 1:1 (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen; abweichend
// nur DS-Präfix, call über Zeiger und Sprungtabelle als cmp/je-Kette).
// FUNCTION: STTA 0x47fe40
__declspec(naked) void* __cdecl screen_rect_select_47fe40(void* /*p*/, void* /*arg2*/) {
    __asm {
        sub esp, 0x1e4
        push ebx
        push ebp
        push esi
        lea eax, dword ptr [esp + 0x5c]
        push edi
        mov edi, dword ptr [esp + 0x1f8]
        lea ecx, dword ptr [esp + 0x68]
        push eax
        push ecx
        push edi
        call fields_select_47f1a0
        mov edx, dword ptr [esp + 0x6c]
        mov eax, dword ptr [esp + 0x78]
        mov ecx, dword ptr [esp + 0x74]
        mov dword ptr [esp + 0x28], edx
        mov edx, dword ptr [esp + 0x70]
        mov dword ptr [esp + 0x2c], eax
        mov dword ptr [esp + 0x1c], ecx
        mov dword ptr [esp + 0x20], edx
        call dword ptr [global_5b7e94_get]
        push eax
        call dword ptr [view_vfunc_64_call_535150]
        mov esi, dword ptr [esp + 0x20c]
        lea eax, dword ptr [esp + 0x8c]
        fld dword ptr [esp + 0x7c]
        push esi
        push eax
        call dword ptr [__ftol]
        fld dword ptr [esp + 0x80]
        push eax
        call dword ptr [__ftol]
        push eax
        call vec3_from_screen_47fac0
        fld dword ptr [esp + 0x40]
        lea ecx, dword ptr [esp + 0xa8]
        push esi
        push ecx
        call dword ptr [__ftol]
        fld dword ptr [esp + 0x44]
        push eax
        call dword ptr [__ftol]
        push eax
        call vec3_from_screen_47fac0
        fld dword ptr [esp + 0x94]
        lea edx, dword ptr [esp + 0xa0]
        push esi
        push edx
        call dword ptr [__ftol]
        fld dword ptr [esp + 0x98]
        push eax
        call dword ptr [__ftol]
        push eax
        call vec3_from_screen_47fac0
        fld dword ptr [esp + 0x54]
        add esp, 0x40
        lea eax, dword ptr [esp + 0x94]
        push esi
        push eax
        call dword ptr [__ftol]
        fld dword ptr [esp + 0x18]
        push eax
        call dword ptr [__ftol]
        push eax
        call vec3_from_screen_47fac0
        lea ecx, dword ptr [esp + 0x58]
        lea edx, dword ptr [esp + 0x98]
        push ecx
        lea eax, dword ptr [esp + 0x90]
        push edx
        push eax
        call dword ptr [vec3_cross_53ca10]
        lea ecx, dword ptr [esp + 0x4c]
        lea edx, dword ptr [esp + 0x8c]
        push ecx
        lea eax, dword ptr [esp + 0xa8]
        push edx
        push eax
        call dword ptr [vec3_cross_53ca10]
        lea ecx, dword ptr [esp + 0x64]
        lea edx, dword ptr [esp + 0xbc]
        push ecx
        lea eax, dword ptr [esp + 0x9c]
        push edx
        push eax
        call dword ptr [vec3_cross_53ca10]
        lea ecx, dword ptr [esp + 0x88]
        lea edx, dword ptr [esp + 0xb0]
        push ecx
        lea eax, dword ptr [esp + 0xcc]
        push edx
        push eax
        call dword ptr [vec3_cross_53ca10]
        add esp, 0x40
        lea ecx, dword ptr [esp + 0x48]
        push ecx
        call dword ptr [vec3_normalize_53ca50]
        lea edx, dword ptr [esp + 0x34]
        fstp st
        push edx
        call dword ptr [vec3_normalize_53ca50]
        lea eax, dword ptr [esp + 0x44]
        fstp st
        push eax
        call dword ptr [vec3_normalize_53ca50]
        lea ecx, dword ptr [esp + 0x60]
        fstp st
        push ecx
        call dword ptr [vec3_normalize_53ca50]
        mov eax, dword ptr [edi + 0x50]
        add esp, 0x10
        cmp eax, 0x2
        fstp st
        jz L_47ffe1
        cmp eax, 0x6
        jz L_47ffe1
        test byte ptr [edi], 0x2
        jnz L_47ffe1
        call dword ptr [send_11b_49adc0]
        jmp L_47fffb
    L_47ffe1:
        push 0x0
        push 0x56107c
        push 0x124
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_47fffb:
        mov esi, eax
        test esi, esi
        jz L_480bd0
        call dword ptr [global_5b7f18_get]
        add esi, 0xc
        add eax, 0x18
        push esi
        mov dword ptr [esp + 0x2c], eax
        mov dword ptr [esp + 0x30], esi
        call dword ptr [list_first]
        mov esi, eax
        mov eax, dword ptr [edi + 0x68]
        add esp, 0x4
        cmp eax, 0x8
        jc L_480319
        cmp eax, 0xa
        jbe L_48003d
        cmp eax, 0x11
        jnz L_480319
    L_48003d:
        xor ebx, ebx
        mov ebp, 0xffffff9c
        test esi, esi
        jz L_4807ce
    L_48004c:
        mov eax, dword ptr [esi + 0xcc]
        test eax, eax
        jz L_4802cb
        push 0x0
        push 0x0
        push 0x24f
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        cmp eax, 0x1
        jnz L_4802cb
        mov eax, dword ptr [esi + 0x18]
        test eax, 0x400000
        jz L_4802cb
        test eax, 0x10000000
        jz L_4802cb
        mov edx, dword ptr [esi + 0x1c]
        push edx
        call dword ptr [is_33_36_or_39_3b_4a5730]
        add esp, 0x4
        test eax, eax
        jnz L_4802cb
        test dword ptr [esi + 0x18], 0x1000000
        jnz L_4802cb
        mov eax, dword ptr [esp + 0x28]
        lea ecx, dword ptr [esp + 0x54]
        push eax
        lea edx, dword ptr [esp + 0x40]
        push ecx
        lea eax, dword ptr [esp + 0x38]
        push edx
        lea ecx, dword ptr [esp + 0x54]
        push eax
        push ecx
        push esi
        call dword ptr [vec_test4_480ca0]
        add esp, 0x18
        cmp eax, 0x1
        jnz L_4802cb
        mov eax, dword ptr [esp + 0x1f8]
        lea edx, dword ptr [esi + 0x20]
        push edx
        push eax
        call dword ptr [always_true]
        add esp, 0x8
        test eax, eax
        jz L_4802cb
        mov ecx, dword ptr [esp + 0x1f8]
        mov eax, dword ptr [ecx + 0x68]
        add eax, -0x8
        cmp eax, 0x9
        ja L_4802cb
        xor edx, edx
        mov dl, byte ptr [eax + re_sw_480c10]
        cmp edx, 0
        je L_48028a
        cmp edx, 1
        je L_48011b
        cmp edx, 2
        je L_4801b0
        cmp edx, 3
        je L_480245
        cmp edx, 4
        je L_4802cb
        int 3  // Sprungtabelle 0x480bfc (5 Einträge), edx vorher geprüft
    L_48011b:
        fld dword ptr [esi + 0x84]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jnz L_4802cb
        mov eax, dword ptr [esi + 0x10]
        push eax
        call dword ptr [global_5b7e90_field_94_4f0290]
        push eax
        call dword ptr [slot_by_field40_164_4b03a0]
        mov edi, eax
        add esp, 0x8
        test edi, edi
        jz L_4802cb
        lea ecx, dword ptr [esp + 0xa0]
        push ecx
        push edi
        call dword ptr [add_slot_block_4b1470]
        fld dword ptr [esi + 0x84]
        fdiv dword ptr [esp + 0xb4]
        add esp, 0x8
        fcom dword ptr ds:[0x55c30c]
        fnstsw ax
        test ah, 0x1
        jz L_4802c9
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jnz L_4802cb
        mov edx, dword ptr [edi + 0x40]
        lea eax, dword ptr [esp + 0x1c]
        push eax
        push 0x1
        push 0x270
        mov ebx, esi
        mov dword ptr [esp + 0x28], edx
        call dword ptr [send_125_49ab80]
        add esp, 0xc
        jmp L_4802cb
    L_4801b0:
        fld dword ptr [esi + 0x80]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jnz L_4802cb
        mov ecx, dword ptr [esi + 0x10]
        push ecx
        call dword ptr [global_5b7e90_field_94_4f0290]
        push eax
        call dword ptr [slot_by_field40_164_4b03a0]
        mov edi, eax
        add esp, 0x8
        test edi, edi
        jz L_4802cb
        lea edx, dword ptr [esp + 0xbc]
        push edx
        push edi
        call dword ptr [add_slot_block_4b1470]
        fld dword ptr [esi + 0x80]
        fdiv dword ptr [esp + 0xdc]
        add esp, 0x8
        fcom dword ptr ds:[0x55c30c]
        fnstsw ax
        test ah, 0x1
        jz L_4802c9
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jnz L_4802cb
        mov eax, dword ptr [edi + 0x40]
        lea ecx, dword ptr [esp + 0x10]
        push ecx
        push 0x1
        push 0x271
        mov ebx, esi
        mov dword ptr [esp + 0x1c], eax
        call dword ptr [send_125_49ab80]
        add esp, 0xc
        jmp L_4802cb
    L_480245:
        mov edx, dword ptr [esi + 0xcc]
        push 0x0
        push 0x0
        push 0x21c
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
        test eax, eax
        jz L_4802cb
        mov eax, dword ptr [esi + 0x10]
        push eax
        call dword ptr [global_5b7e90_field_94_4f0290]
        push eax
        call dword ptr [slot_by_field40_164_4b03a0]
        add esp, 0x8
        test eax, eax
        jz L_4802cb
        test byte ptr [eax + 0x44], 0x28
        jnz L_4802cb
        mov eax, dword ptr [eax + 0x54]
        cmp eax, ebp
        jle L_4802cb
        mov ebx, esi
        mov ebp, eax
        jmp L_4802cb
    L_48028a:
        mov ecx, dword ptr [esi + 0xcc]
        push 0x0
        push 0x0
        push 0x21c
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
        test eax, eax
        jnz L_4802cb
        mov edx, dword ptr [esi + 0x10]
        push edx
        call dword ptr [global_5b7e90_field_94_4f0290]
        push eax
        call dword ptr [slot_by_field40_164_4b03a0]
        add esp, 0x8
        test eax, eax
        jz L_4802cb
        mov eax, dword ptr [eax + 0x54]
        cmp eax, ebp
        jle L_4802cb
        mov ebx, esi
        mov ebp, eax
        jmp L_4802cb
    L_4802c9:
        fstp st
    L_4802cb:
        mov eax, dword ptr [esp + 0x2c]
        push esi
        push eax
        call dword ptr [list_next]
        mov esi, eax
        add esp, 0x8
        test esi, esi
        jnz L_48004c
        test ebx, ebx
        jz L_4807ce
        mov ecx, dword ptr [esp + 0x1f8]
        mov eax, dword ptr [ecx + 0x68]
        cmp eax, 0x8
        jz L_480303
        cmp eax, 0x11
        jnz L_4807ce
    L_480303:
        test ebp, ebp
        jl L_48030d
        mov edx, dword ptr [ebx + 0x10]
        mov dword ptr [ecx + 0x6c], edx
    L_48030d:
        mov dword ptr [ecx + 0x50], 0x8
        jmp L_4807ce
    L_480319:
        mov eax, dword ptr [edi + 0x50]
        test eax, eax
        jnz L_4807ce
        push 0x1
        call dword ptr [input_device_at]
        add esp, 0x4
        mov dword ptr [esp + 0x1c], eax
        mov dword ptr [esp + 0x18], 0x0
        lea ebp, dword ptr [esp + 0xd8]
        mov ebx, 0x1f4
    L_480346:
        call dword ptr [global_5b7e90_field_94_4f0290]
        mov edi, dword ptr [eax + ebx*1]
        test edi, edi
        jz L_48037d
        mov eax, dword ptr [edi + 0x40]
        push eax
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        test eax, eax
        jz L_48037d
        test dword ptr [eax + 0x18], 0x800000
        jz L_48037d
        mov ecx, dword ptr [edi + 0x40]
        mov dword ptr [ebp], ecx
        mov ecx, dword ptr [esp + 0x18]
        inc ecx
        add ebp, 0x4
        mov dword ptr [esp + 0x18], ecx
    L_48037d:
        add ebx, 0x4
        cmp ebx, 0x248
        jl L_480346
        test esi, esi
        mov dword ptr [esp + 0x10], 0x0
        jz L_48047b
        mov ebx, dword ptr [esp + 0x10]
        lea edi, dword ptr [esp + 0x12c]
    L_4803a3:
        mov eax, dword ptr [esi + 0xcc]
        test eax, eax
        jz L_48045f
        push 0x0
        push 0x0
        push 0x24f
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        cmp eax, 0x1
        jnz L_48045f
        test dword ptr [esi + 0x18], 0x400000
        jz L_48045f
        mov edx, dword ptr [esi + 0x1c]
        push edx
        call dword ptr [is_33_36_or_39_3b_4a5730]
        add esp, 0x4
        test eax, eax
        jnz L_48045f
        mov eax, dword ptr [esi + 0x18]
        test eax, 0x1000000
        jnz L_48045f
        test eax, 0x10000000
        jz L_48045f
        mov eax, dword ptr [esp + 0x28]
        lea ecx, dword ptr [esp + 0x54]
        push eax
        lea edx, dword ptr [esp + 0x40]
        push ecx
        lea eax, dword ptr [esp + 0x38]
        push edx
        lea ecx, dword ptr [esp + 0x54]
        push eax
        push ecx
        push esi
        call dword ptr [vec_test4_480ca0]
        add esp, 0x18
        cmp eax, 0x1
        jnz L_48045f
        mov eax, dword ptr [esp + 0x1f8]
        lea edx, dword ptr [esi + 0x20]
        push edx
        push eax
        call dword ptr [always_true]
        add esp, 0x8
        test eax, eax
        jz L_48045f
        cmp ebx, 0x32
        jge L_480447
        mov ecx, dword ptr [esi + 0x10]
        inc ebx
        mov dword ptr [edi], ecx
        add edi, 0x4
    L_480447:
        mov edx, dword ptr [esi + 0xcc]
        push 0x0
        push 0x1
        push 0x283
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_48045f:
        mov eax, dword ptr [esp + 0x2c]
        push esi
        push eax
        call dword ptr [list_next]
        mov esi, eax
        add esp, 0x8
        test esi, esi
        jnz L_4803a3
        mov dword ptr [esp + 0x10], ebx
    L_48047b:
        mov ebp, dword ptr [esp + 0x10]
        mov eax, dword ptr [esp + 0x18]
        cmp ebp, eax
        jnz L_4804cb
        xor edi, edi
        test eax, eax
        jle L_480597
        lea ebx, dword ptr [esp + 0xd8]
    L_480498:
        xor eax, eax
        test ebp, ebp
        jle L_480599
        mov edx, dword ptr [ebx]
        lea ecx, dword ptr [esp + 0x12c]
    L_4804ab:
        cmp edx, dword ptr [ecx]
        jz L_4804b9
        inc eax
        add ecx, 0x4
        cmp eax, ebp
        jge L_4804cb
        jmp L_4804ab
    L_4804b9:
        mov eax, dword ptr [esp + 0x18]
        inc edi
        add ebx, 0x4
        cmp edi, eax
        jge L_480597
        jmp L_480498
    L_4804cb:
        test ebp, ebp
        jle L_480599
        mov ecx, dword ptr [esp + 0x1c]
        push ecx
        call dword ptr [ctrl_down_533890]
        add esp, 0x4
        cmp eax, 0x1
        jnz L_480538
        test ebp, ebp
        jle L_480589
        mov ebx, ebp
        lea edi, dword ptr [esp + 0x12c]
        mov ebp, 0x800000
    L_4804fb:
        mov edx, dword ptr [edi]
        push edx
        call dword ptr [send_11a_49ad60]
        mov esi, eax
        add esp, 0x4
        mov eax, dword ptr [esi + 0x18]
        push 0x0
        _emit 0x85  // test ebp, eax in der Kodierung des Originals (85 c5)
        _emit 0xc5
        push esi
        jz L_480519
        push 0x120
        jmp L_48051e
    L_480519:
        push 0x11f
    L_48051e:
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        add edi, 0x4
        dec ebx
        jnz L_4804fb
        mov ebp, dword ptr [esp + 0x10]
        jmp L_480589
    L_480538:
        push 0x0
        push 0x0
        push 0x11e
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        test ebp, ebp
        jle L_480589
        lea edi, dword ptr [esp + 0x12c]
        mov ebx, ebp
    L_48055c:
        mov eax, dword ptr [edi]
        push eax
        call dword ptr [send_11a_49ad60]
        mov esi, eax
        add esp, 0x4
        test esi, esi
        jz L_480583
        push 0x0
        push esi
        push 0x11f
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_480583:
        add edi, 0x4
        dec ebx
        jnz L_48055c
    L_480589:
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [prog0_setup_48ec20]
        add esp, 0x4
    L_480597:
        test ebp, ebp
    L_480599:
        jnz L_4807ce
        call dword ptr [obj_5b7f08_field30]
        push eax
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        mov dword ptr [esp + 0x1c], eax
        test eax, eax
        mov dword ptr [esp + 0x18], 0x7149f2ca
        mov dword ptr [esp + 0x10], 0x0
        jz L_4807ce
        push 0x0
        push 0x56107c
        push 0x124
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        test eax, eax
        jz L_4807ce
        lea ebp, dword ptr [eax + 0xc]
        push ebp
        call dword ptr [list_first]
        mov edi, eax
        add esp, 0x4
        test edi, edi
        jz L_48078c
    L_480601:
        test dword ptr [edi + 0x18], 0x1000000
        jnz L_4806cf
        mov eax, dword ptr [edi + 0xcc]
        test eax, eax
        jz L_4806cf
        mov ecx, dword ptr [edi + 0x1c]
        push ecx
        call dword ptr [is_33_36_or_39_3b_4a5730]
        add esp, 0x4
        test eax, eax
        jnz L_4806cf
        mov eax, dword ptr [edi + 0x18]
        test eax, 0x400000
        jz L_4806cf
        test eax, 0x10000000
        jz L_4806cf
        mov edx, dword ptr [edi + 0xcc]
        push 0x0
        push 0x0
        push 0x21c
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
        test eax, eax
        jnz L_4806cf
        mov eax, dword ptr [esp + 0x28]
        lea ecx, dword ptr [esp + 0x54]
        push eax
        lea edx, dword ptr [esp + 0x40]
        push ecx
        lea eax, dword ptr [esp + 0x38]
        push edx
        lea ecx, dword ptr [esp + 0x54]
        push eax
        push ecx
        push edi
        call dword ptr [vec_test4_480ca0]
        add esp, 0x18
        cmp eax, 0x1
        jnz L_4806cf
        mov edx, dword ptr [esp + 0x1f8]
        lea ebx, dword ptr [edi + 0x20]
        push ebx
        push edx
        call dword ptr [always_true]
        add esp, 0x8
        test eax, eax
        jz L_4806cf
        mov eax, dword ptr [esp + 0x1c]
        push ebx
        add eax, 0x20
        push eax
        call dword ptr [vec3_dist_sq_53c960]
        fcom dword ptr [esp + 0x20]
        add esp, 0x8
        fnstsw ax
        test ah, 0x1
        jz L_4806cd
        mov ecx, dword ptr [edi + 0x10]
        fstp dword ptr [esp + 0x18]
        mov dword ptr [esp + 0x10], ecx
        jmp L_4806cf
    L_4806cd:
        fstp st
    L_4806cf:
        push edi
        push ebp
        call dword ptr [list_next]
        mov edi, eax
        add esp, 0x8
        test edi, edi
        jnz L_480601
        mov eax, dword ptr [esp + 0x10]
        test eax, eax
        jz L_48078c
        fld dword ptr [esp + 0x18]
        fcomp dword ptr ds:[0x55c3cc]
        mov eax, dword ptr [esp + 0x1f8]
        mov edx, dword ptr [esp + 0x10]
        mov dword ptr [eax + 0x68], 0x5
        mov dword ptr [eax + 0x6c], edx
        mov dword ptr [eax + 0x50], 0x9
        fnstsw ax
        test ah, 0x1
        jz L_480bd0
        mov esi, dword ptr [esp + 0x1c]
        mov eax, dword ptr [esi + 0xcc]
        test eax, eax
        jz L_480bd0
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000001
        jns L_480743
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_480743:
        push 0x0
        jz L_48076b
        mov eax, dword ptr [esi + 0xcc]
        push 0x100
        push 0x283
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x1e4
        ret
    L_48076b:
        mov ecx, dword ptr [esi + 0xcc]
        push 0x20
        push 0x283
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x1e4
        ret
    L_48078c:
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x3
        idiv ecx
        test edx, edx
        jnz L_4807ce
        call dword ptr [obj_5b7f08_field30]
        push eax
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        test eax, eax
        jz L_4807ce
        mov eax, dword ptr [eax + 0xcc]
        test eax, eax
        jz L_4807ce
        push 0x0
        push 0x1000
        push 0x283
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_4807ce:
        mov ebx, dword ptr [esp + 0x1f8]
        cmp dword ptr [ebx + 0x68], 0x1d
        jnz L_4808e3
        xor edi, edi
        test esi, esi
        jz L_480bd0
        mov ebp, dword ptr [esp + 0x28]
    L_4807ed:
        test dword ptr [esi + 0x18], 0x1000000
        jnz L_4808ae
        mov eax, dword ptr [esi + 0xcc]
        test eax, eax
        jz L_4808ae
        mov edx, dword ptr [esi + 0x1c]
        push edx
        call dword ptr [is_33_36_or_39_3b_4a5730]
        add esp, 0x4
        test eax, eax
        jnz L_4808ae
        mov eax, dword ptr [esi + 0x18]
        test eax, 0x400000
        jz L_4808ae
        test eax, 0x10000000
        jz L_4808ae
        mov eax, dword ptr [esi + 0x1c]
        push eax
        call dword ptr [entry_flag20000_check_4f2160]
        add esp, 0x4
        test eax, eax
        jnz L_4808ae
        mov ecx, dword ptr [esi + 0xcc]
        push eax
        push eax
        push 0x24c
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
        test eax, eax
        jz L_4808ae
        mov edx, dword ptr [esi + 0xcc]
        push 0x0
        push 0x0
        push 0x21c
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
        test eax, eax
        jnz L_4808ae
        lea eax, dword ptr [esp + 0x54]
        push ebp
        lea ecx, dword ptr [esp + 0x40]
        push eax
        lea edx, dword ptr [esp + 0x38]
        push ecx
        lea eax, dword ptr [esp + 0x54]
        push edx
        push eax
        push esi
        call dword ptr [vec_test4_480ca0]
        add esp, 0x18
        cmp eax, 0x1
        jnz L_4808ae
        lea ecx, dword ptr [esi + 0x20]
        push ecx
        push ebx
        call dword ptr [always_true]
        add esp, 0x8
        test eax, eax
        jz L_4808ae
        mov edi, dword ptr [esi + 0x10]
    L_4808ae:
        mov edx, dword ptr [esp + 0x2c]
        push esi
        push edx
        call dword ptr [list_next]
        mov esi, eax
        add esp, 0x8
        test esi, esi
        jnz L_4807ed
        test edi, edi
        jz L_480bd0
        mov dword ptr [ebx + 0x6c], edi
        pop edi
        pop esi
        mov dword ptr [ebx + 0x50], 0x9
        pop ebp
        pop ebx
        add esp, 0x1e4
        ret
    L_4808e3:
        mov eax, dword ptr [ebx + 0x50]
        cmp eax, 0x2
        jnz L_480ad6
        call dword ptr [obj_5b7f08_field30]
        push eax
        call dword ptr [send_11a_49ad60]
        mov ebp, eax
        add esp, 0x4
        xor ebx, ebx
        mov dword ptr [esp + 0x1c], 0x0
        test ebp, ebp
        mov dword ptr [esp + 0x20], 0x0
        mov dword ptr [esp + 0x24], 0x0
        mov dword ptr [esp + 0x10], 0x7149f2ca
        jz L_48093d
        lea eax, dword ptr [ebp + 0x20]
        mov ecx, dword ptr [ebp + 0x20]
        mov dword ptr [esp + 0x1c], ecx
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x20], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x24], eax
    L_48093d:
        test esi, esi
        jz L_480a26
    L_480945:
        test dword ptr [esi + 0x18], 0x1000000
        jnz L_480a0e
        mov eax, dword ptr [esi + 0xcc]
        test eax, eax
        jz L_480a0e
        mov ecx, dword ptr [esi + 0x1c]
        push ecx
        call dword ptr [in_range_33_36_or_3b_4a5760]
        add esp, 0x4
        test eax, eax
        jnz L_480a0e
        mov eax, dword ptr [esi + 0x18]
        test eax, 0x400000
        jnz L_480988
        cmp dword ptr [esi + 0x1c], 0x22
        jnz L_480a0e
    L_480988:
        test eax, 0x10000000
        jz L_480a0e
        mov edx, dword ptr [esi + 0xcc]
        push 0x0
        push 0x0
        push 0x21c
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
        test eax, eax
        jnz L_480a0e
        mov eax, dword ptr [esp + 0x28]
        lea ecx, dword ptr [esp + 0x54]
        push eax
        lea edx, dword ptr [esp + 0x40]
        push ecx
        lea eax, dword ptr [esp + 0x38]
        push edx
        lea ecx, dword ptr [esp + 0x54]
        push eax
        push ecx
        push esi
        call dword ptr [vec_test4_480ca0]
        add esp, 0x18
        cmp eax, 0x1
        jnz L_480a0e
        mov edx, dword ptr [esp + 0x1f8]
        lea edi, dword ptr [esi + 0x20]
        push edi
        push edx
        call dword ptr [always_true]
        add esp, 0x8
        test eax, eax
        jz L_480a0e
        lea eax, dword ptr [esp + 0x1c]
        push edi
        push eax
        call dword ptr [vec3_dist_sq_53c960]
        fcom dword ptr [esp + 0x18]
        add esp, 0x8
        fnstsw ax
        test ah, 0x1
        jz L_480a0c
        mov ebx, dword ptr [esi + 0x10]
        fstp dword ptr [esp + 0x10]
        jmp L_480a0e
    L_480a0c:
        fstp st
    L_480a0e:
        mov ecx, dword ptr [esp + 0x2c]
        push esi
        push ecx
        call dword ptr [list_next]
        mov esi, eax
        add esp, 0x8
        test esi, esi
        jnz L_480945
    L_480a26:
        mov eax, dword ptr [esp + 0x1f8]
        test ebx, ebx
        mov dword ptr [eax + 0x6c], ebx
        jz L_480ac4
        fld dword ptr [esp + 0x10]
        fcomp dword ptr ds:[0x55c3cc]
        mov dword ptr [eax + 0x50], 0x9
        fnstsw ax
        test ah, 0x1
        jz L_480bd0
        test ebp, ebp
        jz L_480bd0
        mov eax, dword ptr [ebp + 0xcc]
        test eax, eax
        jz L_480bd0
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000001
        jns L_480a7b
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_480a7b:
        push 0x0
        jz L_480aa3
        mov edx, dword ptr [ebp + 0xcc]
        push 0x100
        push 0x283
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x1e4
        ret
    L_480aa3:
        mov eax, dword ptr [ebp + 0xcc]
        push 0x20
        push 0x283
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x1e4
        ret
    L_480ac4:
        pop edi
        pop esi
        pop ebp
        mov dword ptr [eax + 0x50], 0x0
        pop ebx
        add esp, 0x1e4
        ret
    L_480ad6:
        cmp eax, 0x6
        jnz L_480bd0
        call dword ptr [obj_5b7f08_field30]
        push eax
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        mov dword ptr [esp + 0x1c], 0x0
        test eax, eax
        mov dword ptr [esp + 0x20], 0x0
        mov dword ptr [esp + 0x24], 0x0
        jz L_480b20
        add eax, 0x20
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x1c], ecx
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x20], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x24], eax
    L_480b20:
        test esi, esi
        jz L_480bc8
        mov edi, dword ptr [esp + 0x28]
        mov ebx, dword ptr [esp + 0x2c]
        mov ebp, 0x22
    L_480b35:
        cmp dword ptr [esi + 0x1c], ebp
        jnz L_480bad
        mov eax, dword ptr [esi + 0x18]
        test eax, 0x1000000
        jnz L_480bad
        mov ecx, dword ptr [esi + 0xcc]
        test ecx, ecx
        jz L_480bad
        test eax, 0x400000
        jz L_480bad
        test eax, 0x10000000
        jz L_480bad
        push 0x0
        push 0x0
        push 0x21c
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
        test eax, eax
        jnz L_480bad
        lea ecx, dword ptr [esp + 0x54]
        push edi
        lea edx, dword ptr [esp + 0x40]
        push ecx
        lea eax, dword ptr [esp + 0x38]
        push edx
        lea ecx, dword ptr [esp + 0x54]
        push eax
        push ecx
        push esi
        call dword ptr [vec_test4_480ca0]
        add esp, 0x18
        cmp eax, 0x1
        jnz L_480bad
        mov eax, dword ptr [esp + 0x1f8]
        lea edx, dword ptr [esi + 0x20]
        push edx
        push eax
        call dword ptr [always_true]
        add esp, 0x8
        test eax, eax
        jnz L_480bdb
    L_480bad:
        push esi
        push ebx
        call dword ptr [list_next]
        mov esi, eax
        add esp, 0x8
        test esi, esi
        jnz L_480b35
        mov ebx, dword ptr [esp + 0x1f8]
    L_480bc8:
        xor eax, eax
        mov dword ptr [ebx + 0x6c], eax
        mov dword ptr [ebx + 0x50], eax
    L_480bd0:
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x1e4
        ret
    L_480bdb:
        add esi, 0x20
        lea ecx, dword ptr [esp + 0x1c]
        push esi
        push ecx
        call dword ptr [vec3_dist_sq_53c960]
        add esp, 0x8
        fstp st
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x1e4
        ret
    }
}
RE_HOOK(0x47fe40, screen_rect_select_47fe40, "81 ec e4 01 00 00 53 55 56");

// ---- Welle 21, Paket 0: Funktionen mit Sprungtabellen als naked asm 1:1 ----
namespace {
auto* const global_5b7ef8_get = re::orig<int __cdecl()>(0x4effc0);
auto* const owner_flags28_8000_and_4_4ae1e0 = re::orig<int __cdecl()>(0x4ae1e0);
}  // namespace

// Einmalig (Flag 8 in obj[2]): Effekt 0x1c13 (Wert 3.0 mal und z der Position plus Zufallsanteil aus crt_rand % 100),
// +0x80/+0x84 = -100.0, Flags +0x18 setzen, Zellen besuchen (0x4a6e40), Nachricht 0x114, dann einen von sechs Tönen
// (crt_rand % 6, Tabelle 0x4739d8). Ablauf als naked asm 1:1 (mit cl übersetzt und Befehl für Befehl gegen die Exe
// verglichen; abweichend nur DS-Präfix, call über Zeiger bzw. direkt und Sprungtabellen als cmp/je-Kette).
// FUNCTION: STTA 0x473780
__declspec(naked) int __cdecl obj_kill_fx_sound_473780(int* /*obj*/) {
    __asm {
        sub esp, 0x44
        push esi
        mov esi, dword ptr [esp + 0x4c]
        test byte ptr [esi + 0x8], 0x8
        jnz L_4739d0
        mov dword ptr [esp + 0x4], 0x187
        mov dword ptr [esp + 0x8], 0x2d
        mov dword ptr [esp + 0xc], 0x3
        mov dword ptr [esp + 0x10], 0x40400000
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x64
        mov dword ptr [esp + 0x1c], 0x40400000
        idiv ecx
        mov dword ptr [esp + 0x14], 0x3f000000
        mov dword ptr [esp + 0x18], 0x3f800000
        mov dword ptr [esp + 0x4c], edx
        mov edx, dword ptr [esi]
        fild dword ptr [esp + 0x4c]
        add edx, 0x20
        fmul dword ptr ds:[0x55c370]
        fadd dword ptr ds:[0x55c30c]
        fmul dword ptr [esp + 0x10]
        fstp dword ptr [esp + 0x10]
        mov eax, dword ptr [edx]
        mov dword ptr [esp + 0x30], eax
        mov ecx, dword ptr [edx + 0x4]
        mov dword ptr [esp + 0x34], ecx
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [esp + 0x38], edx
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x64
        push 0x0
        idiv ecx
        mov dword ptr [esp + 0x50], edx
        mov edx, dword ptr [esi]
        fild dword ptr [esp + 0x50]
        add edx, 0x20
        fmul dword ptr ds:[0x55c370]
        fadd dword ptr ds:[0x55c30c]
        fadd dword ptr [esp + 0x3c]
        fstp dword ptr [esp + 0x3c]
        mov eax, dword ptr [edx]
        mov dword ptr [esp + 0x40], eax
        lea eax, dword ptr [esp + 0x8]
        mov ecx, dword ptr [edx + 0x4]
        push eax
        mov dword ptr [esp + 0x48], ecx
        push 0x1c13
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [esp + 0x50], edx
        call dword ptr [global_5b7ef8_get]
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [esi]
        mov eax, 0xc2c80000
        add esp, 0x10
        mov dword ptr [ecx + 0x84], eax
        mov edx, dword ptr [esi]
        mov dword ptr [edx + 0x80], eax
        mov eax, dword ptr [esi]
        mov edx, dword ptr [eax + 0x18]
        or dl, 0x80
        mov dword ptr [eax + 0x18], edx
        mov eax, dword ptr [esi]
        mov ecx, dword ptr [eax + 0x18]
        or ch, 0x1
        mov dword ptr [eax + 0x18], ecx
        mov eax, dword ptr [esi]
        mov edx, dword ptr [eax + 0x18]
        or dh, 0x4
        mov dword ptr [eax + 0x18], edx
        mov eax, dword ptr [esi]
        mov ecx, dword ptr [eax + 0x18]
        or ch, 0x2
        mov dword ptr [eax + 0x18], ecx
        mov eax, dword ptr [esi]
        mov edx, dword ptr [eax + 0x18]
        or dh, 0x8
        mov dword ptr [eax + 0x18], edx
        mov eax, dword ptr [esi]
        mov dword ptr [esp + 0x4c], 0x41000000
        mov ecx, dword ptr [eax + 0x18]
        or ch, 0x20
        mov dword ptr [eax + 0x18], ecx
        mov eax, dword ptr [esi]
        mov edx, dword ptr [eax + 0x18]
        and edx, 0xffbfffff
        mov dword ptr [eax + 0x18], edx
        mov eax, dword ptr [esi]
        cmp dword ptr [eax + 0x1c], 0x3a
        jnz L_4738e5
        mov dword ptr [esp + 0x4c], 0x41800000
    L_4738e5:
        mov ecx, dword ptr [esp + 0x4c]
        push 0x0
        push 0x400000
        lea edx, dword ptr [eax + 0x20]
        push ecx
        push edx
        push eax
        call dword ptr [global_5b7ff4_get]
        push eax
        push 0x0
        push 0x472190
        call dword ptr [grid_visit_cells_4a6e40]
        mov eax, dword ptr [esi]
        add esp, 0x20
        push 0x0
        push eax
        push 0x114
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [message_queue_add_norc_5381f0]
        mov ecx, dword ptr [esi + 0x8]
        add esp, 0x10
        or ecx, 0x8
        mov dword ptr [esi + 0x8], ecx
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x6
        idiv ecx
        cmp edx, 0x4
        ja L_4739bd
        cmp edx, 0
        je L_473945
        cmp edx, 1
        je L_47395d
        cmp edx, 2
        je L_473975
        cmp edx, 3
        je L_47398d
        cmp edx, 4
        je L_4739a5
        int 3  // Sprungtabelle 0x4739d8 (5 Einträge), edx vorher geprüft
    L_473945:
        mov edx, dword ptr [esi]
        add edx, 0x20
        push edx
        push 0x2bc
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop esi
        add esp, 0x44
        ret
    L_47395d:
        mov eax, dword ptr [esi]
        add eax, 0x20
        push eax
        push 0x2bd
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop esi
        add esp, 0x44
        ret
    L_473975:
        mov ecx, dword ptr [esi]
        add ecx, 0x20
        push ecx
        push 0x2be
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop esi
        add esp, 0x44
        ret
    L_47398d:
        mov edx, dword ptr [esi]
        add edx, 0x20
        push edx
        push 0x2e4
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop esi
        add esp, 0x44
        ret
    L_4739a5:
        mov eax, dword ptr [esi]
        add eax, 0x20
        push eax
        push 0x2e5
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop esi
        add esp, 0x44
        ret
    L_4739bd:
        mov ecx, dword ptr [esi]
        add ecx, 0x20
        push ecx
        push 0x2e6
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
    L_4739d0:
        pop esi
        add esp, 0x44
        ret
    }
}
RE_HOOK(0x473780, obj_kill_fx_sound_473780, "83 ec 44 56 8b 74 24 4c");

// Objekt unter dem Mauszeiger: Bildschirmpunkt über vec3_from_screen_47fac0, Abfrage 0x121; Treffer nach Kennung +0x1c
// (Bytetabelle 0x47dc38, Sprungtabelle 0x47dc28) und Flags gefiltert. Rückgabe: Objekt oder 0.
// Ablauf als naked asm 1:1 (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen; abweichend nur DS-Präfix,
// call über Zeiger bzw. direkt und Sprungtabellen als cmp/je-Kette).
// FUNCTION: STTA 0x47dab0
__declspec(naked) void* __cdecl pick_object_at_cursor_47dab0(void*, int, int) {
    __asm {
        sub esp, 0x9c
        push esi
        call dword ptr [global_5b7e94_get]
        push eax
        call dword ptr [view_vfunc_64_call_535150]
        call dword ptr [display_get]
        mov eax, dword ptr [eax + 0x74]
        lea ecx, dword ptr [esp + 0x44]
        push ecx
        mov eax, dword ptr [eax + 0x8]
        call dword ptr [eax + 0x78]
        mov esi, dword ptr [esp + 0xb0]
        lea edx, dword ptr [esp + 0x48]
        lea eax, dword ptr [esp + 0x30]
        push edx
        fld dword ptr [esi + 0x4]
        push eax
        call dword ptr [__ftol]
        fld dword ptr [esi]
        push eax
        call dword ptr [__ftol]
        push eax
        call vec3_from_screen_47fac0
        mov eax, dword ptr [esp + 0x7c]
        mov esi, dword ptr [esp + 0xbc]
        add esp, 0x18
        mov ecx, dword ptr [eax + 0x30]
        mov dword ptr [esp + 0x1c], ecx
        mov edx, dword ptr [eax + 0x34]
        mov ecx, dword ptr [esp + 0xac]
        mov dword ptr [esp + 0x20], edx
        mov eax, dword ptr [eax + 0x38]
        lea edx, dword ptr [esp + 0x18]
        mov dword ptr [esp + 0x24], eax
        lea eax, dword ptr [esp + 0x34]
        mov dword ptr [esp + 0x8], eax
        lea eax, dword ptr [esp + 0x4]
        mov dword ptr [esp + 0x18], ecx
        mov dword ptr [esp + 0x10], edx
        push 0x0
        lea ecx, dword ptr [esp + 0x20]
        lea edx, dword ptr [esp + 0x2c]
        push eax
        push 0x121
        mov dword ptr [esi + 0xf4], 0x0
        mov dword ptr [esp + 0x20], 0x0
        mov dword ptr [esp + 0x18], ecx
        mov dword ptr [esp + 0x10], edx
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esp + 0x24]
        add esp, 0x10
        test eax, eax
        jz L_47dc1c
        mov ecx, dword ptr [eax + 0x1c]
        push ecx
        call dword ptr [is_33_36_or_39_3b_4a5730]
        add esp, 0x4
        cmp eax, 0x1
        jnz L_47dba8
        mov edx, dword ptr [esp + 0x14]
        mov eax, dword ptr [edx + 0x1c]
        push eax
        call dword ptr [in_range_33_36_or_3b_4a5760]
        add esp, 0x4
        cmp eax, 0x1
        jz L_47dc1c
    L_47dba8:
        mov eax, dword ptr [esp + 0x14]
        test dword ptr [eax + 0x18], 0x400000
        jnz L_47dc1e
        mov ecx, dword ptr [eax + 0x1c]
        add ecx, -0x22
        cmp ecx, 0xa7
        ja L_47dc1c
        xor edx, edx
        mov dl, byte ptr [ecx + re_sw_47dc38]
        cmp edx, 0
        je L_47dc1e
        cmp edx, 1
        je L_47dbd2
        cmp edx, 2
        je L_47dbe8
        cmp edx, 3
        je L_47dc1c
        int 3  // Sprungtabelle 0x47dc28 (4 Einträge), edx vorher geprüft
    L_47dbd2:
        call dword ptr [owner_flags28_8000_and_4_4ae1e0]
        cmp eax, 0x1
        jnz L_47dc1c
        mov eax, dword ptr [esp + 0x14]
        pop esi
        add esp, 0x9c
        ret
    L_47dbe8:
        mov ecx, dword ptr [esi + 0x5c]
        test ch, 0x1
        jz L_47dc1c
        mov eax, dword ptr [eax + 0xcc]
        test eax, eax
        jz L_47dc1c
        push 0x0
        push 0x0
        push 0x21c
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        test eax, eax
        jnz L_47dc1c
        mov eax, dword ptr [esp + 0x14]
        pop esi
        add esp, 0x9c
        ret
    L_47dc1c:
        xor eax, eax
    L_47dc1e:
        pop esi
        add esp, 0x9c
        ret
    }
}
RE_HOOK(0x47dab0, pick_object_at_cursor_47dab0, "81 ec 9c 00 00 00 56 e8 44 25 07 00");
