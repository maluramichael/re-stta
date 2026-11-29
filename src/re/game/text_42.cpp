// Nachbauten aus dem Adressbereich 0x420000 bis 0x42ffff, Beleg ghidra/dump.py <adresse>.
#include "re.h"

#include <windows.h>

#include <cstdint>

namespace {
template <class T = int>
T& at(void* p, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(p) + offset);
}
auto* const input_dispatch = re::orig<int __cdecl(int target, int kind, void* listener, void* device)>(0x5381c0);
auto* const list_first = re::orig<void* __cdecl(void*)>(0x53c140);
auto* const frame_seconds_avg = re::orig<float __cdecl()>(0x533f10);
auto* const global_5b7f08_get = re::orig<int __cdecl()>(0x4a71c0);
}  // namespace

// FUNCTION: STTA 0x421370
int __cdecl input_dispatch_17_421370(int* p) {
    frame_seconds_avg();  // Ergebnis verworfen, wie im Original
    return input_dispatch(at<int>(reinterpret_cast<void*>(*p), 0xc8), 0x17, nullptr, nullptr);
}
RE_HOOK(0x421370, input_dispatch_17_421370, "e8 9b 2b 11 00 8b 44 24 04");

// Eintrag der aktuellen Zeile (+0x9c Feld, +0xa0 Index); negativ: Ersatz aus dem Eintrag 26 Felder weiter, wenn >= 0.
// FUNCTION: STTA 0x423010
int __cdecl table_entry_423010(void* p) {
    int* arr = at<int*>(p, 0x9c);
    int idx = at<int>(p, 0xa0);
    int v = arr[idx];
    if (v < 0) {
        int alt = arr[idx + 26];
        if (alt >= 0) v = alt;
    }
    return v;
}
RE_HOOK(0x423010, table_entry_423010, "8b 44 24 04 8b 88 a0 00 00 00");

// FUNCTION: STTA 0x423070
int __cdecl table_entry_valid_423070(void* p, int n) {
    int* arr = at<int*>(p, 0x9c);
    return arr[at<int>(p, 0xa0) + n] >= 0 ? 1 : 0;
}
RE_HOOK(0x423070, table_entry_valid_423070, "8b 44 24 04 8b 54 24 08");

// Wert +0x10 des ersten Knotens der Liste +0xd0, sonst -1.
// FUNCTION: STTA 0x423c60
int __cdecl list_first_value_423c60(void* p) {
    void* n = list_first(static_cast<uint8_t*>(p) + 0xd0);
    return n ? at<int>(n, 0x10) : -1;
}
RE_HOOK(0x423c60, list_first_value_423c60, "8b 44 24 04 05 d0 00 00 00");

// FUNCTION: STTA 0x423db0
int __cdecl kind_class_423db0(void* p) {
    switch (at<int>(p, 0x3c)) {
        case 6: return 1;
        case 7: case 0xd: return 2;
        default: return 0;
    }
}
RE_HOOK(0x423db0, kind_class_423db0, "8b 44 24 04 8b 40 3c");

// FUNCTION: STTA 0x424f10
void* __cdecl clear_fields_424f10(void* p) {
    at<int>(p, 0xec) = 0;
    at<int>(p, 0xf0) = 0;
    at<int>(p, 0xf4) = 0;
    at<int>(p, 0xe8) = 0;
    return p;
}
RE_HOOK(0x424f10, clear_fields_424f10, "8b 44 24 04 33 c9");

// FUNCTION: STTA 0x42bec0
int __cdecl input_dispatch_21e_42bec0(void* p) {
    if (at<uint8_t>(p, 0x64) & 3) return reinterpret_cast<int>(p);
    return input_dispatch(at<int>(reinterpret_cast<void*>(*reinterpret_cast<int*>(p)), 0xcc), 0x21e,
                          reinterpret_cast<void*>(1), nullptr);
}
RE_HOOK(0x42bec0, input_dispatch_21e_42bec0, "8b 44 24 04 f6 40 64 03");

// FUNCTION: STTA 0x42c6f0
int __cdecl input_dispatch_71d_equals_42c6f0(int expected) {
    int r = input_dispatch(global_5b7f08_get(), 0x71d, nullptr, nullptr);
    return r == expected ? 1 : 0;
}
RE_HOOK(0x42c6f0, input_dispatch_71d_equals_42c6f0, "6a 00 6a 00 68 1d 07 00 00");

// Wert +8 des ersten Knotens der Liste +0x1f0, sonst 0.
// FUNCTION: STTA 0x42cac0
int __cdecl list_first_value_42cac0(void* p) {
    void* n = list_first(static_cast<uint8_t*>(p) + 0x1f0);
    return n ? at<int>(n, 8) : 0;
}
RE_HOOK(0x42cac0, list_first_value_42cac0, "8b 44 24 04 05 f0 01 00 00");

// FUNCTION: STTA 0x42d420
int __cdecl id_in_set_42d420(int id) {
    switch (id) {
        case 0x9d: case 0x9f: case 0xa1: case 0xa6: case 0xa8: case 0xab: case 0xad: case 0xaf: case 0xb1:
        case 0xb3: case 0xbb: case 0xbd: case 0xbf:
            return 1;
        default:
            return 0;
    }
}
RE_HOOK(0x42d420, id_in_set_42d420, "8b 44 24 04 05 63 ff ff ff");

// Zeiger +0xf8; ist dessen Typ (+0x1c) 0xc2, dessen Zeiger +0xf8.
// FUNCTION: STTA 0x42d7b0
int __cdecl follow_link_42d7b0(void* p) {
    int q = at<int>(p, 0xf8);
    if (q && at<int>(reinterpret_cast<void*>(q), 0x1c) == 0xc2) q = at<int>(reinterpret_cast<void*>(q), 0xf8);
    return q;
}
RE_HOOK(0x42d7b0, follow_link_42d7b0, "8b 44 24 04 8b 80 f8 00 00 00");

// FUNCTION: STTA 0x42e310
int __cdecl list_has_entries_42e310(void* p) {
    if (!p) return 0;
    return list_first(static_cast<uint8_t*>(p) + 0xe0) ? 1 : 0;
}
RE_HOOK(0x42e310, list_has_entries_42e310, "8b 44 24 04 85 c0");

// FUNCTION: STTA 0x42e3b0
int __cdecl id_in_set_42e3b0(int id) {
    switch (id) {
        case 0xa9: case 0xb9: case 0xc5: case 0xc8:
            return 1;
        default:
            return 0;
    }
}
RE_HOOK(0x42e3b0, id_in_set_42e3b0, "8b 44 24 04 05 57 ff ff ff");

namespace {
auto* const list_next = re::orig<void* __cdecl(void*, void*)>(0x53bf90);
auto* const list_delete = re::orig<int __cdecl(void*)>(0x53c010);
auto* const list_first_atd0_423c80 = re::orig<void* __cdecl(int)>(0x423c80);
float& g_volume_min = re::global<float>(0x55c324);
void* ptr_at(void* p, int offset) { return static_cast<uint8_t*>(p) + offset; }
}  // namespace

// Abstand im Quadrat (x/y ab +0x20) zwischen *a und b kleiner als r*r (x87 bitgleich).
// FUNCTION: STTA 0x4230e0
__declspec(naked) int __cdecl dist2_less_4230e0(void* a, void* b, float r) {
    __asm {
        mov eax, [esp + 4]
        mov ecx, [esp + 8]
        mov eax, [eax]
        fld dword ptr [ecx + 0x20]
        fsub dword ptr [eax + 0x20]
        fld dword ptr [ecx + 0x24]
        fsub dword ptr [eax + 0x24]
        fld st(0)
        fmul st(0), st(1)
        fld st(2)
        fmul st(0), st(3)
        faddp st(1), st(0)
        fld dword ptr [esp + 0xc]
        fmul dword ptr [esp + 0xc]
        fcompp
        fnstsw ax
        fstp st(0)
        test ah, 0x41
        fstp st(0)
        jnz Lzero
        mov eax, 1
        ret
    Lzero:
        xor eax, eax
        ret
    }
}
RE_HOOK(0x4230e0, dist2_less_4230e0, "8b 44 24 04 8b 4c 24 08 8b 00");

// FUNCTION: STTA 0x424f30
int __cdecl reset_state_424f30(void* p) {
    at<int>(p, 0x3c) = 1;
    at<int>(p, 0x38) = 1;
    at<int>(p, 0xc4) = 0;
    at<int>(p, 0xc0) = 0;
    return input_dispatch(at<int>(at<void*>(p, 0), 0xc8), 0x17, nullptr, nullptr);
}
RE_HOOK(0x424f30, reset_state_424f30, "8b 44 24 04 b9 01 00 00 00");

// Ist +0x78 größer als g_volume_min, wird der Wert nach (*p)->+0xc4 ->+0x44 kopiert und +0x78 auf -1.0f gesetzt.
// FUNCTION: STTA 0x42b260
void __cdecl move_value_42b260(void* p) {
    if (at<float>(p, 0x78) > g_volume_min) {
        at<int>(at<void*>(at<void*>(p, 0), 0xc4), 0x44) = at<int>(p, 0x78);
        at<uint32_t>(p, 0x78) = 0xbf800000;
    }
}
RE_HOOK(0x42b260, move_value_42b260, "8b 4c 24 04 d9 41 78");

// x * Faktor je nach Modus 1 oder 2, sonst die Konstante bei 0x55c3a8 (Rückgabe in ST0).
// FUNCTION: STTA 0x42b370
__declspec(naked) float __cdecl scale_by_mode_42b370(float x, int mode) {
    __asm {
        mov eax, [esp + 8]
        mov edx, 0x55c3a8
        fld dword ptr [edx]
        dec eax
        jz Lmode1
        dec eax
        jnz Ldone
        fstp st(0)
        fld dword ptr [esp + 4]
        mov edx, 0x55c490
        fmul dword ptr [edx]
        ret
    Lmode1:
        fstp st(0)
        fld dword ptr [esp + 4]
        mov edx, 0x55c48c
        fmul dword ptr [edx]
    Ldone:
        ret
    }
}
RE_HOOK(0x42b370, scale_by_mode_42b370, "8b 44 24 08 d9 05 a8 c3 55 00");

// Bit 0x800 in +0x2c löschen, wenn (*p)->+0x84 / p->+0x25c über der Konstante bei 0x55c388 liegt.
// FUNCTION: STTA 0x42c810
__declspec(naked) void __cdecl clear_flag800_42c810(void* p) {
    __asm {
        mov edx, [esp + 4]
        mov ecx, [edx + 0x2c]
        test ch, 8
        jz Ldone
        mov eax, [edx]
        fld dword ptr [eax + 0x84]
        fdiv dword ptr [edx + 0x25c]
        mov eax, 0x55c388
        fcomp dword ptr [eax]
        fnstsw ax
        test ah, 0x41
        jnz Ldone
        and ch, 0xf7
        mov [edx + 0x2c], ecx
    Ldone:
        ret
    }
}
RE_HOOK(0x42c810, clear_flag800_42c810, "8b 54 24 04 8b 4a 2c f6 c5 08");

// Liste ab +0x1f0 enthält Wert v (Knotenfeld +8).
// FUNCTION: STTA 0x42ca80
int __cdecl list_contains_1f0_42ca80(void* p, int v) {
    void* list = ptr_at(p, 0x1f0);
    for (void* n = list_first(list); n; n = list_next(list, n))
        if (at<int>(n, 8) == v) return 1;
    return 0;
}
RE_HOOK(0x42ca80, list_contains_1f0_42ca80, "8b 44 24 04 56 57 8d b0 f0 01 00 00");

// Liste ab +0x1f0 leeren.
// FUNCTION: STTA 0x42cae0
int __cdecl list_clear_1f0_42cae0(void* p) {
    void* list = ptr_at(p, 0x1f0);
    while (void* n = list_first(list)) list_delete(n);
    return 1;
}
RE_HOOK(0x42cae0, list_clear_1f0_42cae0, "8b 44 24 04 56 8d b0 f0 01 00 00");

// Ist die Liste ab +0xe0 leer, wird Nachricht 0x244 an +0xcc geschickt; Ergebnis: Liste nicht leer oder Nachricht != 0.
// FUNCTION: STTA 0x42da70
int __cdecl list_nonempty_or_dispatch_42da70(void* p) {
    int r = reinterpret_cast<int>(list_first(ptr_at(p, 0xe0)));
    if (r == 0) r = input_dispatch(at<int>(p, 0xcc), 0x244, nullptr, nullptr);
    return r != 0;
}
RE_HOOK(0x42da70, list_nonempty_or_dispatch_42da70, "56 8b 74 24 08 8d 86 e0 00 00 00");

// Knoten der Liste ab +0xe0 mit Feld +0x1c == v.
// FUNCTION: STTA 0x42e010
void* __cdecl list_find_by_1c_42e010(void* p, int v) {
    void* list = ptr_at(p, 0xe0);
    for (void* n = list_first(list); n; n = list_next(list, n))
        if (at<int>(n, 0x1c) == v) return n;
    return nullptr;
}
RE_HOOK(0x42e010, list_find_by_1c_42e010, "8b 44 24 04 56 57 8d b0 e0 00 00 00");

// FUNCTION: STTA 0x42e340
int __cdecl dispatch_248_42e340(int a) {
    void* n = list_first_atd0_423c80(a);
    if (n && input_dispatch(at<int>(n, 0xcc), 0x248, nullptr, nullptr)) return 1;
    return 0;
}
RE_HOOK(0x42e340, dispatch_248_42e340, "8b 44 24 04 50 e8 36 59 ff ff");

// FUNCTION: STTA 0x42e380
int __cdecl id_in_set_42e380(int id) {
    return id == 0xac || id == 0xad || id == 0xaa || id == 0xab;
}
RE_HOOK(0x42e380, id_in_set_42e380, "8b 44 24 04 3d ac 00 00 00");

// Knoten der Liste ab +0xd0 mit Feld +0x1c == 0xc8 (Ergebnis: Knoten oder 0).
// FUNCTION: STTA 0x42e400
void* __cdecl list_find_c8_42e400(void* p) {
    void* list = ptr_at(p, 0xd0);
    for (void* n = list_first(list); n; n = list_next(list, n))
        if (at<int>(n, 0x1c) == 0xc8) return n;
    return nullptr;
}
RE_HOOK(0x42e400, list_find_c8_42e400, "8b 44 24 04 56 8d b0 d0 00 00 00");

namespace {
auto* const display_get = re::orig<void* __cdecl()>(0x402450);
void* as_ptr(int v) { return reinterpret_cast<void*>(static_cast<intptr_t>(v)); }
}  // namespace

// Prüft, ob das Objekt (+0x20/+0x24/+0x28) näher als die Schwelle 0x55c3b8 (quadratisch) am Objekt hinter dem Zeiger liegt.
// FUNCTION: STTA 0x423090
__declspec(naked) int __cdecl near_check_423090(void*, void*) {
    __asm {
        mov eax, [esp + 4]
        mov ecx, [esp + 8]
        mov eax, [eax]
        fld dword ptr [ecx + 0x20]
        fsub dword ptr [eax + 0x20]
        fld dword ptr [ecx + 0x24]
        fsub dword ptr [eax + 0x24]
        fld dword ptr [ecx + 0x28]
        fsub dword ptr [eax + 0x28]
        fld st(0)
        fmul st(0), st(1)
        fld st(2)
        fmul st(0), st(3)
        faddp st(1), st(0)
        fld st(3)
        fmul st(0), st(4)
        faddp st(1), st(0)
        fcomp dword ptr ds:[0x55c3b8]
        fstp st(0)
        fnstsw ax
        fstp st(0)
        test ah, 1
        fstp st(0)
        jz L0
        mov eax, 1
        ret
    L0:
        xor eax, eax
        ret
    }
}
RE_HOOK(0x423090, near_check_423090, "8b 44 24 04 8b 4c 24 08 8b 00");

// Eintrag der Liste bei +0xd0 suchen: mode 1 vergleicht +0x1c, sonst +0x10.
// FUNCTION: STTA 0x423880
void* __cdecl list_find_by_id_423880(void* obj, int id, int mode) {
    void* list = &at<int>(obj, 0xd0);
    for (void* n = list_first(list); n; n = list_next(list, n)) {
        if (mode == 1 ? at<int>(n, 0x1c) == id : at<int>(n, 0x10) == id) return n;
    }
    return nullptr;
}
RE_HOOK(0x423880, list_find_by_id_423880, "8b 44 24 04 53 56 57");

// Erster Eintrag der Liste bei +0xe8 mit +0x1c == id, dessen Nachricht 0x23d mit 0 antwortet.
// FUNCTION: STTA 0x423d50
void* __cdecl list_find_msg_23d_423d50(void* obj, int id) {
    void* list = &at<int>(obj, 0xe8);
    for (void* n = list_first(list); n; n = list_next(list, n)) {
        if (at<int>(n, 0x1c) == id && input_dispatch(at<int>(n, 0xcc), 0x23d, nullptr, nullptr) == 0) return n;
    }
    return nullptr;
}
RE_HOOK(0x423d50, list_find_msg_23d_423d50, "8b 44 24 04 53 56 57");

// Aktuellen Eintrag der 12-Byte-Tabelle (Index +0xf0 von +0xec) als drei Werte lesen.
// FUNCTION: STTA 0x424cd0
int __cdecl table_entry_read_424cd0(void* obj, int* out) {
    uint32_t idx = at<uint32_t>(obj, 0xf0);
    if (idx >= at<uint32_t>(obj, 0xec)) return 0;
    out[0] = at<int>(obj, idx * 12 + 0xf8);
    out[1] = at<int>(obj, idx * 12 + 0xfc);
    out[2] = at<int>(obj, idx * 12 + 0x100);
    return 1;
}
RE_HOOK(0x424cd0, table_entry_read_424cd0, "8b 44 24 04 8b 88 f0 00 00 00");

// Index +0xf0 vor und zurück durch 0 .. Anzahl (+0xec) laufen lassen, Richtung in +0xf4; Bit 0x100000 in +0x28 stoppt am Ende.
// FUNCTION: STTA 0x424d30
int __cdecl index_pingpong_424d30(void* obj) {
    int dir = at<int>(obj, 0xf4);
    int idx = at<int>(obj, 0xf0);
    if (dir == 0) {
        int count = at<int>(obj, 0xec);
        ++idx;
        if (!(idx < count)) {
            idx = count - 2;
            at<int>(obj, 0xf4) = 1;
            if (at<uint32_t>(obj, 0x28) & 0x100000) return 0;
        }
    } else {
        --idx;
        if (idx < 0) {
            idx = 1;
            at<int>(obj, 0xf4) = 0;
            if (at<uint32_t>(obj, 0x28) & 0x100000) return 0;
        }
    }
    at<int>(obj, 0xf0) = idx;
    return static_cast<uint32_t>(idx) < at<uint32_t>(obj, 0xec);
}
RE_HOOK(0x424d30, index_pingpong_424d30, "8b 44 24 04 8b 90 f4 00 00 00");

// Zwei Aufrufe über die Tabelle des Anzeigeobjekts (+0x74/+0x8): erst +0x78 mit einem 96-Byte-Puffer, dann +0xe4.
// FUNCTION: STTA 0x426e30
int __cdecl display_call_e4_426e30(int a, int b, int c) {
    uint8_t buf[0x60];
    uint8_t* vtable = at<uint8_t*>(at<void*>(display_get(), 0x74), 8);
    reinterpret_cast<int(__cdecl*)(void*)>(at<void*>(vtable, 0x78))(buf);
    int arg = c;
    return reinterpret_cast<int(__cdecl*)(void*, int, int, void*, int)>(at<void*>(vtable, 0xe4))(display_get(), a, b,
                                                                                                  &arg, 0);
}
RE_HOOK(0x426e30, display_call_e4_426e30, "83 ec 64 56 e8 17 b6 fd ff");

// Wie 0x423090, Punkte in zwei Vektoren (Floats ab 0), Schwelle 0x55c46c.
// FUNCTION: STTA 0x42a1b0
__declspec(naked) int __cdecl near_check_42a1b0(void*, void*) {
    __asm {
        mov eax, [esp + 8]
        mov ecx, [esp + 4]
        fld dword ptr [eax]
        fsub dword ptr [ecx]
        fld dword ptr [eax + 4]
        fsub dword ptr [ecx + 4]
        fld dword ptr [eax + 8]
        fsub dword ptr [ecx + 8]
        fld st(0)
        fmul st(0), st(1)
        fld st(2)
        fmul st(0), st(3)
        faddp st(1), st(0)
        fld st(3)
        fmul st(0), st(4)
        faddp st(1), st(0)
        fcomp dword ptr ds:[0x55c46c]
        fstp st(0)
        fnstsw ax
        fstp st(0)
        test ah, 1
        fstp st(0)
        jz L0
        mov eax, 1
        ret
    L0:
        xor eax, eax
        ret
    }
}
RE_HOOK(0x42a1b0, near_check_42a1b0, "8b 44 24 08 8b 4c 24 04 d9 00 d8 21");

// Float bei *p um frame_seconds_avg * 0x55c3bc senken (mode 1 oder 2) und bei Unterschreiten von g_volume_min auf 0 setzen.
// FUNCTION: STTA 0x42b310
__declspec(naked) void __cdecl float_decay_42b310(float*, int) {
    __asm {
        mov eax, [esp + 8]
        dec eax
        jz L1
        dec eax
        jnz Lret
        mov edx, 0x533f10
        call edx
        fmul dword ptr ds:[0x55c3bc]
        mov ecx, [esp + 4]
        fsubr dword ptr [ecx]
        fst dword ptr [ecx]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 1
        jz Lret
        mov dword ptr [ecx], 0
        ret
    L1:
        mov edx, 0x533f10
        call edx
        fmul dword ptr ds:[0x55c3bc]
        mov ecx, [esp + 4]
        fsubr dword ptr [ecx]
        fst dword ptr [ecx]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 1
        jz Lret
        mov dword ptr [ecx], 0
    Lret:
        ret
    }
}
RE_HOOK(0x42b310, float_decay_42b310, "8b 44 24 08 48 74 2a 48 75 4d");

// Nachricht 0x13b mit +0x10 an jedes Objekt der Zeigerliste (+0xf0, Anzahl +0xf4), das in +0x18 Bit 0x4000 trägt.
// FUNCTION: STTA 0x42b9b0
unsigned __cdecl input_dispatch_13b_42b9b0(void* obj) {
    unsigned n = at<unsigned>(obj, 0xf4);
    if (n) {
        unsigned i = 0;
        do {
            void* item = at<void**>(obj, 0xf0)[i];
            if (at<unsigned>(item, 0x18) & 0x4000) {
                input_dispatch(at<int>(item, 0xcc), 0x13b, as_ptr(at<int>(obj, 0x10)), nullptr);
            }
            n = at<unsigned>(obj, 0xf4);
            ++i;
        } while (i < n);
    }
    return n;
}
RE_HOOK(0x42b9b0, input_dispatch_13b_42b9b0, "56 8b 74 24 08 57 33 ff");

// Eintrag mit +8 == val aus der Liste bei +0x1f0 löschen. Ergebnis 1, wenn gefunden.
// FUNCTION: STTA 0x42cb20
int __cdecl list_remove_by_value_42cb20(void* obj, int val) {
    void* list = &at<int>(obj, 0x1f0);
    for (void* n = list_first(list); n; n = list_next(list, n)) {
        if (at<int>(n, 8) == val) {
            list_delete(n);
            return 1;
        }
    }
    return 0;
}
RE_HOOK(0x42cb20, list_remove_by_value_42cb20, "8b 44 24 04 56 57 8d b0 f0 01 00 00");

// 1, wenn die Liste bei +0xd0 leer ist oder ihr erster Eintrag (bei Kennung 0xc2 über Nachricht 0x426) 0xba oder 0xbb ist.
// FUNCTION: STTA 0x42d040
int __cdecl first_entry_is_ba_bb_42d040(void* obj) {
    void* n = list_first(&at<int>(obj, 0xd0));
    if (!n) return 1;
    unsigned v = at<unsigned>(n, 0x1c);
    if (v == 0xc2) v = static_cast<unsigned>(input_dispatch(at<int>(n, 0xcc), 0x426, nullptr, nullptr));
    return v >= 0xba && v <= 0xbb;
}
RE_HOOK(0x42d040, first_entry_is_ba_bb_42d040, "8b 44 24 04 05 d0 00 00 00 50");
