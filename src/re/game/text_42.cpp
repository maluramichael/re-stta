// Nachbauten aus dem Adressbereich 0x420000 bis 0x42ffff, Beleg ghidra/dump.py <adresse>.
#include "re.h"

#include <windows.h>

#include <cstdint>
#include <cstring>

namespace {
template <class T = int>
T& at(void* p, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(p) + offset);
}
auto* const input_dispatch = re::orig<int __cdecl(int target, int kind, void* listener, void* device)>(0x5381c0);
auto* const list_first = re::orig<void* __cdecl(void*)>(0x53c140);
auto* const frame_seconds_avg = re::orig<float __cdecl()>(0x533f10);
auto* const global_5b7f08_get = re::orig<int __cdecl()>(0x4f0050);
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
        case 6:
            return 1;
        case 7:
        case 0xd:
            return 2;
        default:
            return 0;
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
        case 0x9d:
        case 0x9f:
        case 0xa1:
        case 0xa6:
        case 0xa8:
        case 0xab:
        case 0xad:
        case 0xaf:
        case 0xb1:
        case 0xb3:
        case 0xbb:
        case 0xbd:
        case 0xbf:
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
        case 0xa9:
        case 0xb9:
        case 0xc5:
        case 0xc8:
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
void* ptr_at(void* p, int offset) {
    return static_cast<uint8_t*>(p) + offset;
}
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
void* as_ptr(int v) {
    return reinterpret_cast<void*>(static_cast<intptr_t>(v));
}
}  // namespace

// Prüft, ob das Objekt (+0x20/+0x24/+0x28) näher als die Schwelle 0x55c3b8 (quadratisch) am Objekt hinter dem Zeiger
// liegt.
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

// Index +0xf0 vor und zurück durch 0 .. Anzahl (+0xec) laufen lassen, Richtung in +0xf4; Bit 0x100000 in +0x28 stoppt
// am Ende.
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

// Float bei *p um frame_seconds_avg * 0x55c3bc senken (mode 1 oder 2) und bei Unterschreiten von g_volume_min auf 0
// setzen.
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

// 1, wenn die Liste bei +0xd0 leer ist oder ihr erster Eintrag (bei Kennung 0xc2 über Nachricht 0x426) 0xba oder 0xbb
// ist.
// FUNCTION: STTA 0x42d040
int __cdecl first_entry_is_ba_bb_42d040(void* obj) {
    void* n = list_first(&at<int>(obj, 0xd0));
    if (!n) return 1;
    unsigned v = at<unsigned>(n, 0x1c);
    if (v == 0xc2) v = static_cast<unsigned>(input_dispatch(at<int>(n, 0xcc), 0x426, nullptr, nullptr));
    return v >= 0xba && v <= 0xbb;
}
RE_HOOK(0x42d040, first_entry_is_ba_bb_42d040, "8b 44 24 04 05 d0 00 00 00 50");

namespace {
auto* const send_122_49ab00 = re::orig<void* __cdecl()>(0x49ab00);
}  // namespace

// Blickwinkel aus dem Vektor (+0x54/+0x58) des Unterobjekts +0xc4: Sinus und Kosinus nach out+0x2c/+0x30, +0x24/+0x28 =
// 0, +0x34 = 1.0, Position des Objekts (+0x20..+0x28) nach out+0x18. Rückgabe out+0x18. x87 bitgleich.
// FUNCTION: STTA 0x420980
__declspec(naked) void* __cdecl yaw_sincos_set_420980(void* obj_ptr, void* out) {
    __asm {
        push ebx
        push esi
        push edi
        mov edi, [esp + 0x10]
        mov eax, [edi]
        mov eax, [eax + 0xc4]
        mov ecx, [eax + 0x58]
        fld dword ptr [eax + 0x54]
        push ecx
        push ecx
        fchs
        fstp dword ptr [esp]
        mov eax, 0x53c590
        call eax
        fadd dword ptr ds:[0x55c338]
        mov esi, [esp + 0x1c]
        fmul dword ptr ds:[0x55c308]
        mov dword ptr [esi + 0x24], 0
        mov dword ptr [esi + 0x28], 0
        fstp dword ptr [esp + 0x18]
        mov ebx, [esp + 0x18]
        push ebx
        mov eax, 0x53c9e0
        call eax
        fstp dword ptr [esi + 0x2c]
        push ebx
        mov eax, 0x53c9d0
        call eax
        fstp dword ptr [esi + 0x30]
        mov edx, [edi]
        lea eax, [esi + 0x18]
        add edx, 0x20
        add esp, 0x10
        mov ecx, [edx]
        pop edi
        mov [eax], ecx
        mov ecx, [edx + 4]
        mov [eax + 4], ecx
        mov edx, [edx + 8]
        mov dword ptr [esi + 0x34], 0x3f800000
        pop esi
        mov [eax + 8], edx
        pop ebx
        ret
    }
}
RE_HOOK(0x420980, yaw_sincos_set_420980, "53 56 57 8b 7c 24 10 8b 07");

// Wert +0xa0 nach der Nachricht 0x241 an den ersten Eintrag der Liste +0xd0 setzen: 0x46 bei Antwort 1, 0x8c bei 2,
// sonst 0 (immer 0 bei bestimmten Typen des Objekts +0x1c). Rückgabe wie im Original: Antwort, Antwort - 2 oder 0.
// FUNCTION: STTA 0x422f10
int __cdecl set_value_a0_422f10(void* p) {
    void* node = list_first(ptr_at(at<void*>(p, 0), 0xd0));
    if (!node) return 0;
    const int r = input_dispatch(at<int>(node, 0xcc), 0x241, nullptr, nullptr);
    switch (at<int>(at<void*>(p, 0), 0x1c)) {
        case 0x62:
        case 0x63:
        case 0x5c:
        case 0x5d:
        case 0x68:
        case 0x69:
        case 0x74:
        case 0x75:
            at<int>(p, 0xa0) = 0;
            return r;
        default:
            break;
    }
    if (r == 1) {
        at<int>(p, 0xa0) = 0x46;
        return 0;
    }
    if (r == 2) {
        at<int>(p, 0xa0) = 0x8c;
        return 0;
    }
    at<int>(p, 0xa0) = 0;
    return r - 2;
}
RE_HOOK(0x422f10, set_value_a0_422f10, "56 8b 74 24 08 8b 06 05 d0 00 00 00");

// Wert +0x80 (Zeit) von q um Frame-Zeit mal Konstante 0x55c344 erhöhen, solange er unter dem Grenzwert liegt, danach
// auf den Grenzwert klemmen; Bit 0x800 in +0x2c löschen, wenn (*p)->+0x80 / p->+0x268 über 0x55c388 liegt.
// +0x1bc = 1 bei Erreichen (Wert <= Grenze), sonst 0. Rückgabe 1. x87 bitgleich.
// FUNCTION: STTA 0x423120
__declspec(naked) int __cdecl ramp_value_80_423120(void* p, void* q, float limit) {
    __asm {
        push esi
        mov eax, 0x533f10
        call eax
        mov esi, [esp + 0xc]
        mov edx, [esp + 8]
        fld dword ptr [esi + 0x80]
        fcomp dword ptr [esp + 0x10]
        fnstsw ax
        test ah, 1
        jz Lpop
        fmul dword ptr ds:[0x55c344]
        fadd dword ptr [esi + 0x80]
        fstp dword ptr [esi + 0x80]
        mov ecx, [edx + 0x2c]
        test ch, 8
        jz Lcont
        mov eax, [edx]
        fld dword ptr [eax + 0x80]
        fdiv dword ptr [edx + 0x268]
        fcomp dword ptr ds:[0x55c388]
        fnstsw ax
        test ah, 0x41
        jnz Lcont
        and ch, 0xf7
        mov [edx + 0x2c], ecx
        jmp Lcont
    Lpop:
        fstp st(0)
    Lcont:
        fld dword ptr [esi + 0x80]
        fcomp dword ptr [esp + 0x10]
        fnstsw ax
        test ah, 0x41
        jnz Lreached
        mov ecx, [esp + 0x10]
        mov eax, 1
        mov [esi + 0x80], ecx
        mov dword ptr [edx + 0x1bc], 0
        pop esi
        ret
    Lreached:
        mov eax, 1
        pop esi
        mov [edx + 0x1bc], eax
        ret
    }
}
RE_HOOK(0x423120, ramp_value_80_423120, "56 e8 ea 0d 11 00 8b 74 24 0c");

// Wie ramp_value_80_423120, aber Wert +0x84, Konstante 0x55c3ec und Teiler p->+0x25c.
// FUNCTION: STTA 0x4231c0
__declspec(naked) int __cdecl ramp_value_84_4231c0(void* p, void* q, float limit) {
    __asm {
        push esi
        mov eax, 0x533f10
        call eax
        mov esi, [esp + 0xc]
        mov edx, [esp + 8]
        fld dword ptr [esi + 0x84]
        fcomp dword ptr [esp + 0x10]
        fnstsw ax
        test ah, 1
        jz Lpop
        fmul dword ptr ds:[0x55c3ec]
        fadd dword ptr [esi + 0x84]
        fstp dword ptr [esi + 0x84]
        mov ecx, [edx + 0x2c]
        test ch, 8
        jz Lcont
        mov eax, [edx]
        fld dword ptr [eax + 0x84]
        fdiv dword ptr [edx + 0x25c]
        fcomp dword ptr ds:[0x55c388]
        fnstsw ax
        test ah, 0x41
        jnz Lcont
        and ch, 0xf7
        mov [edx + 0x2c], ecx
        jmp Lcont
    Lpop:
        fstp st(0)
    Lcont:
        fld dword ptr [esi + 0x84]
        fcomp dword ptr [esp + 0x10]
        fnstsw ax
        test ah, 0x41
        jnz Lreached
        mov ecx, [esp + 0x10]
        mov eax, 1
        mov [esi + 0x84], ecx
        mov dword ptr [edx + 0x1bc], 0
        pop esi
        ret
    Lreached:
        mov eax, 1
        pop esi
        mov [edx + 0x1bc], eax
        ret
    }
}
RE_HOOK(0x4231c0, ramp_value_84_4231c0, "56 e8 4a 0d 11 00 8b 74 24 0c");

// Wert +0x10 des Eintrags der Liste (*p)+0xd0, dessen Id (+0x1c) gleich id ist (oder dessen Antwort auf 0x426 bei
// Id 0xc2 gleich id ist); -1, wenn keiner passt.
// FUNCTION: STTA 0x423be0
int __cdecl entry_value_by_id_423be0(void* p, int id) {
    void* n = list_first(ptr_at(at<void*>(p, 0), 0xd0));
    while (n) {
        if (at<int>(n, 0x1c) == id) return at<int>(n, 0x10);
        if (at<int>(n, 0x1c) == 0xc2 && input_dispatch(at<int>(n, 0xcc), 0x426, nullptr, nullptr) == id) {
            return at<int>(n, 0x10);
        }
        n = list_next(ptr_at(at<void*>(p, 0), 0xd0), n);
    }
    return -1;
}
RE_HOOK(0x423be0, entry_value_by_id_423be0, "53 8b 5c 24 08 56 57 8b 03");

// Wert v in die Tabelle (+0x1e0, höchstens 3 Einträge, Zähler +0x1dc) aufnehmen, falls neu; setzt Bit 0x400 in +0x28.
// Beim ersten Eintrag (und ohne Bit 0x4000) zusätzlich Bit 0x1000, +0x68 = 0.01f, +0x1b8 = 0.4f und Bit 25 in c+0xc.
// FUNCTION: STTA 0x42a200
int __cdecl list3_add_42a200(void* a, int v, void* c) {
    const uint32_t n = at<uint32_t>(a, 0x1dc);
    for (uint32_t i = 0; i < n; ++i) {
        if (at<int>(a, 0x1e0 + static_cast<int>(i) * 4) == v) return 0;
    }
    if (n >= 3) return 0;
    at<int>(a, 0x1e0 + static_cast<int>(n) * 4) = v;
    const uint32_t count = at<uint32_t>(a, 0x1dc) + 1;
    uint32_t flags = at<uint32_t>(a, 0x28) | 0x400;
    at<uint32_t>(a, 0x1dc) = count;
    at<uint32_t>(a, 0x28) = flags;
    if (count == 1 && (flags & 0x4000) == 0) {
        flags |= 0x1000;
        at<uint32_t>(a, 0x68) = 0x3c23d70a;
        at<uint32_t>(a, 0x28) = flags;
        at<uint32_t>(a, 0x1b8) = 0x3ecccccd;
        at<uint32_t>(c, 0xc) |= 0x2000000;
    }
    return 1;
}
RE_HOOK(0x42a200, list3_add_42a200, "8b 44 24 04 53 56 33 d2");

// Wert *p je nach Modus 1 oder 2 um Frame-Zeit mal Konstante (0x55c480 bzw. 0x55c374) erhöhen und auf 250.0 bzw. 150.0
// klemmen, solange er unter der Grenze (0x55c484 bzw. 0x55c488) liegt. x87 bitgleich.
// FUNCTION: STTA 0x42b290
__declspec(naked) void __cdecl ramp_clamp_42b290(float* p, int mode) {
    __asm {
        mov eax, [esp + 8]
        push esi
        dec eax
        jz Lmode1
        dec eax
        jnz Lend
        mov esi, [esp + 8]
        fld dword ptr [esi]
        fcomp dword ptr ds:[0x55c488]
        fnstsw ax
        test ah, 1
        jz Lend
        mov ecx, 0x533f10
        call ecx
        fmul dword ptr ds:[0x55c374]
        fadd dword ptr [esi]
        fst dword ptr [esi]
        fcomp dword ptr ds:[0x55c488]
        fnstsw ax
        test ah, 0x41
        jnz Lend
        mov dword ptr [esi], 0x43160000
        pop esi
        ret
    Lmode1:
        mov esi, [esp + 8]
        fld dword ptr [esi]
        fcomp dword ptr ds:[0x55c484]
        fnstsw ax
        test ah, 1
        jz Lend
        mov ecx, 0x533f10
        call ecx
        fmul dword ptr ds:[0x55c480]
        fadd dword ptr [esi]
        fst dword ptr [esi]
        fcomp dword ptr ds:[0x55c484]
        fnstsw ax
        test ah, 0x41
        jnz Lend
        mov dword ptr [esi], 0x437a0000
    Lend:
        pop esi
        ret
    }
}
RE_HOOK(0x42b290, ramp_clamp_42b290, "8b 44 24 08 56 48 74 3a 48 75 6c");

// 1, wenn der Typ (Antwort auf 0x426 bei 0xc2) des ersten Eintrags der Liste p+0xd0 in einer festen Menge liegt
// (0xa0, 0xa1, 0xaa bis 0xad, 0xba, 0xbb, 0xc0) oder die Liste leer ist, sonst 0. Menge aus der Sprungtabelle bei
// 0x42d010.
// FUNCTION: STTA 0x42cfa0
int __cdecl first_entry_type_in_set_42cfa0(void* p) {
    void* n = list_first(ptr_at(p, 0xd0));
    if (!n) return 1;
    int v = at<int>(n, 0x1c);
    if (v == 0xc2) v = input_dispatch(at<int>(n, 0xcc), 0x426, nullptr, nullptr);
    switch (v) {
        case 0xa0:
        case 0xa1:
        case 0xaa:
        case 0xab:
        case 0xac:
        case 0xad:
        case 0xba:
        case 0xbb:
        case 0xc0:
            return 1;
        default:
            return 0;
    }
}
RE_HOOK(0x42cfa0, first_entry_type_in_set_42cfa0, "8b 44 24 04 05 d0 00 00 00 50");

// 1, wenn ein Eintrag der Liste p+0xe0 mit Wert +0x68 > 0 dieselbe Id (+0x1c) hat wie ein Eintrag der Liste
// send_122()->+0xa0 + 0x7890.
// FUNCTION: STTA 0x42e1d0
int __cdecl entry_id_in_list_42e1d0(void* p) {
    void* g = send_122_49ab00();
    void* own = ptr_at(p, 0xe0);
    for (void* e = list_first(own); e; e = list_next(own, e)) {
        for (void* it = list_first(ptr_at(at<void*>(g, 0xa0), 0x7890)); it;
             it = list_next(ptr_at(at<void*>(g, 0xa0), 0x7890), it)) {
            if (at<int>(at<void*>(it, 8), 0) == at<int>(e, 0x1c) && at<int>(e, 0x68) > 0) return 1;
        }
    }
    return 0;
}
RE_HOOK(0x42e1d0, entry_id_in_list_42e1d0, "53 56 57 e8 28 c9 06 00 8b f8");

// Summe aus dem Wert +0x98 des ersten Eintrags der Liste b+0xe0 (falls b gesetzt, sonst 0.0) und, falls ein Eintrag
// der Liste a+0xe0 mit Id (+0x1c) = id und +0x68 >= 0 existiert, +0x68 * +0x98 dieses Eintrags; Rückgabe über __ftol.
// FUNCTION: STTA 0x42e440
__declspec(naked) int __cdecl entry_sum_42e440(void* a, void* b, int id) {
    __asm {
        push ecx
        mov eax, [esp + 0xc]
        mov dword ptr [esp], 0
        test eax, eax
        jz Lscan
        add eax, 0xe0
        push eax
        mov eax, 0x53c140
        call eax
        add esp, 4
        test eax, eax
        jz Lscan
        mov eax, [eax + 0x98]
        mov [esp], eax
    Lscan:
        mov ecx, [esp + 8]
        push esi
        push edi
        lea esi, [ecx + 0xe0]
        push esi
        mov eax, 0x53c140
        call eax
        add esp, 4
        test eax, eax
        jz Lresult
        mov edi, [esp + 0x18]
    Lloop:
        cmp edi, [eax + 0x1c]
        jnz Lnext
        mov ecx, [eax + 0x68]
        test ecx, ecx
        jge Lfound
    Lnext:
        push eax
        push esi
        mov ecx, 0x53bf90
        call ecx
        add esp, 8
        test eax, eax
        jnz Lloop
        fld dword ptr [esp + 8]
        mov eax, 0x54dd50
        call eax
        pop edi
        pop esi
        pop ecx
        ret
    Lfound:
        fild dword ptr [eax + 0x68]
        fmul dword ptr [eax + 0x98]
        fadd dword ptr [esp + 8]
        fstp dword ptr [esp + 8]
    Lresult:
        fld dword ptr [esp + 8]
        mov eax, 0x54dd50
        call eax
        pop edi
        pop esi
        pop ecx
        ret
    }
}
RE_HOOK(0x42e440, entry_sum_42e440, "51 8b 44 24 0c");

// ---- Paket w8_0: kleine Funktionen bis 250 Byte im Bereich 0x42xxxx ----
namespace {
auto* const list_last_or_dispatch_12a_49ae40 = re::orig<int __cdecl(int)>(0x49ae40);
auto* const entry_pop_last_49afd0 = re::orig<int __cdecl(int)>(0x49afd0);
auto* const list_find_last_8_49af90 = re::orig<int __cdecl(int, int)>(0x49af90);
auto* const first_of_list_i_49b550 = re::orig<int __cdecl(int)>(0x49b550);
auto* const is_33_36_or_39_3b_4a5730 = re::orig<int __cdecl(int)>(0x4a5730);
auto* const global_5b7b3c_get = re::orig<int __cdecl()>(0x4b08d0);
auto* const global_5b7ec4_get = re::orig<int __cdecl()>(0x4f0020);
auto* const list_is_empty = re::orig<int __cdecl(void*)>(0x53c1a0);
auto* const list_push_back = re::orig<int __cdecl(void*, void*)>(0x53c0e0);
auto* const heap_alloc = re::orig<void* __cdecl(void*, int)>(0x532310);
void*& g_main_heap = re::global<void*>(0x869d3c);
auto* const send_11b_49adc0 = re::orig<void* __cdecl()>(0x49adc0);
auto* const dispatch_113_49ade0 = re::orig<int __cdecl(int, int)>(0x49ade0);
// 1 für die Typen 0xa0, 0xa1, 0xaa bis 0xad.
int in_a0_set_42c840(int id) {
    switch (id) {
        case 0xa0:
        case 0xa1:
        case 0xaa:
        case 0xab:
        case 0xac:
        case 0xad:
            return 1;
        default:
            return 0;
    }
}
}  // namespace

int __cdecl id_class_41fae0(int id);  // text_41.cpp

// FUNCTION: STTA 0x423040
int __cdecl table_entry_at_423040(void* p, int off) {
    int v = at<int*>(p, 0x9c)[at<int>(p, 0xa0) + off];
    if (v < 0) return table_entry_423010(p);
    return v;
}
RE_HOOK(0x423040, table_entry_at_423040, "8b 4c 24 04 8b 54 24 08");

// Wert +0x68 des Eintrags (Liste +0xe0) zur ersten Kennung in Liste id, wenn > 0, sonst 0.
// FUNCTION: STTA 0x42be30
int __cdecl entry_count_by_id_42be30(int* p, int id) {
    int i = first_of_list_i_49b550(id);
    if (i < 0) return 0;
    void* n = list_find_by_1c_42e010(as_ptr(*p), i);
    int c = 0;
    if (n && at<int>(n, 0x68) > 0) c = at<int>(n, 0x68);
    return c;
}
RE_HOOK(0x42be30, entry_count_by_id_42be30, "8b 44 24 08 56 50 33 f6");

// FUNCTION: STTA 0x42c070
int __cdecl dispatch_232_if_idle_42c070(int* p) {
    int n = list_find_last_8_49af90(*p, 0x16);
    if (n && at<int>(as_ptr(n), 0x10) == 0) return input_dispatch(at<int>(as_ptr(*p), 0xcc), 0x232, nullptr, nullptr);
    return n;
}
RE_HOOK(0x42c070, dispatch_232_if_idle_42c070, "56 8b 74 24 08 6a 16 8b 06 50");

// FUNCTION: STTA 0x42be70
int __cdecl dispatch_244_if_empty_42be70(void* a, int b) {
    void* n = list_find_by_id_423880(a, b, 0);
    if (!n) return 0;
    int r = list_has_entries_42e310(n);
    if (r) return r;
    return input_dispatch(at<int>(n, 0xcc), 0x244, as_ptr(1), nullptr);
}
RE_HOOK(0x42be70, dispatch_244_if_empty_42be70, "8b 44 24 08 8b 4c 24 04 56 6a 00 50");

// +0x20 setzen, solange es negativ ist und die Kennung nicht in der Menge 0xa9/0xb9/0xc5/0xc8 liegt.
// FUNCTION: STTA 0x42dec0
int __cdecl set_field20_if_neg_42dec0(void* p, int id, int v) {
    if (at<int>(p, 0x20) < 0) {
        if (id_in_set_42e3b0(id) == 0) {
            at<int>(p, 0x20) = v;
            return 1;
        }
        if (id == 0xb9) return 1;
    }
    return 0;
}
RE_HOOK(0x42dec0, set_field20_if_neg_42dec0, "56 57 8b 7c 24 0c 8b 47 20");

// FUNCTION: STTA 0x42cb70
int __cdecl dispatch_if_no_current_42cb70(void* p, int msg) {
    if (!list_is_empty(ptr_at(p, 0x1f0))) {
        int n = list_last_or_dispatch_12a_49ae40(at<int>(p, 0));
        if (!n || at<int>(as_ptr(n), 8) == 0)
            input_dispatch(at<int>(as_ptr(at<int>(p, 0)), 0xcc), msg, nullptr, nullptr);
    }
    return 1;
}
RE_HOOK(0x42cb70, dispatch_if_no_current_42cb70, "56 8b 74 24 08 8d 86 f0 01 00 00");

// Erster Eintrag der Liste +0xd0, dessen Typ (+0x1c) nicht in der Menge 0xa9/0xb9/0xc5/0xc8 liegt und nicht id ist.
// FUNCTION: STTA 0x4238d0
void* __cdecl list_find_first_not_in_set_4238d0(void* obj, int id) {
    if (id == 0xc2) return nullptr;
    void* list = ptr_at(obj, 0xd0);
    void* n = list_first(list);
    while (n && (id_in_set_42e3b0(at<int>(n, 0x1c)) != 0 || at<int>(n, 0x1c) == id)) n = list_next(list, n);
    return n;
}
RE_HOOK(0x4238d0, list_find_first_not_in_set_4238d0, "53 8b 5c 24 0c 81 fb c2 00 00 00");

// FUNCTION: STTA 0x42cf10
int __cdecl command_allowed_42cf10(int a, int b, int c) {
    if (c == 0xa9) return a == 0x74;
    if (a == 0x5c || a == 0x5d || a == 0x62 || a == 0x63 || a == 0x68 || a == 0x69) {
        if (b != 3 && b != 0) return 0;
    } else if (id_in_set_42e380(c) == 1) {
        if (a == 0x5e || a == 0x5f || a == 0x64 || a == 0x65 || a == 0x6a || a == 0x6b) return 0;
    }
    return a != 0x89 && a != 0x8a;
}
RE_HOOK(0x42cf10, command_allowed_42cf10, "8b 44 24 0c 56 3d a9 00 00 00");

// Block {0x7a (0x7b mit flag), Wert +8 der Antwort von 0x49adc0, Vektor (989.9, 954.1, 7.8), ..., Antwort+0xc, 1, 1.0f}
// per 0x49ade0.
// FUNCTION: STTA 0x42a670
int __cdecl send_7a_7b_42a670(int flag) {
    uint8_t* p = static_cast<uint8_t*>(send_11b_49adc0());
    int m[16] = {};
    m[0] = 0x7a + (flag != 0 ? 1 : 0);
    m[1] = at<int>(p, 8);
    m[2] = 0x4479fefa;
    m[3] = 0x446e9d71;
    m[4] = 0x40f9999a;
    m[8] = reinterpret_cast<int>(p) + 0xc;
    m[10] = 1;
    m[12] = 0x3f800000;
    return dispatch_113_49ade0(reinterpret_cast<int>(m), 0);
}
RE_HOOK(0x42a670, send_7a_7b_42a670, "83 ec 40 57 e8 47 07 07 00");

// Schalter +0x40 im Eintrag +0xc (Antwort auf 0x216) setzen (c != 0, Nachricht 0x247) oder löschen (c == 0, 0x246).
// FUNCTION: STTA 0x423ca0
int __cdecl set_flag40_423ca0(void* a, int b, int c) {
    void* n = list_find_by_id_423880(a, b, 0);
    if (!n) return 0;
    void* q = as_ptr(input_dispatch(at<int>(n, 0xcc), 0x216, nullptr, nullptr));
    if (!q) return 0;
    if (c == 0) {
        if (at<uint8_t>(q, 0xc) & 0x40) {
            input_dispatch(at<int>(n, 0xcc), 0x246, nullptr, nullptr);
            at<uint32_t>(q, 0xc) &= 0xffffffbfu;
        }
    } else if (!(at<uint8_t>(q, 0xc) & 0x40)) {
        input_dispatch(at<int>(n, 0xcc), 0x247, nullptr, nullptr);
        at<uint32_t>(q, 0xc) |= 0x40;
    }
    return 1;
}
RE_HOOK(0x423ca0, set_flag40_423ca0, "8b 44 24 08 8b 4c 24 04 56 57 6a 00");

// Wert aus der Tabelle global_5b7b3c (156 Byte je Eintrag, +0x28 oder +0x2c nach Klasse) oder Klasse * 5.
// FUNCTION: STTA 0x42e260
int __cdecl mode_value_42e260(void* p, int id, int c) {
    unsigned u = static_cast<unsigned>(id_class_41fae0(c));
    int mode = (u == 0 || u > 2) ? 1 : 2;
    if (at<uint8_t>(p, 0x2c) & 8) mode = 2;
    int v = mode * 5;
    if (id == 0xc2) {
        void* n = list_find_by_id_423880(as_ptr(at<int>(p, 0)), 0xc2, 1);
        if (!n) return 0;
        id = input_dispatch(at<int>(n, 0xcc), 0x426, nullptr, nullptr);
    }
    uint32_t e = static_cast<uint32_t>(global_5b7b3c_get() + id * 0x9c);
    if (e != 0) {
        if (mode == 1) {
            int t = at<int>(as_ptr(static_cast<int>(e)), 0x28);
            if (t > 0) return t;
        } else if (mode == 2) {
            int t = at<int>(as_ptr(static_cast<int>(e)), 0x2c);
            if (t > 0) v = t;
        }
    }
    return v;
}
RE_HOOK(0x42e260, mode_value_42e260, "8b 44 24 0c 53 56 57 50");

// Liste +0xd0 des Ziels durchlaufen: bei den Typen 0xa0, 0xa1, 0xaa bis 0xad (0xc2 über 0x426 aufgelöst) Antwort auf
// 0x248 auswerten; 0xa9, 0xb9, 0xc8 überspringen; sonst Abbruch, wenn Bit 8 in +0x2c fehlt.
// FUNCTION: STTA 0x42b7c0
int __cdecl scan_list_d0_42b7c0(int* p) {
    for (void* n = list_first(ptr_at(as_ptr(*p), 0xd0)); n;) {
        int id = at<int>(n, 0x1c);
        if (id == 0xc2) id = input_dispatch(at<int>(n, 0xcc), 0x426, nullptr, nullptr);
        switch (id) {
            case 0xa0:
            case 0xa1:
            case 0xaa:
            case 0xab:
            case 0xac:
            case 0xad: {
                int r = input_dispatch(at<int>(n, 0xcc), 0x248, nullptr, nullptr);
                if (r && (p[0xb] & 0x100) && p[9] == at<int>(n, 0x10)) return 0;
                return 1;
            }
            case 0xa9:
            case 0xb9:
            case 0xc8:
                break;
            default:
                if ((p[0xb] & 0x100) == 0) return 0;
                break;
        }
        n = list_next(ptr_at(as_ptr(*p), 0xd0), n);
    }
    return 0;
}
RE_HOOK(0x42b7c0, scan_list_d0_42b7c0, "56 57 8b 7c 24 0c 8b 07");

// Eintrag p an die Liste +0x1f0 von a hängen, wenn dessen Kennung (+0x10) noch fehlt und der Wert +0x84 (c != 0) bzw.
// +0x80 (c == 0) unter dem Grenzwert aus der Antwort auf 0x234 liegt (NaN zählt als darunter, wie C0 im Original).
// FUNCTION: STTA 0x42c9c0
int __cdecl list_1f0_add_if_42c9c0(void* a, void* p, int c) {
    if (!p) return 0;
    if (list_contains_1f0_42ca80(a, at<int>(p, 0x10)) != 0) return 0;
    int q = input_dispatch(at<int>(p, 0xcc), 0x234, nullptr, nullptr);
    if (!q) return 0;
    void* qp = as_ptr(q);
    bool below = c ? !(at<float>(p, 0x84) >= at<float>(qp, 0xc)) : !(at<float>(p, 0x80) >= at<float>(qp, 0x18));
    if (!below) return 0;
    void* node = heap_alloc(g_main_heap, 0xc);
    if (!node) return 0;
    list_push_back(ptr_at(a, 0x1f0), node);
    at<int>(node, 8) = at<int>(p, 0x10);
    return 1;
}
RE_HOOK(0x42c9c0, list_1f0_add_if_42c9c0, "53 55 56 8b 74 24 14 33 ed 57");

// Suchblock {a2, a4, a1, a3, Treffer} per Nachricht 0x121; Treffer nur bei Typ != 0xf oder Bit 0x400000 in +0x18
// und passender Kennung (*out = 1) oder +0x84 über g_volume_min.
// FUNCTION: STTA 0x42d260
int __cdecl find_target_121_42d260(int a, int b, int c, int d, int* out) {
    int blk[5] = {b, d, a, c, 0};
    *out = 0;
    input_dispatch(global_5b7ec4_get(), 0x121, blk, nullptr);
    int r = blk[4];
    if (r != 0) {
        void* rp = as_ptr(r);
        if (at<int>(rp, 0x1c) != 0xf || (at<uint32_t>(rp, 0x18) & 0x400000) != 0) {
            int dd = input_dispatch(global_5b7ec4_get(), 0x11b, nullptr, nullptr);
            if (dd) {
                if (at<int>(rp, 0x14) == at<int>(as_ptr(dd), 8)) {
                    *out = 1;
                    return r;
                }
                if (at<float>(rp, 0x84) > g_volume_min) return r;
            }
        }
    }
    return 0;
}
RE_HOOK(0x42d260, find_target_121_42d260, "83 ec 14 8b 4c 24 24 8b 44 24 20");

// Ob der Befehlstyp a im Zustand c erlaubt ist (Tabellen als Fallunterscheidung aus den Sprungtabellen 0x429e04 bis
// 0x429e6c).
// FUNCTION: STTA 0x429d40
int __cdecl cmd_allowed_for_type_429d40(uint32_t a, int b, void* c) {
    (void)b;
    if (input_dispatch(at<int>(c, 0xcc), 0x24c, nullptr, nullptr) != 0) return 0;
    const int t = at<int>(c, 0x1c);
    switch (a) {
        case 0xa0:
        case 0xa1:
        case 0xaa:
        case 0xab:
        case 0xc5:
            return t == 0x1e ? 0 : 1;
        case 0xba:
        case 0xbb:
            switch (t) {
                case 0xd:
                case 0xf:
                case 0x10:
                case 0x11:
                case 0x12:
                case 0x13:
                case 0x14:
                case 0x17:
                case 0x18:
                case 0x1a:
                case 0x1b:
                case 0x1c:
                    return 1;
                default:
                    return 0;
            }
        case 0xc8:
            if (is_33_36_or_39_3b_4a5730(t) != 0) return 0;
            switch (t) {
                case 0x1e:
                case 0x21:
                case 0x22:
                case 0x24:
                case 0x2d:
                case 0x2e:
                case 0x3c:
                case 0x41:
                    return 0;
                default:
                    return 1;
            }
        default:
            if (t != 0x1e) return 1;
            return (a >= 0x9e && a <= 0x9f) ? 1 : 0;
    }
}
RE_HOOK(0x429d40, cmd_allowed_for_type_429d40, "56 8b 74 24 10 6a 00 6a 00");

// FUNCTION: STTA 0x42d990
int __cdecl has_matching_entry_42d990(void* p) {
    if (list_first(ptr_at(p, 0xe0))) return 1;
    void* g = send_122_49ab00();
    int q = at<int>(p, 0xf8);
    if (!q) return 0;
    if (at<int>(as_ptr(q), 0x1c) == 0xc2) q = at<int>(as_ptr(q), 0xf8);
    if (!q) return 0;
    void* ol = ptr_at(as_ptr(q), 0xe0);
    for (void* n = list_first(ol); n; n = list_next(ol, n)) {
        void* il = as_ptr(at<int>(g, 0xa0) + 0x84 + at<int>(p, 0x1c) * 0x9c);
        for (void* m = list_first(il); m; m = list_next(il, m)) {
            if (at<int>(as_ptr(at<int>(m, 8)), 0) == at<int>(n, 0x1c) && at<int>(n, 0x68) > 0) return 1;
        }
    }
    return 0;
}
RE_HOOK(0x42d990, has_matching_entry_42d990, "53 55 56 57 8b 7c 24 14");

// Vorderen Eintrag der Liste +0 verwerfen (0x49afd0) und 0x17 schicken, wenn dessen Zustand (+8) 1 oder 2 ist und sich
// die Gruppenzugehörigkeit (Typen 0xa0, 0xa1, 0xaa bis 0xad) zwischen id und id2 unterscheidet.
// FUNCTION: STTA 0x42c840
int __cdecl try_pop_if_group_changes_42c840(int* p, int id, int id2) {
    if (p[0xb] & 0x100) {
        void* n = list_find_by_id_423880(as_ptr(p[0]), p[9], 0);
        if (n) {
            id = at<int>(n, 0x1c);
            if (id == 0xc2) id = input_dispatch(at<int>(n, 0xcc), 0x426, nullptr, nullptr);
        }
    }
    int x = in_a0_set_42c840(id);
    int y = in_a0_set_42c840(id2);
    int n2 = list_last_or_dispatch_12a_49ae40(p[0]);
    if (n2 && at<int>(as_ptr(n2), 8) > 0 && at<int>(as_ptr(n2), 8) <= 2 && x != y) {
        entry_pop_last_49afd0(p[0]);
        input_dispatch(at<int>(as_ptr(p[0]), 0xc8), 0x17, nullptr, nullptr);
        return 1;
    }
    return 0;
}
RE_HOOK(0x42c840, try_pop_if_group_changes_42c840, "53 56 8b 74 24 10 57 8b 7c 24 10");

// Liste +0x28: je Eintrag Rest (+0xc) um frame_seconds_avg * 0x55c308 verringern; Nachricht 0x24d und +0x58 des
// Unterobjekts (+0x14) setzen, sonst (Ziel weg oder Rest <= 0) Bit 0x8000 in +0x10 setzen und den Eintrag nach vorn.
// x87 bitgleich.
// FUNCTION: STTA 0x42f2b0
__declspec(naked) void __cdecl entry_fade_42f2b0(void* p) {
    __asm {
        push ecx
        push ebp
        push esi
        mov eax, 0x533f10
        call eax
        mov eax, [esp + 0x10]
        fstp dword ptr [esp + 8]
        lea ebp, [eax + 0x28]
        push ebp
        mov eax, 0x53c140
        call eax
        mov esi, eax
        add esp, 4
        test esi, esi
        jz Ldone
        push ebx
        push edi
    Lloop:
        mov ecx, [esi + 8]
        xor edi, edi
        push ecx
        mov eax, 0x49ad60
        call eax
        mov ecx, eax
        add esp, 4
        test ecx, ecx
        jnz Lalive
        mov edi, 1
        jmp Lnext
    Lalive:
        fld dword ptr [esp + 0x10]
        mov eax, 0x55c308
        fmul dword ptr [eax]
        fsubr dword ptr [esi + 0xc]
        fst dword ptr [esi + 0xc]
        mov eax, 0x55c324
        fcomp dword ptr [eax]
        fnstsw ax
        test ah, 0x41
        jz Lstill
        mov edi, 1
        jmp Lnext
    Lstill:
        mov edx, [esi + 0x14]
        mov eax, [ecx + 0xcc]
        add edx, 0x14
        push 0
        push edx
        push 0x24d
        push eax
        mov eax, 0x5381c0
        call eax
        fld dword ptr [esi + 0xc]
        mov eax, 0x55c4b0
        fcomp dword ptr [eax]
        add esp, 0x10
        fnstsw ax
        test ah, 0x41
        jz Lcap
        fld dword ptr [esi + 0xc]
        mov eax, 0x55c4b0
        fmul dword ptr [eax]
        mov ecx, [esi + 0x14]
        fstp dword ptr [ecx + 0x58]
        jmp Lnext
    Lcap:
        mov edx, [esi + 0x14]
        mov dword ptr [edx + 0x58], 0x42100000
    Lnext:
        push esi
        push ebp
        mov eax, 0x53bf90
        call eax
        add esp, 8
        cmp edi, 1
        mov ebx, eax
        jnz Lskip
        mov eax, [esi + 0x14]
        test eax, eax
        jz Lrm
        mov ecx, [eax + 0x10]
        or ch, 0x80
        mov [eax + 0x10], ecx
    Lrm:
        push esi
        mov eax, 0x53c030
        call eax
        push esi
        push esi
        mov eax, 0x53c0c0
        call eax
        add esp, 0xc
    Lskip:
        test ebx, ebx
        mov esi, ebx
        jnz Lloop
        pop edi
        pop ebx
    Ldone:
        pop esi
        pop ebp
        pop ecx
        ret
    }
}
RE_HOOK(0x42f2b0, entry_fade_42f2b0, "51 55 56 e8 58 4c 10 00");

// ---- Funktionen bis 300 Byte (Paket w9_11)
namespace {
auto* const send_11a_49ad60 = re::orig<void* __cdecl(int)>(0x49ad60);
auto* const global_5b7e90_field_94_4f0290 = re::orig<int __cdecl()>(0x4f0290);
auto* const slot_by_field40_from_24_4b03e0 = re::orig<int __cdecl(int, int)>(0x4b03e0);
auto* const camera_points_4f02a0 = re::orig<int __cdecl(float*, float*)>(0x4f02a0);
auto* const vec3_normalize_to_53cac0 = re::orig<float __cdecl(const float*, float*)>(0x53cac0);
auto* const vec3_normalize_53ca50 = re::orig<double __cdecl(float*)>(0x53ca50);
auto* const list_node_add_33_4a0630 = re::orig<void* __cdecl(void*, int, int, uint32_t)>(0x4a0630);
auto* const strcmpi_crt = re::orig<int __cdecl(const char*, const char*)>(0x54e130);
const float& g_float_55c4e4 = re::global<const float>(0x55c4e4);
const float& g_float_55c340 = re::global<const float>(0x55c340);
const float& g_float_55c3b0 = re::global<const float>(0x55c3b0);
const float& g_float_55c444 = re::global<const float>(0x55c444);
const float& g_float_55c484 = re::global<const float>(0x55c484);
const float& g_float_55c33c = re::global<const float>(0x55c33c);
const float& g_float_one = re::global<const float>(0x55c30c);
const float& x7_const_55c308 = re::global<const float>(0x55c308);

struct TableEntry {
    int w[13];
};
auto* const table_entry_set_537960 = re::orig<int __cdecl(TableEntry)>(0x537960);

// Tabelleneintrag (Kennung, Callback, 4, Größe, 0, tail ab Wort 5) über 0x537960 eintragen.
int table_entry_call(int id, uint32_t callback, int size, const void* tail, size_t tail_len) {
    TableEntry e = {};
    e.w[0] = id;
    e.w[1] = static_cast<int>(callback);
    e.w[2] = 4;
    e.w[3] = size;
    e.w[4] = 0;
    if (tail) std::memcpy(&e.w[5], tail, tail_len);
    return table_entry_set_537960(e);
}
const char* game_str(uint32_t addr) {
    return &re::global<const char>(addr);
}
}  // namespace

// Rückgabe: Feld +0x54 des Eintrags mit Schlüssel a im Besitzer 0x4f0290, sonst -1.
// FUNCTION: STTA 0x42c6c0
int __cdecl slot_field54_42c6c0(int a) {
    const int owner = global_5b7e90_field_94_4f0290();
    if (owner) {
        const int slot = slot_by_field40_from_24_4b03e0(owner, a);
        if (slot) return at<int>(as_ptr(slot), 0x54);
    }
    return -1;
}
RE_HOOK(0x42c6c0, slot_field54_42c6c0, "e8 cb 3b 0c 00 85 c0 74 16");

// Tabelleneintrag 0x7f (Rückruf 0x42e540, 4, 0x40), danach 8 Byte ab Global 0x5634a4.
// FUNCTION: STTA 0x42e4d0
int __cdecl table_entry_set_7f_42e4d0() {
    return table_entry_call(0x7f, 0x42e540, 0x40, &re::global<uint8_t>(0x5634a4), 8) != 0;
}
RE_HOOK(0x42e4d0, table_entry_set_7f_42e4d0, "83 ec 34 8b 0d a8 34 56 00");

// Richtungsvektor aus Winkeln: (cos(w) * x - sin(w) * y, sin(w) * x + cos(w) * y, tan(a)) mit w = ang[2], a = ang[0],
// normiert nach out. v = (x, y). x87 bitgleich (sin bleibt ungerundet im Register), Länge von 0x53cac0 wird verworfen.
// FUNCTION: STTA 0x422fa0
__declspec(naked) void __cdecl dir_from_angles_422fa0(int, float*, float*, float*) {
    __asm {
        sub esp, 0xc
        push esi
        mov esi, [esp + 0x20]
        mov eax, [esi + 8]
        push eax
        mov eax, 0x53c9d0
        call eax
        mov ecx, [esi + 8]
        fstp dword ptr [esp + 0x24]
        push ecx
        mov eax, 0x53c9e0
        call eax
        mov eax, [esp + 0x20]
        mov edx, [esi]
        fld dword ptr [esp + 0x28]
        fmul dword ptr [eax]
        fld st(1)
        fmul dword ptr [eax + 4]
        push edx
        fsubp st(1), st(0)
        fstp dword ptr [esp + 0x10]
        fld dword ptr [esp + 0x2c]
        fmul dword ptr [eax + 4]
        fxch st(1)
        fmul dword ptr [eax]
        faddp st(1), st(0)
        fstp dword ptr [esp + 0x14]
        mov eax, 0x53c5b0
        call eax
        mov eax, [esp + 0x28]
        lea ecx, [esp + 0x10]
        fstp dword ptr [esp + 0x18]
        push eax
        push ecx
        mov edx, 0x53cac0
        call edx
        add esp, 0x14
        fstp st(0)
        pop esi
        add esp, 0xc
        ret
    }
}
RE_HOOK(0x422fa0, dir_from_angles_422fa0, "83 ec 0c 56 8b 74 24 20 8b 46 08");

// Punkt p in die Kamerasicht (camera_points_4f02a0: min/max, Rand g_float_55c4e4) klemmen.
// FUNCTION: STTA 0x42fd80
void __cdecl clamp_to_camera_42fd80(float* p) {
    float lo[3];
    float hi[3];
    camera_points_4f02a0(lo, hi);
    const double k = g_float_55c4e4;
    double v = static_cast<double>(lo[0]) + k;
    if (v > static_cast<double>(p[0])) p[0] = static_cast<float>(v);
    v = static_cast<double>(lo[1]) + k;
    if (v > static_cast<double>(p[1])) p[1] = static_cast<float>(v);
    v = static_cast<double>(hi[0]) - k;
    if (!(v >= static_cast<double>(p[0]))) p[0] = static_cast<float>(v);
    v = static_cast<double>(hi[1]) - k;
    if (!(v >= static_cast<double>(p[1]))) p[1] = static_cast<float>(v);
}
RE_HOOK(0x42fd80, clamp_to_camera_42fd80, "83 ec 18 8d 44 24 0c 8d 4c 24 00");

// Unter den 21 Einträgen ab +0x1f4 des Besitzers 0x4f0290 (Index 0x24 bis 0x38) den passenden Eintrag mit Ziel (+0x40)
// und Bit 0x800000 in +0x18 wählen. Die Indizes 0x24, 0x2a, 0x30 gewinnen sofort (Rückgabe +0x10 des Ziels), sonst gilt
// der größte Wert +0x54 (Rückgabe +0x40 des Eintrags).
// FUNCTION: STTA 0x42ce70
int __cdecl entry_pick_42ce70() {
    int result = 0;
    int best = -4;
    bool done = false;
    int* p = reinterpret_cast<int*>(global_5b7e90_field_94_4f0290() + 0x1f4);
    for (int idx = 0x24; idx < 0x24 + 0x15; ++idx, ++p) {
        void* e = as_ptr(*p);
        if (!e) continue;
        void* t = send_11a_49ad60(at<int>(e, 0x40));
        if (t && (at<uint32_t>(t, 0x18) & 0x800000) && !done) {
            if (idx == 0x24 || idx == 0x2a || idx == 0x30) {
                result = at<int>(t, 0x10);
                best = at<int>(e, 0x54);
                done = true;
            } else if (best < at<int>(e, 0x54)) {
                result = at<int>(e, 0x40);
                best = at<int>(e, 0x54);
            }
        }
    }
    return result;
}
RE_HOOK(0x42ce70, entry_pick_42ce70, "83 ec 08 53 55 56 33 ed 57 bf fc ff ff ff");

// Strahl: Richtung d normieren, Start p (z + Anhebung), Länge s, Linie über display_call_e4_426e30 zeichnen.
// Die Teilprodukte y und z werden wie im Original als float gespeichert, x bleibt ungerundet.
static int draw_dir_line(const float* p, const float* d, float s, float lift, int color) {
    float loc[6];
    vec3_normalize_to_53cac0(d, loc);
    loc[3] = p[0];
    loc[4] = p[1];
    const float ys = static_cast<float>(static_cast<double>(loc[1]) * static_cast<double>(s));
    const float zs = static_cast<float>(static_cast<double>(loc[2]) * static_cast<double>(s));
    const double xs = static_cast<double>(loc[0]) * static_cast<double>(s);
    loc[5] = static_cast<float>(static_cast<double>(p[2]) + static_cast<double>(lift));
    loc[0] = static_cast<float>(static_cast<double>(loc[3]) + xs);
    loc[1] = static_cast<float>(static_cast<double>(loc[4]) + static_cast<double>(ys));
    loc[2] = static_cast<float>(static_cast<double>(loc[5]) + static_cast<double>(zs));
    return display_call_e4_426e30(reinterpret_cast<int>(&loc[3]), reinterpret_cast<int>(&loc[0]), color);
}

// FUNCTION: STTA 0x427740
int __cdecl draw_dir_line_427740(const float* p, const float* d, float s) {
    return draw_dir_line(p, d, s, g_float_55c340, static_cast<int>(0xffff0000));
}
RE_HOOK(0x427740, draw_dir_line_427740, "83 ec 18 8b 4c 24 20 8d 44 24 00");

// Wie 0x427740, Farbe 0xff7070ff, Anhebung 0x55c3b0.
// FUNCTION: STTA 0x4277e0
int __cdecl draw_dir_line_4277e0(const float* p, const float* d, float s) {
    return draw_dir_line(p, d, s, g_float_55c3b0, static_cast<int>(0xff7070ff));
}
RE_HOOK(0x4277e0, draw_dir_line_4277e0, "83 ec 18 8b 4c 24 20 8d 44 24 00");

// Richtung (+0x90, +0x94, +0x98 = 0) aus dem Zielpunkt v und Objekt +0xc4 (+0x1c, +0x20) bestimmen, normieren; bei
// Länge ungleich 0 Nachrichten 0x17, 0x1f, 0x1b, Knoten (0x4a0630) anlegen, +0x3c = 4, +0xc4 = 0. 0 bei Bit 0x10 in
// +0x28, sonst 1.
// FUNCTION: STTA 0x424bf0
int __cdecl move_dir_set_424bf0(void* p, const float* v) {
    if (at<uint8_t>(p, 0x28) & 0x10) return 0;
    float* dir = &at<float>(p, 0x90);
    dir[0] = v[0] - at<float>(at<void*>(at<void*>(p, 0), 0xc4), 0x1c);
    const float y = v[1] - at<float>(at<void*>(at<void*>(p, 0), 0xc4), 0x20);
    at<int>(p, 0x98) = 0;
    dir[1] = y;
    const double len = vec3_normalize_53ca50(dir);
    if (len > static_cast<double>(g_volume_min) || len < static_cast<double>(g_volume_min)) {
        input_dispatch(at<int>(at<void*>(p, 0), 0xc8), 0x17, nullptr, nullptr);
        input_dispatch(at<int>(at<void*>(p, 0), 0xc8), 0x1f, dir, nullptr);
        input_dispatch(at<int>(at<void*>(p, 0), 0xc8), 0x1b, nullptr, nullptr);
        if (!at<int>(p, 0x88)) {
            at<void*>(p, 0x88) = list_node_add_33_4a0630(at<void*>(at<void*>(p, 0), 0xc4), 1, 0, 0);
        }
        at<int>(p, 0x3c) = 4;
        at<int>(p, 0xc4) = 0;
    }
    return 1;
}
RE_HOOK(0x424bf0, move_dir_set_424bf0, "56 8b 74 24 08 f6 46 28 10");

// Nachricht 0x235 mit einem 32-Byte-Block (Zähler +8, Flag +0x10, Summe +0x14) an das Ziel +0xcc.
// e == 0: Ziel ist a+0xf8 (bei Typ 0xc2 dessen +0xf8); e == 1: a selbst; sonst nichts. b: Block füllen, d: Index in die
// Tabelle global_5b7b3c (0x9c je Eintrag, Wert +0x24, mal Faktor nach c).
// FUNCTION: STTA 0x42df10
int __cdecl send_235_42df10(void* a, int b, int c, int d, int e) {
    int loc[8] = {};
    void* target;
    if (e == 0) {
        if (!a) return 0;
        target = at<void*>(a, 0xf8);
        if (!target) return 0;
        if (at<int>(target, 0x1c) == 0xc2) target = at<void*>(target, 0xf8);
    } else if (e != 1) {
        return 0;
    } else {
        target = a;
    }
    if (!target) return 0;
    if (b != 0) {
        bool go = true;
        if (d == 0x22) {
            ++loc[2];
        } else {
            loc[4] = 1;
            if (d == 0) go = false;
        }
        if (go) {
            void* row = as_ptr(global_5b7b3c_get() + d * 0x9c);
            if (row) {
                const double ival = static_cast<double>(at<int>(row, 0x24));
                double prod;
                if (c == 0xc0 && d == 0xd) {
                    prod = static_cast<double>(g_float_one) * static_cast<double>(g_float_55c484);
                } else if (c != 0xc0 && static_cast<uint32_t>(c) > 0xc5 && static_cast<uint32_t>(c) <= 0xc7) {
                    prod = static_cast<double>(g_float_55c33c) * ival;
                } else {
                    prod = static_cast<double>(g_float_one) * ival;
                }
                loc[5] += static_cast<int>(prod);
            }
        }
    }
    return input_dispatch(at<int>(target, 0xcc), 0x235, loc, nullptr);
}
RE_HOOK(0x42df10, send_235_42df10, "83 ec 20 b9 08 00 00 00 33 c0 57");

// Index des Namens in einer Tabelle von 26 Zuständen (Groß-/Kleinschreibung egal), sonst -1.
// FUNCTION: STTA 0x427880
int __cdecl state_name_index_427880(const char* name) {
    static const uint32_t names[26] = {0x5632dc, 0x5632d4, 0x5632cc, 0x5632c0, 0x5632a8, 0x5632a0, 0x563290,
                                       0x56327c, 0x563274, 0x56326c, 0x56325c, 0x56324c, 0x563240, 0x563230,
                                       0x563224, 0x563218, 0x56320c, 0x563200, 0x5631f8, 0x5631f0, 0x5631e4,
                                       0x5631d8, 0x5631cc, 0x5631c4, 0x5631b8, 0x56318c};
    for (int i = 0; i < 26; ++i) {
        if (strcmpi_crt(name, game_str(names[i])) == 0) return i;
    }
    return -1;
}
RE_HOOK(0x427880, state_name_index_427880, "83 ec 68 53 8b 5c 24 70");

// Bewegung p+0x198 = ((t * a17c * 0x55c308 + a188) * t + a194) usw. mit t = Zeit seit Start (+0x174, plus Frame-Dauer);
// 1 bei Ende (Dauer +0x178 < 0 oder t über Dauer und Dauer * 0x55c444), sonst Position setzen (Objekt +0x20, +0xc4
// +0x1c, Antwort der Nachricht 0x216 +0x18) und 0.
// FUNCTION: STTA 0x427010
int __cdecl motion_update_427010(void* p) {
    if (!(at<float>(p, 0x178) >= g_volume_min)) return 1;
    const double t = static_cast<double>(frame_seconds_avg()) + static_cast<double>(at<float>(p, 0x174));
    at<float>(p, 0x174) = static_cast<float>(t);
    if (t > static_cast<double>(at<float>(p, 0x178))) {
        const double m = static_cast<double>(at<float>(p, 0x178)) * static_cast<double>(g_float_55c444);
        if (t > m) return 1;
    }
    float* pos = &at<float>(p, 0x198);
    pos[0] =
        static_cast<float>(t * static_cast<double>(at<float>(p, 0x180)) + static_cast<double>(at<float>(p, 0x18c)));
    pos[1] =
        static_cast<float>(t * static_cast<double>(at<float>(p, 0x184)) + static_cast<double>(at<float>(p, 0x190)));
    pos[2] = static_cast<float>((t * static_cast<double>(at<float>(p, 0x17c)) * static_cast<double>(x7_const_55c308) +
                                 static_cast<double>(at<float>(p, 0x188))) *
                                    t +
                                static_cast<double>(at<float>(p, 0x194)));
    uint8_t* r = static_cast<uint8_t*>(as_ptr(input_dispatch(at<int>(at<void*>(p, 0), 0xcc), 0x216, nullptr, nullptr)));
    void* obj = at<void*>(p, 0);
    std::memcpy(&at<float>(obj, 0x20), pos, 12);
    std::memcpy(&at<float>(at<void*>(at<void*>(p, 0), 0xc4), 0x1c), pos, 12);
    std::memcpy(r + 0x18, pos, 12);
    return 0;
}
RE_HOOK(0x427010, motion_update_427010, "56 8b 74 24 08 d9 86 78 01 00 00");

// ---- Paket w10_0 (Funktionen bis 400 Byte)
namespace {
auto* const effect_spawn_pair_4a4a00 =
    re::orig<int __cdecl(void*, void*, int, int, void*, const int*, int, int)>(0x4a4a00);
auto* const dispatch_23d_repeat_49b590 = re::orig<int __cdecl(int, int, int)>(0x49b590);
auto* const field1c_not_10_1b = re::orig<int __cdecl(void*)>(0x423720);
auto* const fpu_cos = re::orig<float __cdecl(float)>(0x53c9d0);
auto* const sqrt_guarded_53c9f0 = re::orig<double __cdecl(float)>(0x53c9f0);
const float& g_float_55c3d4 = re::global<const float>(0x55c3d4);
const float& g_float_55c358 = re::global<const float>(0x55c358);
const float& const_55c34c = re::global<const float>(0x55c34c);
const float& g_float_55c42c = re::global<const float>(0x55c42c);
const float& g_float_55c49c = re::global<const float>(0x55c49c);
const float& g_float_55c428 = re::global<const float>(0x55c428);
const float& g_float_55c318 = re::global<const float>(0x55c318);
}  // namespace

// Für jede der count Kennungen in ids den Eintrag über 0x49ad60 suchen und, wenn vorhanden, mit list_1f0_add_if_42c9c0
// (a, Eintrag, c) eintragen. Rückgabe immer 1.
// FUNCTION: STTA 0x42c960
int __cdecl list_1f0_add_ids_42c960(void* a, uint32_t count, const int* ids, int c) {
    for (uint32_t i = 0; i < count; ++i) {
        void* e = send_11a_49ad60(ids[i]);
        if (e) list_1f0_add_if_42c9c0(a, e, c);
    }
    return 1;
}
RE_HOOK(0x42c960, list_1f0_add_ids_42c960, "8b 44 24 08 85 c0 76 44 53 8b 5c 24 14");

// Wert aus mode_value_42e260; bei Kennung 0xc2 wird sie durch das Ergebnis der Nachricht 0x426 am Eintrag *a2 ersetzt
// (kein Eintrag: Rückgabe 0). Dann dispatch_23d_repeat_49b590(a1, Kennung, Wert).
// FUNCTION: STTA 0x42bdc0
int __cdecl dispatch_23d_with_mode_42bdc0(int a1, void* a2, int a3, int a4) {
    const int mode = mode_value_42e260(a2, a3, a4);
    int id = a3;
    if (a3 == 0xc2) {
        void* e = list_find_by_id_423880(at<void*>(a2, 0), 0xc2, 1);
        if (!e) return 0;
        id = input_dispatch(at<int>(e, 0xcc), 0x426, nullptr, nullptr);
    }
    return dispatch_23d_repeat_49b590(a1, id, mode);
}
RE_HOOK(0x42bdc0, dispatch_23d_with_mode_42bdc0, "8b 44 24 10 53 56 8b 74 24 14");

// Richtungsvektor von a1+0x20 zum Punkt a2 (Länge d = Abstand mal 0x55c3d4), Neigungsanteil k (Wurfbahn mit 0x55c308),
// dann zwei Effekte über effect_spawn_pair_4a4a00, je nach a3 mit anderen Farben. Rückgabe wie dieser. Das Original
// legt Zwischenwerte auch im Argumentplatz von a1 ab (ohne Wirkung für den Aufrufer).
// FUNCTION: STTA 0x42bc90
int __cdecl effect_spawn_pair_vec_42bc90(void* a1, const float* a2, int a3) {
    float* apos = &at<float>(a1, 0x20);
    const double dx0 = static_cast<double>(a2[0]) - static_cast<double>(apos[0]);
    const double dy0 = static_cast<double>(a2[1]) - static_cast<double>(at<float>(a1, 0x24));
    const float sum = static_cast<float>(dy0 * dy0 + dx0 * dx0);
    const double dist = sqrt_guarded_53c9f0(sum) * static_cast<double>(g_float_55c3d4);
    const double k = dist > static_cast<double>(g_float_55c358)
                         ? static_cast<double>(g_float_55c42c) / (dist * static_cast<double>(const_55c34c))
                         : static_cast<double>(g_float_55c49c);
    const float nx = static_cast<float>((static_cast<double>(a2[0]) - static_cast<double>(apos[0])) / dist);
    const float ny = static_cast<float>((static_cast<double>(a2[1]) - static_cast<double>(at<float>(a1, 0x24))) / dist);
    const double nz0 = (static_cast<double>(a2[2]) - static_cast<double>(at<float>(a1, 0x28))) / dist;
    const double t3 = nz0 - k * dist * static_cast<double>(x7_const_55c308);
    const float t3f = static_cast<float>(t3);
    float loc[9];
    loc[0] = nx;
    loc[1] = ny;
    loc[2] = t3f;
    loc[3] = static_cast<float>(static_cast<double>(nx) * dist);
    loc[4] = static_cast<float>(static_cast<double>(ny) * dist);
    loc[5] = static_cast<float>(-t3 * dist);
    loc[6] = static_cast<float>(static_cast<double>(nx) * dist);
    loc[7] = static_cast<float>(static_cast<double>(ny) * dist);
    loc[8] = static_cast<float>(static_cast<double>(t3f) * dist);
    if (a3 != 0)
        return effect_spawn_pair_4a4a00(apos, &loc[6], static_cast<int>(0xffcd0000u), static_cast<int>(0xffff0000u),
                                        const_cast<float*>(a2), reinterpret_cast<const int*>(&loc[3]),
                                        static_cast<int>(0xff0000cdu), static_cast<int>(0xff0000cdu));
    return effect_spawn_pair_4a4a00(apos, &loc[0], static_cast<int>(0xff808080u), static_cast<int>(0xffe1e1e1u),
                                    const_cast<float*>(a2), reinterpret_cast<const int*>(&loc[3]),
                                    static_cast<int>(0xff6464cdu), static_cast<int>(0xffc4c4c4u));
}
RE_HOOK(0x42bc90, effect_spawn_pair_vec_42bc90, "83 ec 24 53 8b 5c 24 2c 56");

// Index des Namens in der Tabelle der 30 Animationsnamen (passive, stealthwalk, running, ...; Zeiger ab 0x5632dc), ohne
// Beachtung der Groß-/Kleinschreibung; -1, wenn nicht gefunden.
// FUNCTION: STTA 0x427990
int __cdecl anim_name_index_427990(const char* name) {
    static const uint32_t names[30] = {0x5632dc, 0x5632d4, 0x5632cc, 0x5632c0, 0x5632a8, 0x5632a0, 0x563290, 0x56327c,
                                       0x563274, 0x56326c, 0x56325c, 0x56324c, 0x563240, 0x563230, 0x563224, 0x563218,
                                       0x56320c, 0x563200, 0x5631f8, 0x5631f0, 0x5631e4, 0x5631d8, 0x5631cc, 0x5631c4,
                                       0x5631b8, 0x563308, 0x5632f8, 0x5632f0, 0x5632e4, 0x56318c};
    for (int i = 0; i < 30; ++i) {
        if (strcmpi_crt(name, reinterpret_cast<const char*>(names[i])) == 0) return i;
    }
    return -1;
}
RE_HOOK(0x427990, anim_name_index_427990, "83 ec 78 53 8b 9c 24 80 00 00 00 56");

// 1, wenn a1 (Bits 0 und 1 von +0x64 unter 2) das Ziel a2 sieht: a2 hat Typ ungleich 0x15 und 0x19 und
// field1c_not_10_1b, der Abstand zum Quadrat ist unter 0x55c428, beide haben +0xc4, und das Skalarprodukt der Richtung
// zu a2 mit dem Vektor +0x34 von a2 (Betrag) ist größer als cos(pi).
// FUNCTION: STTA 0x423740
int __cdecl object_near_and_aligned_423740(void* a1, void* a2) {
    if ((at<uint32_t>(a1, 0x64) & 3) >= 2) return 0;
    if (!field1c_not_10_1b(a2)) return 0;
    const int type = at<int>(a2, 0x1c);
    if (type == 0x15 || type == 0x19) return 0;
    void* o = at<void*>(a1, 0);
    const double ex = static_cast<double>(at<float>(a2, 0x20)) - static_cast<double>(at<float>(o, 0x20));
    const double ey = static_cast<double>(at<float>(a2, 0x24)) - static_cast<double>(at<float>(o, 0x24));
    const double ez = static_cast<double>(at<float>(a2, 0x28)) - static_cast<double>(at<float>(o, 0x28));
    const float dx = static_cast<float>(ex);
    const float dy = static_cast<float>(ey);
    const float dz = static_cast<float>(ez);
    const double sum = ez * static_cast<double>(dz) + static_cast<double>(dy) * static_cast<double>(dy) +
                       static_cast<double>(dx) * static_cast<double>(dx);
    if (sum >= static_cast<double>(g_float_55c428)) return 0;
    if (!at<int>(o, 0xc4)) return 0;
    if (!at<int>(a2, 0xc4)) return 0;
    float v[3];
    v[0] = at<float>(a2, 0x20) - at<float>(o, 0x20);
    v[1] = at<float>(a2, 0x24) - at<float>(o, 0x24);
    v[2] = at<float>(a2, 0x28) - at<float>(o, 0x28);
    vec3_normalize_53ca50(v);
    void* c4 = at<void*>(a2, 0xc4);
    const double dot = static_cast<double>(v[2]) * static_cast<double>(at<float>(c4, 0x3c)) +
                       static_cast<double>(v[1]) * static_cast<double>(at<float>(c4, 0x38)) +
                       static_cast<double>(v[0]) * static_cast<double>(at<float>(c4, 0x34));
    float df = static_cast<float>(dot);
    if (!(dot >= static_cast<double>(g_volume_min))) df = -df;
    const double c = fpu_cos(3.1415927f);
    return !(c >= static_cast<double>(df)) ? 1 : 0;
}
RE_HOOK(0x423740, object_near_and_aligned_423740, "83 ec 0c 56 57 8b 7c 24 18 8b 47 64");

// Beim Objekt **a1 (Ziel +0xcc, Nachricht 0x216 liefert die Quelle) die Flagge 0x2000000 in +0xc löschen (a3 != 0) oder
// setzen (a3 == 0) und die 16 Byte ab +0x128 aus der Quelle kopieren; Ziele: bei Kind vom Typ 0xc2 die Ergebnisse der
// Nachrichten 0x427 und 0x428, sonst Wert +8 des ersten Knotens der Liste Kind+0x30. a2 ungenutzt.
// FUNCTION: STTA 0x42a520
void __cdecl flag_2000000_copy_128_42a520(void** a1, int, int a3) {
    void* dst_a = nullptr;
    void* dst_b = nullptr;
    const int owner_target = at<int>(*a1, 0xcc);
    if (!owner_target) return;
    const int src_i = input_dispatch(owner_target, 0x216, nullptr, nullptr);
    if (!src_i) return;
    void* src = as_ptr(src_i);
    void* first = list_first(&at<uint8_t>(*a1, 0xd0));
    if (!first) return;
    if (at<int>(first, 0x1c) == 0xc2) {
        const int x = input_dispatch(at<int>(first, 0xcc), 0x427, nullptr, nullptr);
        if (x) dst_a = as_ptr(input_dispatch(at<int>(as_ptr(x), 0xcc), 0x216, nullptr, nullptr));
        const int y = input_dispatch(at<int>(first, 0xcc), 0x428, nullptr, nullptr);
        if (y) dst_b = as_ptr(input_dispatch(at<int>(as_ptr(y), 0xcc), 0x216, nullptr, nullptr));
    } else {
        void* n = list_first(&at<uint8_t>(first, 0x30));
        if (!n) return;
        dst_a = at<void*>(n, 8);
    }
    for (void* dst : {dst_a, dst_b}) {
        if (!dst) continue;
        uint32_t v = at<uint32_t>(dst, 0xc);
        v = a3 ? (v & 0xfdffffffu) : (v | 0x2000000u);
        at<uint32_t>(dst, 0xc) = v;
        for (int i = 0; i < 4; ++i) at<uint32_t>(dst, 0x128 + 4 * i) = at<uint32_t>(src, 0x128 + 4 * i);
    }
}
RE_HOOK(0x42a520, flag_2000000_copy_128_42a520, "53 55 56 57 8b 7c 24 14 33 f6 33 db");

// Bereinigt die Liste der bis zu drei Ziele (Zähler +0x1dc, Einträge ab +0x1e0): Einträge ohne Objekt, ohne Bit 0x800
// im Typfeld oder mit Abstand zum Quadrat ab 0x55c318 werden gelöscht, die Lücken von hinten aufgefüllt (ohne die
// Quelle zu leeren). Bei leerer Liste: Bit 0x400 in +0x28 löschen, ohne Bit 0x4000 Bit 0x1000 setzen, +0x1b8 = 1.0, Bit
// 0x2000000 am Objekt der Nachricht 0x216; +0x68 = 0.5 bei Modus 0 (+0x64 & 3), sonst 1.0. Rückgabe 1.
// FUNCTION: STTA 0x42a290
int __cdecl target_list_prune_42a290(void* p) {
    const uint32_t count = at<uint32_t>(p, 0x1dc);
    int* arr = &at<int>(p, 0x1e0);
    for (uint32_t i = 0; i < count; ++i) {
        void* e = send_11a_49ad60(arr[i]);
        if (!e) continue;
        bool drop;
        void* t = at<void*>(at<void*>(at<void*>(e, 0xcc), 0x2c), 8);
        if ((at<uint32_t>(t, 0x28) & 0x800) == 0) {
            drop = true;
        } else {
            void* o = at<void*>(p, 0);
            const double dx = static_cast<double>(at<float>(e, 0x20)) - static_cast<double>(at<float>(o, 0x20));
            const double dy = static_cast<double>(at<float>(e, 0x24)) - static_cast<double>(at<float>(o, 0x24));
            const double dz = static_cast<double>(at<float>(e, 0x28)) - static_cast<double>(at<float>(o, 0x28));
            drop = dz * dz + dy * dy + dx * dx >= static_cast<double>(g_float_55c318);
        }
        if (drop) {
            arr[i] = 0;
            at<int>(p, 0x1dc) -= 1;
        }
    }
    for (uint32_t i = 0; i < count; ++i) {
        if (arr[i] != 0) continue;
        for (uint32_t j = i + 1; j < 3; ++j) {
            if (arr[j] != 0) {
                arr[i] = arr[j];
                break;
            }
        }
    }
    if (at<int>(p, 0x1dc) == 0) {
        uint32_t f = at<uint32_t>(p, 0x28) & 0xfffffbffu;
        at<uint32_t>(p, 0x28) = f;
        if ((f & 0x4000) == 0) {
            const int r = input_dispatch(at<int>(at<void*>(p, 0), 0xcc), 0x216, nullptr, nullptr);
            at<uint32_t>(p, 0x28) |= 0x1000;
            at<uint32_t>(p, 0x1b8) = 0x3f800000;
            if (r) at<uint32_t>(as_ptr(r), 0xc) |= 0x2000000;
        }
        at<uint32_t>(p, 0x68) = (at<uint32_t>(p, 0x64) & 3) == 0 ? 0x3f000000u : 0x3f800000u;
    }
    return 1;
}
RE_HOOK(0x42a290, target_list_prune_42a290, "53 56 8b 74 24 0c 57");

// Verhältnis aus Summe und Teiler: Anfangswert ist +0x98 des ersten Knotens in b+0xe0; sucht den ersten Knoten der
// Liste
// **a1+0xe0, dessen Kennung (+0x1c) in der Tabelle von 0x49ab00 (Liste bei +0x84 + b[0x1c] * 0x9c) vorkommt und dessen
// +0x68 nicht negativ ist; Summe += +0x68 * +0x98, Teiler = mode_value_42e260 * Wert +0x58 aus der Tabelle 0x4b08d0.
// Rückgabe Summe / Teiler, bei Teiler <= 0 die Summe, ohne Treffer 0x55c324.
// FUNCTION: STTA 0x42dab0
double __cdecl list_e0_ratio_42dab0(void** a1, void* b) {
    float acc = 0.0f;
    void* first = list_first(&at<uint8_t>(b, 0xe0));
    if (first) acc = at<float>(first, 0x98);
    void* tbl_owner = send_122_49ab00();
    void* it = list_first(&at<uint8_t>(*a1, 0xe0));
    while (true) {
        if (!it) return static_cast<double>(g_volume_min);
        uint8_t* L = &at<uint8_t>(at<void*>(tbl_owner, 0xa0), 0x84 + at<int>(b, 0x1c) * 0x9c);
        for (void* e = list_first(L); e; e = list_next(L, e)) {
            if (at<int>(at<void*>(e, 8), 0) == at<int>(it, 0x1c) && at<int>(it, 0x68) >= 0) {
                acc = static_cast<float>(static_cast<double>(at<int>(it, 0x68)) *
                                             static_cast<double>(at<float>(it, 0x98)) +
                                         static_cast<double>(acc));
                const uint32_t m = static_cast<uint32_t>(mode_value_42e260(a1, at<int>(b, 0x1c), at<int>(*a1, 0x1c)));
                void* tab = as_ptr(global_5b7b3c_get());
                const float mf = static_cast<float>(static_cast<double>(m));
                const double denom =
                    static_cast<double>(mf) * static_cast<double>(at<float>(tab, 0x58 + at<int>(it, 0x1c) * 0x9c));
                if (!(denom > static_cast<double>(g_volume_min))) return static_cast<double>(acc);
                return static_cast<double>(acc) / denom;
            }
        }
        it = list_next(&at<uint8_t>(*a1, 0xe0), it);
    }
}
RE_HOOK(0x42dab0, list_e0_ratio_42dab0, "83 ec 0c 53 8b 5c 24 18 55 56");

// Sucht in der Liste (Kind von a1+0xf8, bei Typ 0xc2 dessen +0xf8) +0xe0 den ersten Knoten mit +0x68 > 0, dessen
// Kennung in der Tabelle von 0x49ab00 steht, schickt die Nachricht 0x113 (Struktur mit Kennung, Besitzer +0x14,
// a1+0xe0, a1) an 0x5b7ec4 und zählt +0x68 herunter. Rückgabe: Ergebnis der Nachricht (0 bei Misserfolg oder wenn
// list_has_entries gesetzt).
// FUNCTION: STTA 0x42e050
int __cdecl entry_consume_dispatch_113_42e050(void* a1) {
    if (list_has_entries_42e310(a1)) return 0;
    void* tbl = send_122_49ab00();
    void* owner = at<void*>(a1, 0xf8);
    if (!owner) return 0;
    if (at<int>(owner, 0x1c) == 0xc2) owner = at<void*>(owner, 0xf8);
    if (!owner) return 0;
    uint8_t* owner_list = &at<uint8_t>(owner, 0xe0);
    void* s = list_first(owner_list);
    while (s) {
        uint8_t* L = &at<uint8_t>(at<void*>(tbl, 0xa0), 0x84 + at<int>(a1, 0x1c) * 0x9c);
        for (void* e = list_first(L); e; e = list_next(L, e)) {
            if (at<int>(at<void*>(e, 8), 0) == at<int>(s, 0x1c) && at<int>(s, 0x68) > 0) {
                int st[16] = {};
                st[0] = at<int>(s, 0x1c);
                st[1] = at<int>(owner, 0x14);
                st[8] = static_cast<int>(reinterpret_cast<intptr_t>(&at<uint8_t>(a1, 0xe0)));
                st[9] = static_cast<int>(reinterpret_cast<intptr_t>(a1));
                st[10] = 1;
                const int r = input_dispatch(global_5b7ec4_get(), 0x113, st, nullptr);
                if (!r) return 0;
                at<int>(s, 0x68) -= 1;
                return r;
            }
        }
        s = list_next(owner_list, s);
    }
    return 0;
}
RE_HOOK(0x42e050, entry_consume_dispatch_113_42e050, "83 ec 40 53 55 56 57 8b 7c 24 54");

// ---- Paket w11_8
namespace {
auto* const list_push_front = re::orig<int __cdecl(void*, void*)>(0x53c0c0);
auto* const list_take_first = re::orig<void* __cdecl(void*)>(0x53c100);
auto* const list_remove = re::orig<int __cdecl(void*)>(0x53c030);
auto* const bt_message = re::orig<void __cdecl(const char*, ...)>(0x531e60);
auto* const tess_node_recycle_53e5b0 = re::orig<int __cdecl(void*)>(0x53e5b0);
auto* const global_5b7f14_get = re::orig<int __cdecl()>(0x4f0080);
auto* const global_5b7ee4_get = re::orig<int __cdecl()>(0x4eff80);
auto* const table_5bb148_int = re::orig<int __cdecl(int)>(0x4febf0);
auto* const table_5bb148_float = re::orig<float __cdecl(int)>(0x4fec10);
auto* const fpu_sin = re::orig<float __cdecl(float)>(0x53c9e0);
auto* const quat_mul_53cef0 = re::orig<void __cdecl(const float*, const float*, float*)>(0x53cef0);
auto* const quat_to_matrix4_53cb90 = re::orig<void __cdecl(float*, const float*)>(0x53cb90);
auto* const quat_rotate_vec3_53d050 = re::orig<float* __cdecl(const float*, const float*, float*)>(0x53d050);
const float& g_float_55c4b0 = re::global<const float>(0x55c4b0);
const float& g_float_55c4b8 = re::global<const float>(0x55c4b8);
const float& g_const_55c4cc = re::global<const float>(0x55c4cc);
const float& g_float_55c3f4 = re::global<const float>(0x55c3f4);
}  // namespace

// Feuer-Partikel ("[GIB] ... fire part") für Objekt a2 anlegen oder verlängern: Hat ein Eintrag der Liste a1+0x28 schon
// die Kennung +0x10 des Unterobjekts (+0x24), wird dessen Zeit (+0xc) um Frame-Dauer mal a3 erhöht. Sonst Eintrag (0x24
// Byte) aus der Freiliste a1+0x30 oder neu anlegen, Lage relativ zum Unterobjekt eintragen, Emitter 0x1c13 bei 0x5b7ee4
// erzeugen (Antwort nach +0x14, bei Fehlschlag Eintrag löschen).
// FUNCTION: STTA 0x42eb90
void __cdecl gib_fire_part_create_42eb90(void* a1, void* a2, float a3) {
    global_5b7f14_get();
    void* list = &at<uint8_t>(a1, 0x28);
    for (void* n = list_first(list); n; n = list_next(list, n)) {
        const int id = at<int>(at<void*>(a2, 0x24), 0x10);
        at<int>(n, 8) = id;
        if (id != 0) {
            at<float>(n, 0xc) = frame_seconds_avg() * a3 + at<float>(n, 0xc);
            return;
        }
    }
    void* f = list_take_first(&at<uint8_t>(a1, 0x30));
    if (!f) {
        f = heap_alloc(g_main_heap, 0x24);
        if (!f) {
            bt_message(reinterpret_cast<const char*>(0x563534));
            return;
        }
    }
    list_push_front(list, f);
    at<int>(f, 8) = at<int>(at<void*>(a2, 0x24), 0x10);
    at<float>(f, 0xc) = frame_seconds_avg() * a3;
    at<int>(f, 0x10) = at<int>(a2, 0x28);
    at<float>(f, 0x18) = at<float>(a2, 0) - at<float>(at<void*>(a2, 0x24), 0x20);
    at<float>(f, 0x1c) = at<float>(a2, 4) - at<float>(at<void*>(a2, 0x24), 0x24);
    at<float>(f, 0x20) = at<float>(a2, 8) - at<float>(at<void*>(a2, 0x24), 0x28);
    // Nachrichtenblock für 0x1c13 (28 Wörter); Wörter 1 bis 6 füllt die Antwort auf 0x24d.
    uint32_t c[28] = {};
    c[7] = 0;
    c[8] = 0;
    c[9] = 0x3f800000;
    c[10] = 0x3ecccccd;
    c[11] = 0x40000000;
    c[12] = 0x3ecccccd;
    c[13] = 0x3f333333;
    c[14] = 0x3dcccccd;
    c[15] = 0x3dcccccd;
    input_dispatch(at<int>(at<void*>(a2, 0x24), 0xcc), 0x24d, &c[1], nullptr);
    c[16] = static_cast<uint32_t>(table_5bb148_int(0xf));
    c[17] = static_cast<uint32_t>(static_cast<int>(static_cast<int64_t>(table_5bb148_float(0xf))));
    at<float>(c, 0x48) = at<float>(f, 0xc) * g_float_55c4b0;
    c[19] = 0x40200000;
    c[25] = 0xc0400000;
    c[26] = 0x40400000;
    c[23] = 0x3dcccccd;
    c[24] = 0x3f333333;
    c[27] = 0x3f4ccccd;
    c[20] = 0;
    c[21] = 0;
    c[22] = 0x40000000;
    c[0] = 0x20e2;
    const int emitter = input_dispatch(global_5b7ee4_get(), 0x1c13, c, nullptr);
    at<int>(f, 0x14) = emitter;
    if (emitter == 0) {
        bt_message(reinterpret_cast<const char*>(0x563508));
        list_delete(f);
    }
}
RE_HOOK(0x42eb90, gib_fire_part_create_42eb90, "83 ec 74 53 55 56 57 e8 e4 14 0c 00");

// Zeit +8 des Partikels a2 um die Frame-Dauer erhöhen; a1+0x3c auf 0, wenn a1+0x38 nicht unter 0x55c340 liegt. Über
// 0x55c340: Emitter (+0xc) abbauen, Partikel aus der Liste nehmen und in die Freiliste (a2+0x10)+0x20 stellen, Rückgabe
// 0. Über 1.0: Alpha (Emitter +0xdc) = (Zeit minus 1.0) mal 0x55c4b8, abgeschnitten, um 24 Bit nach oben. Sonst
// Rückgabe 1.
// FUNCTION: STTA 0x42f0b0
int __cdecl gib_fire_part_update_42f0b0(void* a1, void* a2) {
    at<float>(a2, 8) = frame_seconds_avg() + at<float>(a2, 8);
    if (at<float>(a1, 0x38) >= g_float_55c340) at<int>(a1, 0x3c) = 0;
    if (at<float>(a2, 8) > g_float_55c340) {
        tess_node_recycle_53e5b0(at<void*>(a2, 0xc));
        list_remove(a2);
        list_push_front(&at<uint8_t>(at<void*>(a2, 0x10), 0x20), a2);
        return 0;
    }
    if (at<float>(a2, 8) > g_float_one) {
        const float v = (at<float>(a2, 8) - g_float_one) * g_float_55c4b8;
        at<int>(at<void*>(a2, 0xc), 0xdc) = static_cast<int>(static_cast<int64_t>(v));
        at<uint32_t>(at<void*>(a2, 0xc), 0xdc) <<= 24;
    }
    return 1;
}
RE_HOOK(0x42f0b0, gib_fire_part_update_42f0b0, "56 8b 74 24 0c e8 56 4e 10 00");

// Ausrichtung a neu berechnen: Quaternion a+0x58 = Dreh(a+0x4c um Z) mal Dreh(a+0x48 um X) (Winkel mal 0x55c4cc),
// daraus Matrix: Achsen a+0x74 (-Zeile 1), a+0x68 (Zeile 2), a+0x80 (Zeile 0), normalisiert. Dann Quaternion um
// a+0x3c-Achse und a+0x3c-Anteil nach Frame-Dauer, am Ende a+0x10 mit zwei Frame-Dauer-Drehungen (um a+0x80-Achse und
// Z) gedreht. Rückgabe: Ergebnis des letzten quat_rotate_vec3_53d050.
// FUNCTION: STTA 0x42f860
float* __cdecl orientation_update_42f860(void* a) {
    const float k = g_const_55c4cc;
    float q1[4], q2[4], q3[4], qb[4], m[16];
    float* qa = &at<float>(a, 0x58);
    q1[0] = fpu_sin(at<float>(a, 0x48) * k);
    q1[1] = 0.0f;
    q1[2] = 0.0f;
    q1[3] = fpu_cos(at<float>(a, 0x48) * k);
    q2[0] = 0.0f;
    q2[1] = 0.0f;
    q2[2] = fpu_sin(at<float>(a, 0x4c) * k);
    q2[3] = fpu_cos(at<float>(a, 0x4c) * k);
    quat_mul_53cef0(q2, q1, qa);
    quat_to_matrix4_53cb90(m, qa);
    float* ax1 = &at<float>(a, 0x74);
    float* ax2 = &at<float>(a, 0x68);
    float* ax0 = &at<float>(a, 0x80);
    ax1[0] = -m[4];
    ax1[1] = -m[5];
    ax0[1] = m[1];
    ax0[2] = m[2];
    ax0[0] = m[0];
    ax1[2] = -m[6];
    ax2[0] = m[8];
    ax2[1] = m[9];
    ax2[2] = m[10];
    vec3_normalize_53ca50(ax1);
    vec3_normalize_53ca50(ax2);
    vec3_normalize_53ca50(ax0);
    const float f = at<float>(a, 0x3c) * g_float_55c3f4 * x7_const_55c308;
    const float s = fpu_sin(f);
    q3[0] = s * ax1[0];
    q3[1] = s * ax1[1];
    q3[2] = s * ax1[2];
    q3[3] = fpu_cos(f);
    std::memcpy(qb, qa, sizeof qb);
    quat_mul_53cef0(q3, qb, qa);
    const float s1 = fpu_sin(frame_seconds_avg() * at<float>(a, 0x38) * k);
    q1[0] = s1 * ax0[0];
    q1[1] = s1 * ax0[1];
    q1[2] = s1 * ax0[2];
    q1[3] = fpu_cos(frame_seconds_avg() * at<float>(a, 0x38) * k);
    q2[2] = fpu_sin(frame_seconds_avg() * at<float>(a, 0x3c) * k);
    q2[0] = 0.0f;
    q2[1] = 0.0f;
    q2[3] = fpu_cos(frame_seconds_avg() * at<float>(a, 0x3c) * k);
    float* v = &at<float>(a, 0x10);
    quat_rotate_vec3_53d050(q1, v, v);
    return quat_rotate_vec3_53d050(q2, v, v);
}
RE_HOOK(0x42f860, orientation_update_42f860, "81 ec 84 00 00 00 53 55 56");

// ---- Paket w13_0 (Funktionen bis 800 Byte)
namespace {
auto* const crt_rand_54e0bf = re::orig<int __cdecl()>(0x54e0bf);
auto* const list_d0_add_entry_538f00 =
    re::orig<void* __cdecl(int, int, const int*, int, int, int, const int*, uint32_t)>(0x538f00);
auto* const fields58_5c_set_538ee0 = re::orig<void* __cdecl(void*, int, int)>(0x538ee0);
auto* const id_in_set_41f9f0 = re::orig<int __cdecl(int)>(0x41f9f0);
auto* const dispatch_723_if_marked_4a7270 = re::orig<int __cdecl()>(0x4a7270);
const float& g_float_55c320 = re::global<const float>(0x55c320);
const float& g_const_55c32c = re::global<const float>(0x55c32c);
const float& g_float_55c338 = re::global<const float>(0x55c338);
const float& g_float_55c4ac = re::global<const float>(0x55c4ac);
int float_bits_w13(float f) {
    int i;
    std::memcpy(&i, &f, sizeof i);
    return i;
}
}  // namespace

// Zwei Argumente, das erste ungenutzt. Würfelt einmal (Ergebnis verworfen), legt einen Listeneintrag (Typ 6, Position
// aus b, Größe b+0x28 * 0x55c320) über 0x538f00 an und setzt den Rückruf 0x42f150. Rückgabe: Ergebnis des
// Rückruf-Setzens, sonst 0.
// FUNCTION: STTA 0x42eae0
void* __cdecl effect_entry_spawn_42eae0(int, void* b) {
    float loc[7];
    loc[0] = at<float>(b, 0);
    loc[1] = at<float>(b, 4);
    loc[2] = at<float>(b, 8);
    loc[3] = 0;
    loc[4] = 0;
    loc[5] = 0;
    loc[6] = 1.0f;
    crt_rand_54e0bf();
    const float size = at<float>(b, 0x28) * g_float_55c320;
    const int id = table_5bb148_int(6);
    void* e = list_d0_add_entry_538f00(global_5b7f14_get(), id, reinterpret_cast<const int*>(loc), float_bits_w13(size),
                                       float_bits_w13(size), 0x3f800000, nullptr, 0x100888);
    if (!e) return nullptr;
    return fields58_5c_set_538ee0(e, 0x42f150, 0);
}
RE_HOOK(0x42eae0, effect_entry_spawn_42eae0, "83 ec 20 56 8b 74 24 2c 8b c6");

// Meldet (Nachricht 0x283) dem Besitzer Bit 8 beim ersten Unterschreiten von 0x55c32c durch das Verhältnis Wert +0x80
// zu +0x268 (bzw. +0x84 zu +0x25c, je nach Typ) und, bei *q < 0 mit Zufall unter 10 von 100, Bit 0x8000.
// FUNCTION: STTA 0x42c760
int __cdecl low_health_notify_42c760(void* p, const float* q) {
    if (!(at<uint32_t>(p, 0x2c) & 0x800)) {
        void* obj = at<void*>(p, 0);
        const int in_set = id_in_set_41f9f0(at<int>(obj, 0x1c));
        obj = at<void*>(p, 0);
        float ratio;
        if (in_set == 0)
            ratio = at<float>(obj, 0x80) / at<float>(p, 0x268);
        else
            ratio = at<float>(obj, 0x84) / at<float>(p, 0x25c);
        if (!(ratio >= g_const_55c32c)) {
            at<uint32_t>(p, 0x2c) |= 0x800;
            return input_dispatch(at<int>(obj, 0xcc), 0x283, reinterpret_cast<void*>(8), nullptr);
        }
    }
    const float v = *q;
    if (!(v >= g_volume_min)) {
        const int r = crt_rand_54e0bf();
        if (r % 100 < 10)
            return input_dispatch(at<int>(at<void*>(p, 0), 0xcc), 0x283, reinterpret_cast<void*>(0x8000), nullptr);
        return r / 100;
    }
    // Original: Rückgabe ist das FPU-Statuswort des Vergleichs (Bit 8 kleiner, Bit 10 unordnet, Bit 14 gleich).
    return (v < g_volume_min ? 0x100 : 0) | (v != v ? 0x400 : 0) | (v == g_volume_min ? 0x4000 : 0);
}
RE_HOOK(0x42c760, low_health_notify_42c760, "56 8b 74 24 08 8b 46 2c f6 c4 08");

// Sucht in der Liste +0xd0 des Objekts den ersten Eintrag mit Schlüssel (mode == 1: +0x1c, sonst +0x10) gleich key, der
// für bestimmte Typen (0x64, 0x65, 0x5e, 0x5f, 0x6a, 0x6b) zusätzlich über 0x42cf10 erlaubt sein muss, und setzt ihn
// nach vorn (Nachrichten 0x247 an den bisherigen ersten, 0x246 an den neuen). Rückgabe: der Eintrag, sonst 0.
// FUNCTION: STTA 0x423930
void* __cdecl list_select_entry_423930(void* p, int key, int mode) {
    void* first = list_first(&at<uint8_t>(at<void*>(p, 0), 0xd0));
    void* n = first;
    if (n) {
        for (;;) {
            const int k = mode == 1 ? at<int>(n, 0x1c) : at<int>(n, 0x10);
            if (k == key) {
                const int id = at<int>(at<void*>(p, 0), 0x1c);
                const bool restricted =
                    id == 0x64 || id == 0x65 || id == 0x5e || id == 0x5f || id == 0x6a || id == 0x6b;
                if (!restricted || command_allowed_42cf10(id, 0, at<int>(n, 0x1c)) == 1) break;
            }
            n = list_next(&at<uint8_t>(at<void*>(p, 0), 0xd0), n);
            if (!n) {
                dispatch_723_if_marked_4a7270();
                return nullptr;
            }
        }
        input_dispatch(at<int>(first, 0xcc), 0x247, nullptr, nullptr);
        input_dispatch(at<int>(n, 0xcc), 0x246, nullptr, nullptr);
        list_remove(n);
        list_push_front(&at<uint8_t>(at<void*>(p, 0), 0xd0), n);
        set_value_a0_422f10(p);
        flag_2000000_copy_128_42a520(static_cast<void**>(p), at<int>(p, 0x1b4), 0);
    }
    dispatch_723_if_marked_4a7270();
    return n;
}
RE_HOOK(0x423930, list_select_entry_423930, "53 55 56 57 8b 7c 24 14 8b 07 05 d0 00 00 00");

// Wie list_select_entry_423930, aber ohne Schlüssel: nimmt den ersten Eintrag nach dem ersten, der weder Typ 0xb9 noch
// 0xc0 ist und die Nachricht 0x248 bejaht. Gibt es keinen und steht kein 0xb9 vorn, kommt ersatzweise der letzte 0xb9
// nach vorn (mit Nachricht 0x283, 0x400 an das Objekt). Rückgabe: der gewählte Eintrag, sonst 0.
// FUNCTION: STTA 0x423a40
void* __cdecl list_select_next_423a40(void* p) {
    void* cand = nullptr;
    bool first_is_b9 = false;
    void* first = list_first(&at<uint8_t>(at<void*>(p, 0), 0xd0));
    if (first) {
        if (at<int>(first, 0x1c) == 0xb9) {
            cand = first;
            first_is_b9 = true;
        }
        for (void* n = list_next(&at<uint8_t>(at<void*>(p, 0), 0xd0), first); n;
             n = list_next(&at<uint8_t>(at<void*>(p, 0), 0xd0), n)) {
            const int id = at<int>(n, 0x1c);
            if (id == 0xb9) {
                cand = n;
                continue;
            }
            if (id == 0xc0) continue;
            if (input_dispatch(at<int>(n, 0xcc), 0x248, nullptr, nullptr) != 0) {
                input_dispatch(at<int>(first, 0xcc), 0x247, nullptr, nullptr);
                input_dispatch(at<int>(n, 0xcc), 0x246, nullptr, nullptr);
                list_remove(n);
                list_push_front(&at<uint8_t>(at<void*>(p, 0), 0xd0), n);
                set_value_a0_422f10(p);
                flag_2000000_copy_128_42a520(static_cast<void**>(p), at<int>(p, 0x1b4), 0);
                dispatch_723_if_marked_4a7270();
                return n;
            }
        }
    }
    if (cand && !first_is_b9) {
        input_dispatch(at<int>(at<void*>(p, 0), 0xcc), 0x283, reinterpret_cast<void*>(0x400), nullptr);
        input_dispatch(at<int>(first, 0xcc), 0x247, nullptr, nullptr);
        input_dispatch(at<int>(cand, 0xcc), 0x246, nullptr, nullptr);
        list_remove(cand);
        list_push_front(&at<uint8_t>(at<void*>(p, 0), 0xd0), cand);
        set_value_a0_422f10(p);
        flag_2000000_copy_128_42a520(static_cast<void**>(p), at<int>(p, 0x1b4), 0);
    }
    dispatch_723_if_marked_4a7270();
    return nullptr;
}
RE_HOOK(0x423a40, list_select_next_423a40, "51 53 55 56 57 8b 7c 24 18 33 db");

// Füllt q (10 Wörter) aus dem Zustand von p: Eintrag mit Schlüssel +0x10 == p+0x20 (q[0], q[2]), Auswahl nach Typ q[1]
// und Verhältnisse über 0x42dab0, Flaggen in q[9] (1, 2, 4, 8), je nach Typ des Objekts weitere Werte in q[5] bis q[8].
// Rückgabe 1.
// FUNCTION: STTA 0x42dc10
int __cdecl entry_state_collect_42dc10(void* p, void* q) {
    void* a = nullptr;  // Auswahl nach Typ
    void* b = nullptr;  // erster Eintrag mit Schlüssel p+0x20
    int idx = 0;
    at<int>(q, 0x24) = 0;
    void* n = list_first(&at<uint8_t>(at<void*>(p, 0), 0xd0));
    if (!n) {
        at<int>(q, 0xc) = 0;
    } else {
        do {
            if (at<int>(n, 0x10) == at<int>(p, 0x20)) {
                if (!b) b = n;
            } else if (at<int>(q, 4) == -1) {
                if (!a && !id_in_set_42e3b0(at<int>(n, 0x1c))) {
                    a = n;
                    if (!b) at<int>(q, 0x24) |= 1;
                }
            } else if (at<int>(n, 0x1c) == at<int>(q, 4)) {
                if (!a) {
                    a = n;
                    if (!b) at<int>(q, 0x24) |= 1;
                }
            }
            if (idx == 0 && at<int>(n, 0x1c) == 0xb9) at<int>(q, 0x24) |= 2;
            n = list_next(&at<uint8_t>(at<void*>(p, 0), 0xd0), n);
            ++idx;
        } while (n);
        void* sel;
        if (b && at<int>(b, 0x1c) == 0xc2) {
            const int r1 = input_dispatch(at<int>(b, 0xcc), 0x427, nullptr, nullptr);
            const int r2 = input_dispatch(at<int>(b, 0xcc), 0x428, nullptr, nullptr);
            b = as_ptr(r1);
            sel = as_ptr(r2);
        } else {
            sel = a;
        }
        if (sel) {
            at<float>(q, 0xc) = static_cast<float>(list_e0_ratio_42dab0(static_cast<void**>(p), sel));
            at<int>(q, 4) = at<int>(sel, 0x1c);
        } else {
            at<int>(q, 0xc) = 0;
        }
    }
    if (b) {
        at<float>(q, 8) = static_cast<float>(list_e0_ratio_42dab0(static_cast<void**>(p), b));
        at<int>(q, 0) = at<int>(b, 0x1c);
    } else {
        at<int>(q, 8) = 0;
    }
    at<float>(q, 0x10) = scale_by_mode_42b370(at<float>(p, 0x1a4), id_class_41fae0(at<int>(at<void*>(p, 0), 0x1c)));
    at<int>(q, 0x1c) = 0;
    at<int>(q, 0x20) = 0;
    at<uint32_t>(q, 0x14) = 0xbf800000;
    at<uint32_t>(q, 0x18) = 0xbf800000;
    void* obj = at<void*>(p, 0);
    switch (at<int>(obj, 0x1c)) {
        case 0x5c:
        case 0x5d:
        case 0x5e:
        case 0x5f:
            at<int>(q, 0x14) = at<int>(p, 0x1a8);
            break;
        case 0x62:
        case 0x63:
        case 0x64:
        case 0x65:
            if (entry_id_in_list_42e1d0(obj)) {
                at<int>(q, 0x24) |= 4;
                at<int>(q, 0x20) = entry_sum_42e440(at<void*>(p, 0), nullptr, 0xc);
            }
            break;
        case 0x74:
        case 0x75: {
            void* c8 = list_find_c8_42e400(obj);
            if (c8) {
                int* r = reinterpret_cast<int*>(input_dispatch(at<int>(c8, 0xcc), 0x1c15, nullptr, nullptr));
                at<int>(q, 0x18) = *r;
            } else {
                at<int>(q, 0x18) = 0;
            }
            void* f = list_find_by_id_423880(at<void*>(p, 0), 0xa9, 1);
            at<int>(q, 0x1c) = entry_sum_42e440(at<void*>(p, 0), f, 3);
            break;
        }
        case 0x7a:
        case 0x7b:
            if (at<int>(p, 0x1ec) != -1) at<int>(q, 0x24) |= 8;
            break;
        default:
            break;
    }
    return 1;
}
RE_HOOK(0x42dc10, entry_state_collect_42dc10, "83 ec 08 53 55 8b 6c 24 14 56");

// a + 2b, normiert; ist f > 0, wird der Vektor um zwei zufällige Winkel (je (Zufall * 0x55c4ac * 2 - 1) * f * 0x55c338
// * 0x55c308) um X und Y gedreht und nach out geschrieben, sonst unverändert. Rückgabe wie EAX (Zeiger out oder Bits
// von v[1]).
// FUNCTION: STTA 0x42e970
int __cdecl vec_jitter_rotate_42e970(const float* a, const float* b, float f, float* out) {
    float v[3];
    const float x = a[0] + b[0];
    const float y = a[1] + b[1];
    const float z = a[2] + b[2];
    v[0] = x + b[0];
    v[1] = y + b[1];
    v[2] = z + b[2];
    vec3_normalize_53ca50(v);
    if (!(f > g_volume_min)) {
        out[0] = v[0];
        out[1] = v[1];
        out[2] = v[2];
        return float_bits_w13(v[1]);
    }
    f = f * g_float_55c338;
    float t1 = static_cast<float>(crt_rand_54e0bf()) * g_float_55c4ac;
    t1 = t1 + t1;
    t1 = t1 - g_float_one;
    const float r1 = t1 * f;
    float t2 = static_cast<float>(crt_rand_54e0bf()) * g_float_55c4ac;
    t2 = t2 + t2;
    t2 = t2 - g_float_one;
    const float r2 = t2 * f;
    const float ang1 = r1 * x7_const_55c308;
    float q1[4];
    q1[0] = fpu_sin(ang1);
    q1[1] = 0;
    q1[2] = 0;
    q1[3] = fpu_cos(ang1);
    const float ang2 = r2 * x7_const_55c308;
    float q2[4];
    q2[0] = 0;
    q2[1] = fpu_sin(ang2);
    q2[2] = 0;
    q2[3] = fpu_cos(ang2);
    float q[4];
    quat_mul_53cef0(q1, q2, q);
    return reinterpret_cast<int>(quat_rotate_vec3_53d050(q, v, out));
}
RE_HOOK(0x42e970, vec_jitter_rotate_42e970, "83 ec 3c 8b 4c 24 40 8b 44 24 44");

namespace {
auto* const fpu_atan2 = re::orig<double __cdecl(float, float)>(0x53c590);
auto* const flag7c_bit8_update_49eb90 = re::orig<int __cdecl(void*, int)>(0x49eb90);
auto* const flag7c_bit10_update_49ebc0 = re::orig<int __cdecl(void*, int)>(0x49ebc0);
auto* const dispatch_12a_pop_until_49b020 = re::orig<int __cdecl(void*)>(0x49b020);
auto* const list_move_back_14_497300 = re::orig<int __cdecl(void*, void*)>(0x497300);
auto* const spw_object_free_53f970 = re::orig<int __cdecl(void*)>(0x53f970);
auto* const spw_field_set_float_scaled_5402d0 = re::orig<int __cdecl(void*, uint32_t, float)>(0x5402d0);
auto* const flags10_set20_4a0720 = re::orig<void* __cdecl(void*)>(0x4a0720);
auto* const bt_log = re::orig<void __cdecl(const char*, ...)>(0x531e00);
auto* const delta_wrap_430360 = re::orig<float __cdecl(float, float)>(0x430360);
auto* const frame_rate_avg = re::orig<float __cdecl()>(0x533f20);
const float& g_float_55c344 = re::global<const float>(0x55c344);
const float& g_float_55c494 = re::global<const float>(0x55c494);
const float& g_float_55c498 = re::global<const float>(0x55c498);
const float& g_float_55c360 = re::global<const float>(0x55c360);
const float& g_float_55c464 = re::global<const float>(0x55c464);
const float& g_float_55c3a8 = re::global<const float>(0x55c3a8);
const float& g_float_55c3f0 = re::global<const float>(0x55c3f0);
const float& g_const_55c388 = re::global<const float>(0x55c388);
const float& g_float_55c4c8 = re::global<const float>(0x55c4c8);
const float& g_float_55c4d0 = re::global<const float>(0x55c4d0);
const float& g_float_55c4d4 = re::global<const float>(0x55c4d4);
const float& g_float_55c4d8 = re::global<const float>(0x55c4d8);
const float& g_float_55c4dc = re::global<const float>(0x55c4dc);
const float& g_float_55c4e0 = re::global<const float>(0x55c4e0);
}  // namespace

// Schrittweise Drehung von p: a2 nach +0x110; Richtung p5 (xy-Länge nach *p12) und Winkel gegen die Hochachse (p4 == 0)
// bzw. gegen p4 (Schrittgröße +0x114 begrenzt auf +-p6, Flag *p9), Drehung +0x11c zur Richtung p3 hin, begrenzt durch
// die Bildzeit (*p11) und p8 (Flag *p10: 1 wenn p3-Anteil kleiner als p8). Rückgabe wie EAX: p10.
// FUNCTION: STTA 0x42ba00
int __cdecl turn_step_42ba00(void* p, int a2, const float* p3, const float* p4, const float* p5, float p6, int,
                             float p8, uint32_t* p9, uint32_t* p10, float* p11, float* p12) {
    uint32_t flag9 = 0;
    at<int>(p, 0x110) = a2;
    const float xx = p5[0] * p5[0];
    const float yy = p5[1] * p5[1];
    const float sumsq = xx + yy;
    const float len = static_cast<float>(sqrt_guarded_53c9f0(sumsq));
    if (len == g_volume_min || len != len) {
        if (p9) *p9 = 0;
        if (p10) *p10 = 0;
        return reinterpret_cast<int>(p10);
    }
    const float nx = p5[0] / len;
    const float ny = p5[1] / len;
    if (p4) {
        float vn[3];
        *p12 = vec3_normalize_to_53cac0(p5, vn);
        const float t = p4[2] - vn[2];
        float val;
        if (t > g_float_55c360)
            val = g_float_55c498;
        else if (!(t >= g_float_55c498))
            val = g_float_55c360;
        else
            val = -t;
        const float s = val + at<float>(p, 0x114);
        at<float>(p, 0x114) = s;
        if (s > p6) {
            at<float>(p, 0x114) = p6;
            flag9 = 1;
        } else if (!(s >= -p6)) {
            at<float>(p, 0x114) = -p6;
            flag9 = 1;
        }
    } else {
        *p12 = len;
        const double ang = fpu_atan2(p5[2], len);
        if (ang > p6) {
            at<float>(p, 0x114) = p6;
            flag9 = 1;
        } else if (!(ang >= static_cast<double>(-p6))) {
            at<float>(p, 0x114) = -p6;
            flag9 = 1;
        } else {
            at<float>(p, 0x114) = static_cast<float>(ang);
        }
    }
    const float c = ny * p3[1] + nx * p3[0];
    const float cross = nx * p3[1] - ny * p3[0];
    const double a = fpu_atan2(-cross, c);
    const float d = static_cast<float>(static_cast<double>(at<float>(p, 0x11c)) - a);
    const float m = frame_seconds_avg() * g_float_55c344;
    float val;
    if (d > m)
        val = -m;
    else if (-m > d)
        val = m;
    else
        val = -d;
    uint32_t flag10;
    if (c >= p8) {
        at<float>(p, 0x11c) = at<float>(p, 0x11c) + val;
        flag10 = 0;
    } else {
        flag10 = 1;
    }
    if (p8 * g_float_55c494 > c)
        *p11 = val;
    else
        *p11 = 0.0f;
    if (p9) *p9 = flag9;
    if (p10) *p10 = flag10;
    return reinterpret_cast<int>(p10);
}
RE_HOOK(0x42ba00, turn_step_42ba00, "83 ec 18 8b 44 24 20 53 56 8b 74 24 34");

// Setzt den Zustand von p zurück: Werte, Listen und Flaggen löschen, Kindobjekte der Liste +0x30 des Objekts freigeben
// bzw. zurückgeben, Felder auf Grundwerte, Nachrichten 0x240 für bis zu zwei Kinder vom Typ 0xc3/0xc4 (die auf 0x23d
// mit 1 antworten), 0x262 an das Objekt. Rückgabe: Ergebnis von dispatch_723_if_marked_4a7270.
// FUNCTION: STTA 0x42cbc0
int __cdecl entity_reset_42cbc0(void* p) {
    move_value_42b260(p);
    list_clear_1f0_42cae0(p);
    input_dispatch(at<int>(at<void*>(p, 0), 0xcc), 0x21e, reinterpret_cast<void*>(1), nullptr);
    flag7c_bit8_update_49eb90(at<void*>(at<void*>(p, 0), 0xc4), 1);
    flag7c_bit10_update_49ebc0(at<void*>(at<void*>(p, 0), 0xc4), 1);
    dispatch_12a_pop_until_49b020(at<void*>(p, 0));
    at<uint32_t>(p, 0x28) &= 0xfefefdd0u;
    at<uint32_t>(p, 0x2c) &= 0xffff22fcu;
    at<int>(p, 0x30) = 0;
    void* owner = send_122_49ab00();
    void* first = list_first(&at<uint8_t>(at<void*>(p, 0), 0x30));
    if (first) {
        void* obj = at<void*>(first, 8);
        if (obj) {
            at<uint32_t>(obj, 0xc) &= 0xffffffbfu;
            for (uint32_t i = 0; i < 0x348; i += 4) {
                const int v = *reinterpret_cast<int*>(at<uint8_t*>(p, 0x9c) + i);
                if (v >= 0) spw_field_set_float_scaled_5402d0(obj, static_cast<uint32_t>(v), 0.0f);
            }
        }
        for (void* n = list_next(&at<uint8_t>(at<void*>(p, 0), 0x30), first); n;
             n = list_next(&at<uint8_t>(at<void*>(p, 0), 0x30), first)) {
            void* o = at<void*>(n, 8);
            list_move_back_14_497300(owner, n);
            if (o) spw_object_free_53f970(o);
        }
    }
    at<int>(p, 0x48) = 0;
    at<int>(p, 0x4c) = 1;
    at<int>(p, 0x38) = 1;
    at<int>(p, 0x3c) = 1;
    at<uint32_t>(p, 0x84) = 0xbf800000;
    at<uint32_t>(p, 0x78) = 0xbf800000;
    at<int>(p, 0xc4) = 0;
    at<int>(p, 0xc0) = 0;
    at<uint32_t>(p, 0x80) = 0x3f800000;
    at<int>(p, 0x50) = 0;
    at<int>(p, 4) = 0;
    at<int>(p, 8) = 0;
    at<int>(p, 0xec) = 0;
    at<int>(p, 0xf0) = 0;
    at<int>(p, 0xf4) = 0;
    at<int>(p, 0xe0) = 0;
    at<int>(p, 0xe4) = 0;
    at<int>(p, 0xe8) = 0;
    at<int>(p, 0x7c) = 0;
    at<int>(p, 0xc8) = 0;
    at<int>(p, 0xcc) = 0;
    at<int>(p, 0xd0) = 0;
    at<int>(p, 0xd4) = 0;
    at<int>(p, 0x30) = 0;
    at<int>(p, 0xc) = -1;
    at<int>(p, 0x10) = -1;
    at<int>(p, 0x20c) = 0;
    at<int>(p, 0x21c) = 0;
    at<int>(p, 0x220) = 0;
    at<int>(p, 0x224) = 0;
    int ids[2] = {-1, -1};
    uint32_t found = 0;
    int* out = ids;
    for (void* n = list_first(&at<uint8_t>(at<void*>(p, 0), 0xe8)); n;
         n = list_next(&at<uint8_t>(at<void*>(p, 0), 0xe8), n)) {
        const int t = at<int>(n, 0x1c);
        if ((t == 0xc3 || t == 0xc4) && input_dispatch(at<int>(n, 0xcc), 0x23d, nullptr, nullptr) == 1 && found < 2) {
            ++found;
            *out++ = at<int>(n, 0x1c);
        }
    }
    for (int i = 0; i < 2; ++i)
        if (ids[i] >= 0)
            input_dispatch(at<int>(at<void*>(p, 0), 0xcc), 0x240, reinterpret_cast<void*>(ids[i]), nullptr);
    const int owner_id = at<int>(at<void*>(p, 0), 0x10);
    const int slot_key = global_5b7e90_field_94_4f0290();
    const int slot = slot_by_field40_from_24_4b03e0(slot_key, owner_id);
    if (slot) at<uint32_t>(reinterpret_cast<void*>(slot), 0x44) &= 0xfffffe7fu;
    input_dispatch(at<int>(at<void*>(p, 0), 0xcc), 0x262, reinterpret_cast<void*>(1), nullptr);
    return dispatch_723_if_marked_4a7270();
}
RE_HOOK(0x42cbc0, entity_reset_42cbc0, "83 ec 08 53 55 56 8b 74 24 18 57 56");

// Bewegungsschritt: Kraftsumme aus Schwerkraft (-9,8, bei Flagge 0x10 aus), Dämpfung nach Geschwindigkeit +0x1c und
// Winkel +0x44 gegen +0xa8, Zusatzterme aus Flaggen (0x100, 0x800, 0x10, 4, 8, 0x20) auf die Vektoren +0x68 und +0x74;
// Ergebnis als Beschleunigung nach +4, +8, +0xc. Die Zwischenvariable "aux" liest im Original unbelegten Stapel (hier
// der als Float gelesene Zeiger p, wenn der Winkelterm entfällt).
// FUNCTION: STTA 0x42fac0
void __cdecl motion_accel_42fac0(void* p) {
    const uint32_t flags = at<uint32_t>(p, 0);
    float grav = -9.8f;
    {
        const uint32_t gb = 0xc11ccccd;
        std::memcpy(&grav, &gb, sizeof grav);
    }
    float A[3] = {0, 0, 0};
    float Vx = 0, Vy = 0, Vz = 0;
    if (flags & 0x10) grav = 0.0f;
    float aux;
    {
        const uint32_t pb = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(p));
        std::memcpy(&aux, &pb, sizeof aux);
    }
    float dw = delta_wrap_430360(at<float>(p, 0x44), at<float>(p, 0xa8));
    if (!(dw >= g_volume_min)) dw = dw * g_float_55c3a8;
    if (!(dw >= g_float_55c4e0)) {
        const float diff = g_float_55c4e0 - dw;
        aux = diff * diff * g_float_55c4dc * at<float>(p, 0xa4);
    }
    if (at<float>(p, 0x1c) > g_float_55c4d8) {
        const float s = g_float_55c4d8 / at<float>(p, 0x1c);
        at<float>(p, 0x10) = s * at<float>(p, 0x10);
        at<float>(p, 0x14) = s * at<float>(p, 0x14);
        at<float>(p, 0x18) = s * at<float>(p, 0x18);
    }
    float dir[3];
    if (at<float>(p, 0x1c) > g_volume_min) {
        const float inv = g_float_one / at<float>(p, 0x1c);
        dir[0] = inv * at<float>(p, 0x10);
        dir[1] = inv * at<float>(p, 0x14);
        dir[2] = inv * at<float>(p, 0x18);
    } else {
        dir[0] = 0;
        dir[1] = 0;
        dir[2] = 0;
    }
    if (!(flags & 0x100)) {
        float fv = g_float_one - at<float>(p, 0xa4);
        if (!(at<float>(p, 0x1c) >= g_float_55c4d8)) fv = fv * (at<float>(p, 0x1c) * g_float_55c4c8);
        float t = fv * g_float_55c4d4 + aux;
        if (flags & 0x10) t = g_volume_min;
        A[0] = t * at<float>(p, 0x68);
        A[1] = t * at<float>(p, 0x6c);
        A[2] = t * at<float>(p, 0x70);
        float u;
        if (flags & 0x800) {
            u = g_float_55c4d0;
        } else if (flags & 0x10) {
            u = g_float_55c3f0;
        } else if (flags & 4) {
            u = g_float_55c3f0;
        } else {
            const float fr = frame_rate_avg();
            float v = (at<float>(p, 0x34) - at<float>(p, 0x28)) * fr;
            if (!(v >= g_volume_min)) v = g_volume_min;
            u = v * (g_float_one - at<float>(p, 0xa4));
        }
        const float w = u + aux * g_const_55c388;
        Vx = w * at<float>(p, 0x74);
        Vy = w * at<float>(p, 0x78);
        Vz = w * at<float>(p, 0x7c);
    }
    float m = at<float>(p, 0x1c) * g_float_55c4c8 * g_float_55c4d4;
    if (flags & 8)
        m = m * g_float_55c3b0;
    else if (flags & 0x800)
        m = g_volume_min;
    else if (flags & 0x20)
        m = m * g_float_55c340;
    const float n = -m;
    const float n0 = n * dir[0];
    const float n1 = n * dir[1];
    const float n2 = n * dir[2];
    at<float>(p, 4) = (A[0] + n0) + Vx;
    at<float>(p, 8) = (A[1] + n1) + Vy;
    at<float>(p, 0xc) = ((A[2] + n2) + Vz) + grav;
}
RE_HOOK(0x42fac0, motion_accel_42fac0, "83 ec 3c 56 8b 74 24 44");

// Folgt der Zielposition: kopiert die Position des Objekts nach +0x210..+0x218; bei Typ 0xa/0xb/0xc die Werte
// +0x1c/+0x20 des Objekts +0xc4. Mit Flagge 0x40 holt es die Position über Nachricht 0x11a/0x320 (Rückgabe 1) und setzt
// Geschwindigkeit +0x21c..+0x224 aus der Differenz mal Bildzeit, sonst integriert es +0x210..+0x218 mit Geschwindigkeit
// und Schwerkraft 0x55c464 und begrenzt gegen die Höhe +0x24 des Objekts +0xc4. Rückgabe: Zeiger auf +0x210 bzw. auf
// Objekt +0x20.
// FUNCTION: STTA 0x4296c0
float* __cdecl follow_target_4296c0(void* p) {
    const float dt = frame_seconds_avg();
    void* obj = at<void*>(p, 0);
    float* cur = &at<float>(p, 0x210);
    at<int>(p, 0x210) = at<int>(obj, 0x20);
    at<int>(p, 0x214) = at<int>(obj, 0x24);
    at<int>(p, 0x218) = at<int>(obj, 0x28);
    const int mode = at<int>(p, 0x3c);
    if (mode == 0xb || mode == 0xa || mode == 0xc) {
        at<int>(p, 0x210) = at<int>(at<void*>(obj, 0xc4), 0x1c);
        at<int>(p, 0x214) = at<int>(at<void*>(obj, 0xc4), 0x20);
        return &at<float>(obj, 0x20);
    }
    if (at<uint8_t>(p, 0x28) & 0x40) {
        void* t = as_ptr(input_dispatch(global_5b7ec4_get(), 0x11a, as_ptr(at<int>(p, 4)), nullptr));
        if (!t) {
            at<uint32_t>(p, 0x28) &= 0xffffffbfu;
            return &at<float>(at<void*>(p, 0), 0x20);
        }
        float v[3];
        if (input_dispatch(at<int>(t, 0xcc), 0x320, v, nullptr) == 1) {
            obj = at<void*>(p, 0);
            const float old[3] = {at<float>(obj, 0x20), at<float>(obj, 0x24), at<float>(obj, 0x28)};
            void* src = as_ptr(input_dispatch(at<int>(obj, 0xcc), 0x216, nullptr, nullptr));
            at<float>(src, 0x18) = v[0];
            at<float>(src, 0x1c) = v[1];
            at<float>(src, 0x20) = v[2];
            obj = at<void*>(p, 0);
            at<float>(obj, 0x20) = v[0];
            at<float>(obj, 0x24) = v[1];
            at<float>(obj, 0x28) = v[2];
            input_dispatch(at<int>(at<void*>(p, 0), 0xc8), 0x13, v, nullptr);
            const float d0 = v[0] - old[0];
            const float d1 = v[1] - old[1];
            const float d2 = v[2] - old[2];
            const float dt2 = frame_seconds_avg();
            at<float>(p, 0x21c) = dt2 * d0;
            at<uint32_t>(p, 0x28) |= 1;
            at<float>(p, 0x220) = dt2 * d1;
            at<float>(p, 0x224) = dt2 * d2;
            return &at<float>(at<void*>(p, 0), 0x20);
        }
        bt_log(reinterpret_cast<const char*>(0x563310));
        return &at<float>(at<void*>(p, 0), 0x20);
    }
    if (at<int>(obj, 0xc8) != 0) input_dispatch(at<int>(obj, 0xc8), 0x1b, nullptr, nullptr);
    const uint32_t f1 = at<uint32_t>(p, 0x28) & 1;
    if (f1) {
        const float v = at<float>(p, 0x224) - dt * g_float_55c464;
        at<float>(p, 0x224) = v;
        at<float>(p, 0x210) = dt * at<float>(p, 0x21c) + at<float>(p, 0x210);
        at<float>(p, 0x214) = dt * at<float>(p, 0x220) + at<float>(p, 0x214);
        at<float>(p, 0x218) = v * dt + at<float>(p, 0x218);
    }
    obj = at<void*>(p, 0);
    at<int>(p, 0x210) = at<int>(at<void*>(obj, 0xc4), 0x1c);
    at<int>(p, 0x214) = at<int>(at<void*>(obj, 0xc4), 0x20);
    if (!f1) {
        at<int>(p, 0x218) = at<int>(at<void*>(obj, 0xc4), 0x24);
        return cur;
    }
    void* o4 = at<void*>(obj, 0xc4);
    if (!(at<float>(o4, 0x24) > at<float>(p, 0x218))) return cur;
    at<int>(p, 0x21c) = 0;
    at<int>(p, 0x218) = at<int>(o4, 0x24);
    void* x = at<void*>(p, 0x8c);
    at<int>(p, 0x220) = 0;
    at<int>(p, 0x224) = 0;
    if (x) {
        flags10_set20_4a0720(x);
        at<int>(p, 0x8c) = 0;
    }
    at<uint32_t>(p, 0x28) &= 0xfffffffeu;
    flag7c_bit8_update_49eb90(at<void*>(at<void*>(p, 0), 0xc4), 1);
    return cur;
}
RE_HOOK(0x4296c0, follow_target_4296c0, "83 ec 28 53 55 56 57 e8 44 a8 10 00");

// Welle 14, Paket w14_0.
namespace {
const char* cstr_at(uint32_t addr) {
    return reinterpret_cast<const char*>(addr);
}
auto* const heap_alloc_zero = re::orig<void* __cdecl(void*, int)>(0x5323e0);
auto* const frame_seconds_get = re::orig<float __cdecl()>(0x533f00);
void*& g_node_5d20fc = re::global<void*>(0x5d20fc);
const float& g_float_55c3ec = re::global<const float>(0x55c3ec);
const float& g_float_55c470 = re::global<const float>(0x55c470);
const char* const (&g_name_table_5613a8)[4] = re::global<const char* const[4]>(0x5613a8);
auto* const global_5b1908_get = re::orig<int __cdecl()>(0x402d40);
auto* const global_5b3140_get = re::orig<int __cdecl()>(0x48b3b0);
auto* const field3c_in_10_14 = re::orig<int __cdecl(void*)>(0x41fc40);
auto* const grid_tri_height_544540 = re::orig<int __cdecl(int, float*)>(0x544540);
auto* const list_take_first_14_497330 = re::orig<void* __cdecl(void*)>(0x497330);
auto* const event_insert_type_field_5421a0 =
    re::orig<int __cdecl(void* obj, uint32_t a, int idx, uint32_t b, const void* src)>(0x5421a0);
auto* const spw_field_flags_or_540350 = re::orig<int __cdecl(void* p, uint32_t idx, uint32_t bits)>(0x540350);
auto* const event_insert_scaled_542160 =
    re::orig<int __cdecl(void* obj, float key, uint32_t a, int idx, uint32_t b, const void* src)>(0x542160);
auto* const fn_540690 = re::orig<int __cdecl(int, const char*)>(0x540690);
auto* const spw_find_bone_by_name_542690 = re::orig<int __cdecl(int, const char*)>(0x542690);
auto* const spw_find_named_child_then_541430_541a60 =
    re::orig<int __cdecl(int handle, const char* name, void* out, int* scratch)>(0x541a60);
auto* const fn_541430 = re::orig<int __cdecl(int handle, int a, int b, int c, void* out, int* scratch)>(0x541430);
auto* const random_match_for_unit_4a5880 = re::orig<int __cdecl(void*, int)>(0x4a5880);
auto* const ray_vs_bounds_54a280 =
    re::orig<int __cdecl(int g, const float* origin, const float* dir, float dist, void* out, float* d2)>(0x54a280);
auto* const ray_sphere_tree_trace_549420 =
    re::orig<int __cdecl(int g, const float* origin, const float* dir, float dist, void* out, float* d2)>(0x549420);
auto* const file_load_dispatch_wrapper_545d20 =
    re::orig<int __cdecl(const char* path, void* display, int* out, int a)>(0x545d20);
auto* const dynamic_object_create_5400b0 = re::orig<int __cdecl(int, int, int, int, int, int)>(0x5400b0);
auto* const spw_find_trace_by_name_5401a0 = re::orig<int __cdecl(void*, const char*)>(0x5401a0);
auto* const fn_49fc60 =
    re::orig<int __cdecl(void*, int, int, int, void*, void*, void*, void*, void*, int*, int)>(0x49fc60);
auto* const obj_fade_497250 = re::orig<int __cdecl(void*, int)>(0x497250);
auto* const text_lines_format_at_481a40 = re::orig<int __cdecl(int, int, const char*, int)>(0x481a40);
}  // namespace
int __cdecl unit_anim_state_update_4213a0(int, int, void*);  // Nachbau weiter unten (0x4213a0)

// Setzt je Kennung zwei Handles aus zwei Namen (+0xac und +0xb0) über 0x540690. Rückgabe: das zweite Handle.
// FUNCTION: STTA 0x420050
int __cdecl id_names_lookup_420050(void* p1, uint32_t id, int p3) {
    const char* a;
    switch (id) {
        case 0x5c:
        case 0x5d:
            a = cstr_at(0x561570);
            break;
        case 0x62:
        case 0x63:
            a = cstr_at(0x561620);
            break;
        case 0x67:
            a = cstr_at(0x561678);
            break;
        case 0x68:
        case 0x69:
            a = cstr_at(0x5616d0);
            break;
        case 0x6a:
        case 0x6b:
            a = cstr_at(0x5615c8);
            break;
        case 0x6c:
        case 0x6d:
            a = cstr_at(0x561728);
            break;
        case 0x74:
        case 0x75:
            a = cstr_at(0x561518);
            break;
        default:
            a = cstr_at(0x5613b8);
            break;
    }
    at<int>(p1, 0xac) = fn_540690(p3, a);
    const char* b;
    if (id >= 0x62) {
        if (id <= 0x63)
            b = cstr_at(0x561830);
        else if (id == 0x80)
            b = cstr_at(0x5617d8);
        else
            b = cstr_at(0x561780);
    } else {
        b = cstr_at(0x561780);
    }
    const int r = fn_540690(p3, b);
    at<int>(p1, 0xb0) = r;
    return r;
}
RE_HOOK(0x420050, id_names_lookup_420050, "53 8b 5c 24 0c 56 57 8d 43 a4");

// Knochenliste je Kennung (vier Texte) über 0x542690 nach +0xb4. Rückgabe wie EAX.
// FUNCTION: STTA 0x420160
int __cdecl bone_list_lookup_420160(void* p1, uint32_t id, int p3) {
    const char* s;
    switch (id) {
        case 0x67:
            s = cstr_at(0x563074);
            break;
        case 0x6a:
        case 0x6b:
            s = cstr_at(0x563094);
            break;
        case 0x74:
        case 0x75:
            s = cstr_at(0x5630d8);
            break;
        default:
            s = cstr_at(0x563164);
            break;
    }
    const int r = spw_find_bone_by_name_542690(p3, s);
    at<int>(p1, 0xb4) = r;
    return r;
}
RE_HOOK(0x420160, bone_list_lookup_420160, "8b 44 24 08 83 c0 99 83 f8 0e");

// Nur für Klasse 3 (id_class_41fae0): Zeit +0x48 um die Bildzeit erhöhen; über der Grenze g_float_55c3ec: Grenze
// abziehen, +0xc0 und +0xc4 löschen und 0x4213a0 aufrufen. Rückgabe im Original uneinheitlich (kein Aufrufer), hier
// nicht nachgebildet.
// FUNCTION: STTA 0x420920
void __cdecl timer_wrap_420920(int p1, int p2, void* p3) {
    if (id_class_41fae0(at<int>(at<void*>(p3, 0), 0x1c)) != 3) return;
    const double sum = static_cast<double>(frame_seconds_get()) + static_cast<double>(at<float>(p3, 0x48));
    at<float>(p3, 0x48) = static_cast<float>(sum);
    if (!(sum > static_cast<double>(g_float_55c3ec))) return;
    const double rest = sum - static_cast<double>(g_float_55c3ec);
    at<int>(p3, 0xc4) = 0;
    at<int>(p3, 0xc0) = 0;
    at<float>(p3, 0x48) = static_cast<float>(rest);
    unit_anim_state_update_4213a0(p1, p2, p3);
}
RE_HOOK(0x420920, timer_wrap_420920, "56 8b 74 24 10 8b 06 8b 48 1c");

// Für die 210 Einträge der Tabelle +0x9c (Wert >= 0) je zwei Ereignisse einfügen (0x5421a0 mit Rückruf 0x420a00, Flag 8
// per 0x540350), bei Index 0x3a, 0x80 und 0xc6 zusätzlich eines mit Schlüssel 12.0. Rückgabe im Original ein
// Zwischenwert.
// FUNCTION: STTA 0x4212e0
void __cdecl events_insert_all_4212e0(void* p1, void* p2) {
    uint32_t local[2] = {reinterpret_cast<uint32_t>(p1), 0};
    for (int i = 0; i < 0xd2; ++i) {
        const int h = at<int*>(p1, 0x9c)[i];
        if (h < 0) continue;
        local[1] = static_cast<uint32_t>(i);
        event_insert_type_field_5421a0(p2, 0, h, 0x420a00, local);
        spw_field_flags_or_540350(p2, static_cast<uint32_t>(h), 8);
        if (i == 0x3a || i == 0x80 || i == 0xc6) event_insert_scaled_542160(p2, 12.0f, 0, h, 0x420a00, local);
    }
}
RE_HOOK(0x4212e0, events_insert_all_4212e0, "83 ec 08 53 8b 5c 24 14 55");

// Position und Richtung des Ziels: Art 0xc2 über Nachricht 0x429, Art 0xc8 über 0x1c14, sonst Ankerpunkt über 0x216 und
// 0x541a60. p2 bekommt die drei Werte ab +0x30, p3 die ersten drei des Puffers.
// FUNCTION: STTA 0x423de0
int __cdecl locator_pos_dir_get_423de0(void* p1, uint32_t* p2, uint32_t* p3) {
    const int kind = at<int>(p1, 0x1c);
    if (kind == 0xc2) return input_dispatch(at<int>(p1, 0xcc), 0x429, p2, p3);
    uint32_t buf[16];
    int r;
    if (kind == 0xc8) {
        r = input_dispatch(at<int>(p1, 0xcc), 0x1c14, buf, nullptr);
    } else {
        const int h = input_dispatch(at<int>(p1, 0xcc), 0x216, nullptr, nullptr);
        if (!h) return 0;
        int scratch = reinterpret_cast<int>(p1);
        r = spw_find_named_child_then_541430_541a60(h, cstr_at(0x561128), buf, &scratch);
    }
    if (!r) return 0;
    p2[0] = buf[12];
    p2[1] = buf[13];
    p2[2] = buf[14];
    p3[0] = buf[0];
    p3[1] = buf[1];
    p3[2] = buf[2];
    return 1;
}
RE_HOOK(0x423de0, locator_pos_dir_get_423de0, "8b 44 24 04 83 ec 40 8b 48 1c");

// Dreht den Wert +0x114..+0x11c von p2 über turn_step_42ba00 in Richtung p3 (Versatz zu p6 bzw. zum Ziel p1); p4
// bekommt das Ergebnis, +0x114 wird danach wiederhergestellt. Rückgabe: 1, wenn der von turn_step_42ba00 über p10
// gesetzte Wert 0 ist.
// FUNCTION: STTA 0x4240b0
int __cdecl turn_step_vec_4240b0(void* p1, void* p2, const float* p3, uint32_t* p4, int p5, const float* p6,
                                 const float* p7) {
    uint32_t* cur = &at<uint32_t>(p2, 0x114);
    const uint32_t saved[3] = {cur[0], cur[1], cur[2]};
    float v[3];
    const float* use = nullptr;
    if (p5) {
        v[0] = p3[0] - p6[0];
        v[1] = p3[1] - p6[1];
        v[2] = p3[2] - p6[2];
        use = p7;
    } else {
        void* o = at<void*>(p1, 0);
        v[0] = p3[0] - at<float>(o, 0x20);
        v[1] = p3[1] - at<float>(o, 0x24);
        v[2] = p3[2] - at<float>(o, 0x28);
    }
    const float c = fpu_cos(at<float>(p1, 0xbc));
    uint32_t slot_p1 = reinterpret_cast<uint32_t>(p1);
    uint32_t slot_p3 = reinterpret_cast<uint32_t>(p3);
    uint32_t slot_p5 = static_cast<uint32_t>(p5);
    uint32_t slot_p2 = reinterpret_cast<uint32_t>(p2);
    turn_step_42ba00(p2, at<int>(p1, 0xb4), reinterpret_cast<const float*>(at<uint8_t*>(at<void*>(p1, 0), 0xc4) + 0x54),
                     use, v, at<float>(p1, 0xb8), at<int>(p1, 0xbc), c, &slot_p1, &slot_p3,
                     reinterpret_cast<float*>(&slot_p5), reinterpret_cast<float*>(&slot_p2));
    if (p4) {
        p4[0] = cur[0];
        p4[1] = cur[1];
        p4[2] = cur[2];
    }
    cur[0] = saved[0];
    cur[1] = saved[1];
    cur[2] = saved[2];
    return slot_p3 == 0;
}
RE_HOOK(0x4240b0, turn_step_vec_4240b0, "83 ec 18 53 55 8b 6c 24 28 56 33 db");

// Ankerpunkt p3 (Name) im Handle p1 über 0x541a60 suchen; bei Erfolg die Position (Puffer +0x30) nach p2.
// FUNCTION: STTA 0x427130
int __cdecl locator_pos_get_427130(int p1, uint32_t* p2, const char* p3) {
    uint32_t buf[16];
    int scratch = reinterpret_cast<int>(p3);
    if (!spw_find_named_child_then_541430_541a60(p1, p3, buf, &scratch)) return 0;
    p2[0] = buf[12];
    p2[1] = buf[13];
    p2[2] = buf[14];
    return 1;
}
RE_HOOK(0x427130, locator_pos_get_427130, "8b 54 24 0c 83 ec 40 8d 44 24 4c");

// Debugausgabe "Num Attackers" (Zahl +0x20c), wenn Flag 0x10 in +0x80 des Objekts aus 0x49ab00 und Flag 0x800000 in
// +0x18 des Eintrags *p1 gesetzt sind. Rückgabe wie EAX.
// FUNCTION: STTA 0x429d00
int __cdecl debug_num_attackers_429d00(void* p1) {
    void* g = send_122_49ab00();
    if (!(at<uint8_t>(g, 0x80) & 0x10)) return reinterpret_cast<int>(g);
    if (!(at<uint32_t>(at<void*>(p1, 0), 0x18) & 0x800000)) return reinterpret_cast<int>(p1);
    return text_lines_format_at_481a40(global_5b1908_get(), 0xf, cstr_at(0x563338), at<int>(p1, 0x20c));
}
RE_HOOK(0x429d00, debug_num_attackers_429d00, "e8 fb 0d 07 00 f6 80 80 00 00 00 10");

// Wert +0x1b4 in Richtung +0x1b8 um die Bildzeit verändern (Flag 0x1000 in +0x28 solange aktiv), mit Folgearbeiten in
// flag_2000000_copy_128_42a520; danach 0x497250 mit (field3c_in_10_14(p1) == 0). Rückgabe wie EAX.
// FUNCTION: STTA 0x42a420
int __cdecl ramp_timer_update_42a420(void* p1, void* p2) {
    int ebx = 0;
    if (at<uint32_t>(p1, 0x28) & 0x1000) {
        const float a = at<float>(p1, 0x1b4);
        const float b = at<float>(p1, 0x1b8);
        if (a > b) {
            const double t = static_cast<double>(frame_seconds_avg());
            const double r = static_cast<double>(a) - t;
            at<float>(p1, 0x1b4) = static_cast<float>(r);
            if (!(r >= static_cast<double>(b))) {
                at<uint32_t>(p1, 0x1b4) = at<uint32_t>(p1, 0x1b8);
                at<uint32_t>(p1, 0x28) &= 0xffffefffu;
            }
        } else {
            const double t = static_cast<double>(frame_seconds_avg());
            const double s = t + static_cast<double>(a);
            at<float>(p1, 0x1b4) = static_cast<float>(s);
            if (s > static_cast<double>(b)) {
                at<uint32_t>(p1, 0x1b4) = at<uint32_t>(p1, 0x1b8);
                at<uint32_t>(p1, 0x28) &= 0xffffefffu;
                if (static_cast<double>(b) > static_cast<double>(g_float_55c470)) {
                    ebx = 1;
                    at<uint32_t>(p2, 0xc) &= 0xfdffffffu;
                }
            }
        }
        at<float>(p2, 0x134) = at<float>(at<void*>(p2, 0xdc), 0x144) * at<float>(p1, 0x1b4);
        flag_2000000_copy_128_42a520(static_cast<void**>(p1), at<int>(p1, 0x1b4), ebx);
    }
    const int r = field3c_in_10_14(p1);
    return obj_fade_497250(at<void*>(p1, 0), r == 0);
}
RE_HOOK(0x42a420, ramp_timer_update_42a420, "53 56 8b 74 24 0c 33 db 8b 46 28");

// Hebt p2[2] auf die Höhe unter dem Punkt: Strahl von p2 (z + g_float_55c3b0) nach unten, 0x549420; Treffer höher:
// übernehmen.
// FUNCTION: STTA 0x42aca0
void __cdecl raise_to_ground_42aca0(int, float* p2) {
    grid_tri_height_544540(global_5b7f14_get(), p2);
    const float vec[3] = {p2[0], p2[1], p2[2] + g_float_55c3b0};
    const float dir[3] = {0.0f, 0.0f, -1.0f};
    float out[3];
    float scratch = 1000000.0f;
    const int r = ray_sphere_tree_trace_549420(global_5b7f14_get(), vec, dir, 1000.0f, out, &scratch);
    if (r && out[2] > p2[2]) at<float>(p2, 8) = out[2];
}
RE_HOOK(0x42aca0, raise_to_ground_42aca0, "83 ec 24 56 8b 74 24 30 56");

// Bei Art 0x74/0x75: erster Knoten der Liste +0xd0; ist seine Art nicht 0xc8, Eintrag 0xc8 suchen und auswählen.
// Rückgabe wie EAX.
// FUNCTION: STTA 0x42b3a0
int __cdecl select_entry_c8_42b3a0(void* p) {
    void* o = at<void*>(p, 0);
    const int kind = at<int>(o, 0x1c);
    if (kind != 0x74 && kind != 0x75) return reinterpret_cast<int>(o);
    void* n = list_first(static_cast<uint8_t*>(o) + 0xd0);
    if (!n) return 0;
    if (at<int>(n, 0x1c) == 0xc8) return reinterpret_cast<int>(n);
    const int v = entry_value_by_id_423be0(p, 0xc8);
    if (v < 0) return v;
    return reinterpret_cast<int>(list_select_entry_423930(p, v, 0));
}
RE_HOOK(0x42b3a0, select_entry_c8_42b3a0, "56 8b 74 24 08 8b 06 8b 48 1c");

// Durchläuft die Liste +0xd0 und wählt den ersten Eintrag, der Nachricht 0x248 bejaht (ausgenommen eine Menge von
// Arten); sonst den zuletzt gemerkten Eintrag der Art 0xb9. Rückgabe 1, wenn gewählt.
// FUNCTION: STTA 0x42b8b0
int __cdecl select_best_entry_42b8b0(void* p) {
    void* best = nullptr;
    void* n = list_first(at<uint8_t*>(p, 0) + 0xd0);
    while (n) {
        int v = at<int>(n, 0x1c);
        if (v == 0xc2) v = input_dispatch(at<int>(n, 0xcc), 0x426, nullptr, nullptr);
        switch (v) {
            case 0xa0:
            case 0xa1:
            case 0xaa:
            case 0xab:
            case 0xac:
            case 0xad:
            case 0xba:
            case 0xbb:
            case 0xc0:
                break;
            case 0xb9:
                best = n;
                break;
            default:
                if (input_dispatch(at<int>(n, 0xcc), 0x248, nullptr, nullptr)) {
                    list_select_entry_423930(p, at<int>(n, 0x10), 0);
                    return 1;
                }
                break;
        }
        n = list_next(at<uint8_t*>(p, 0) + 0xd0, n);
    }
    if (best) {
        list_select_entry_423930(p, at<int>(best, 0x10), 0);
        return 1;
    }
    return 0;
}
RE_HOOK(0x42b8b0, select_best_entry_42b8b0, "53 56 57 8b 7c 24 10 33 db 8b 07");

// Lädt die Verwundeten-Animation (Datei je Art, drei Pfade) über 0x545d20 und 0x5400b0 nach *p2, nimmt einen Knoten aus
// 0x497330 (Quelle 0x49ab00), trägt *p2 in +8 ein und hängt ihn an die Liste +0x30 von *p1. 0 bei Fehlschlag, 1 sonst.
// FUNCTION: STTA 0x42bef0
int __cdecl wounded_pow_load_42bef0(void* p1, int* p2, int p3) {
    void* o = at<void*>(p1, 0);
    const uint32_t k = at<uint32_t>(o, 0x1c);
    const char* path;
    if (k < 0x78)
        path = cstr_at(0x56334c);
    else if (k <= 0x79)
        path = cstr_at(0x56336c);
    else if (k == 0x7b)
        path = cstr_at(0x563390);
    else
        path = cstr_at(0x56334c);
    int slot = reinterpret_cast<int>(p1);
    file_load_dispatch_wrapper_545d20(path, display_get(), &slot, at<int>(o, 0xa4));
    const int h = dynamic_object_create_5400b0(global_5b7f14_get(), slot, 0, 0, p3, 0);
    *p2 = h;
    if (!h) return 0;
    void* n = list_take_first_14_497330(send_122_49ab00());
    if (!n) {
        spw_object_free_53f970(reinterpret_cast<void*>(*p2));
        return 0;
    }
    at<int>(n, 8) = *p2;
    list_push_back(static_cast<uint8_t*>(o) + 0x30, n);
    return 1;
}
RE_HOOK(0x42bef0, wounded_pow_load_42bef0, "56 57 8b 7c 24 0c 8b 07 8b 48 1c");

// Legt bei Bedarf eine 16-Byte-Tabelle +0x1f8 an (vier Handles über 0x5401a0 aus der Namenstabelle 0x5613a8) und trägt
// für den dritten Eintrag Ereignisse mit Rückruf 0x4207c0 ein. 0 bei Speicherfehler, sonst 1.
// FUNCTION: STTA 0x42bfd0
int __cdecl wound_events_init_42bfd0(void* p1, void* p2) {
    if (at<void*>(p1, 0x1f8)) return 1;
    void* a = heap_alloc_zero(g_main_heap, 0x10);
    at<void*>(p1, 0x1f8) = a;
    if (!a) return 0;
    for (int i = 0; i < 4; ++i) {
        const int r = spw_find_trace_by_name_5401a0(p2, g_name_table_5613a8[i]);
        at<int>(at<void*>(p1, 0x1f8), i * 4) = r;
    }
    const uint32_t local[2] = {reinterpret_cast<uint32_t>(p1), 2};
    event_insert_type_field_5421a0(p2, 0, at<int>(at<void*>(p1, 0x1f8), 8), 0x4207c0, local);
    return 1;
}
RE_HOOK(0x42bfd0, wound_events_init_42bfd0, "83 ec 08 57 8b 7c 24 10");

// Position p2 nach p3 kopieren, Nachricht 0x15 an +0xc8; antwortet sie nicht, Ankerpunkt über 0x49fc60 (Knoten aus
// 0x48b3b0) bestimmen und 0x15 mit p3 senden. 1, wenn das Ziel die Nachricht beantwortet, sonst 0.
// FUNCTION: STTA 0x42c0c0
int __cdecl pos_copy_dispatch_15_42c0c0(void* p1, uint32_t* p2, uint32_t* p3) {
    p3[0] = p2[0];
    p3[1] = p2[1];
    p3[2] = p2[2];
    if (input_dispatch(at<int>(p1, 0xc8), 0x15, p2, nullptr)) return 1;
    const int n = global_5b3140_get();
    if (n) {
        const int d = input_dispatch(at<int>(p1, 0xc8), 0x21, nullptr, nullptr);
        uint8_t buf[12];
        int scratch = reinterpret_cast<int>(p2);
        fn_49fc60(g_node_5d20fc, n, at<int>(p1, 0xa4), d, static_cast<uint8_t*>(p1) + 0x20,
                  reinterpret_cast<uint8_t*>(n) + 0x10, at<uint8_t*>(p1, 0xc4) + 0x54, p3, buf, &scratch, 3);
    }
    input_dispatch(at<int>(p1, 0xc8), 0x15, p3, nullptr);
    return 0;
}
RE_HOOK(0x42c0c0, pos_copy_dispatch_15_42c0c0, "8b 44 24 08 83 ec 0c 8b c8 53");

// Wählt aus zwei Treffern (0x54a280 und 0x549420, Quadrat der Reichweite p3) den näheren: Position nach p4, Wert nach
// *p5.
// FUNCTION: STTA 0x42d320
int __cdecl nearest_hit_42d320(const float* p1, const float* p2, float p3, uint32_t* p4, float* p5) {
    float l4 = p3 * p3;
    float l8 = l4;
    uint32_t v18[3];
    uint32_t v0c[3];
    int sel = 0;
    const int r1 = ray_vs_bounds_54a280(global_5b7f14_get(), p1, p2, p3, v18, &l8);
    const int r2 = ray_sphere_tree_trace_549420(global_5b7f14_get(), p1, p2, p3, v0c, &l4);
    if (r1) sel = 1;
    if (r2 && !(l4 >= l8)) sel = 2;
    if (sel == 1) {
        p4[0] = v18[0];
        p4[1] = v18[1];
        p4[2] = v18[2];
        *p5 = l8;
        return 1;
    }
    if (sel == 2) {
        p4[0] = v0c[0];
        p4[1] = v0c[1];
        p4[2] = v0c[2];
        *p5 = l4;
        return 1;
    }
    return 0;
}
RE_HOOK(0x42d320, nearest_hit_42d320, "83 ec 24 d9 44 24 30 d8 4c 24 30");

// Ankerpunkt des Schlüssels *p2 über Nachricht 0x216 und 0x541430 auflösen: Position nach p3, bei p4 zusätzlich ein
// zweiter Vektor; bei Fehlschlag Meldung, *p2 = -1, Nachricht 0x24d. Rückgabe 1 bei Erfolg, sonst 0.
// FUNCTION: STTA 0x42d500
int __cdecl locator_resolve_42d500(void* p1, int* p2, uint32_t* p3, uint32_t* p4) {
    const int h = input_dispatch(at<int>(p1, 0xcc), 0x216, nullptr, nullptr);
    const char* msg;
    if (!h) {
        msg = cstr_at(0x5633f4);
    } else {
        uint32_t buf[16];
        int scratch = reinterpret_cast<int>(p1);
        if (fn_541430(h, *p2, 0, -1, buf, &scratch)) {
            p3[0] = buf[12];
            p3[1] = buf[13];
            p3[2] = buf[14];
            if (p4) {
                p4[0] = buf[4];
                p4[1] = buf[5];
                p4[2] = buf[6];
            }
            return 1;
        }
        msg = cstr_at(0x5633b0);
    }
    bt_log(msg);
    *p2 = -1;
    input_dispatch(at<int>(p1, 0xcc), 0x24d, p3, nullptr);
    return 0;
}
RE_HOOK(0x42d500, locator_resolve_42d500, "83 ec 40 56 57 8b 7c 24 4c 6a 00");

// Schlüssel über 0x4a5880 suchen (nach *p3); -1: Nachricht 0x24d, p5 auf (0, 0, 1.0) und Rückgabe 1; sonst
// locator_resolve_42d500 und Rückgabe 0.
// FUNCTION: STTA 0x42d480
int __cdecl locator_find_or_default_42d480(void* p1, int p2, int* p3, uint32_t* p4, uint32_t* p5) {
    const int r = random_match_for_unit_4a5880(p1, p2);
    *p3 = r;
    if (r == -1) {
        input_dispatch(at<int>(p1, 0xcc), 0x24d, p4, nullptr);
        if (p5) {
            p5[0] = 0;
            p5[1] = 0;
            p5[2] = 0x3f800000;
        }
        return 1;
    }
    locator_resolve_42d500(p1, p3, p4, p5);
    return 0;
}
RE_HOOK(0x42d480, locator_find_or_default_42d480, "8b 44 24 08 56 8b 74 24 08 50 56");

// Wie locator_resolve_42d500, aber nur bei *p2 != -1 und wenn Nachricht 0x21c nicht 1 liefert; sonst Nachricht 0x24d
// und p4 auf (0, 0, 1.0). Rückgabe wie EAX (im zweiten Fall p4).
// FUNCTION: STTA 0x42d5d0
int __cdecl locator_resolve_checked_42d5d0(void* p1, int* p2, uint32_t* p3, uint32_t* p4) {
    if (*p2 != -1) {
        if (input_dispatch(at<int>(p1, 0xcc), 0x21c, nullptr, nullptr) != 1)
            return locator_resolve_42d500(p1, p2, p3, p4);
    }
    input_dispatch(at<int>(p1, 0xcc), 0x24d, p3, nullptr);
    if (p4) {
        p4[0] = 0;
        p4[1] = 0;
        p4[2] = 0x3f800000;
    }
    return reinterpret_cast<int>(p4);
}
RE_HOOK(0x42d5d0, locator_resolve_checked_42d5d0, "56 8b 74 24 08 57 8b 7c 24 10");

#include <bit>
#include "switch_tables.h"

namespace {
template <class F>
F* iat_fn(uint32_t slot) {
    return *reinterpret_cast<F**>(static_cast<uintptr_t>(slot));
}
int fbits(float f) {
    return std::bit_cast<int>(f);
}
auto* const vec3_rotate_toward_53c3e0 = re::orig<void __cdecl(const float*, const float*, float, float*)>(0x53c3e0);
auto* const find_entry_containing_point_488dc0 = re::orig<void* __cdecl(void*, const void*)>(0x488dc0);
auto* const crt_atof_54e0dd = re::orig<double __cdecl(int)>(0x54e0dd);
auto* const stack_top_53c8f0 = re::orig<void* __cdecl(void*)>(0x53c8f0);
auto* const vec3_transform = re::orig<void __cdecl(const float*, const float*, float*)>(0x53c760);
auto* const fn_4a6340 = re::orig<int __cdecl(const float*, float*, const float*, const float*, int, void*)>(0x4a6340);
auto* const unit_type_entry = re::orig<char** __cdecl(int)>(0x49b770);
auto* const unit_type_flags_and_49b780 = re::orig<int __cdecl(int, int)>(0x49b780);
auto* const pow_path_numbered_49b7f0 = re::orig<char* __cdecl(int, uint32_t, const char*, const void*)>(0x49b7f0);
auto* const crt_sprintf = re::orig<int __cdecl(char*, const char*, ...)>(0x54d687);
auto* const fn_53e0d0 = re::orig<int __cdecl(void*, float, int, int, int, int, int, int, int, float, float)>(0x53e0d0);
auto* const list_delete_safe = re::orig<int __cdecl(void*)>(0x539000);
auto* const fn_4a59c0 =
    re::orig<int __cdecl(const float*, const float*, float, float*, float*, int*, int, int)>(0x4a59c0);
uint8_t& g_5b188c = re::global<uint8_t>(0x5b188c);
const float& g_float_55c31c = re::global<const float>(0x55c31c);
const float& g_float_55c310 = re::global<const float>(0x55c310);
const float& g_float_55c380 = re::global<const float>(0x55c380);
const float& g_float_55c440 = re::global<const float>(0x55c440);
const float& g_float_55c460 = re::global<const float>(0x55c460);
const float& g_float_55c4a4 = re::global<const float>(0x55c4a4);
const float& g_float_55c4a8 = re::global<const float>(0x55c4a8);
const float& g_float_55c4b4 = re::global<const float>(0x55c4b4);

uint8_t* obj_of(void* p) {
    return at<uint8_t*>(p, 0);
}
}  // namespace

// Setzt Bit 0x1000000 in +0x28, wenn der Zielpunkt (p2, bei p3 der Ankerpunkt über 0x42d5d0) im Radius des ersten
// Eintrags der Liste +0xd0 liegt (Radius +0x88, bei p4 minus 0x55c358 und quadriert, sonst Quadrat minus 1.0; bei p6
// zählt die Höhe als g_volume_min). Rückgabe 1 bei gesetztem Bit, sonst 0 (Bit gelöscht).
// FUNCTION: STTA 0x4235f0
int __cdecl range_flag_update_4235f0(void* p1, const float* p2, int p3, int p4, int p5, int p6) {
    float v[3] = {};
    if (p3 == 0) {
        if (!p2) {
            if (at<uint32_t>(p1, 0x28) & 0x1000000) at<uint32_t>(p1, 0x28) &= 0xfeffffff;
            return 0;
        }
        v[0] = p2[0];
        v[1] = p2[1];
        v[2] = p2[2];
    } else {
        locator_resolve_checked_42d5d0(reinterpret_cast<void*>(static_cast<intptr_t>(p3)),
                                       reinterpret_cast<int*>(static_cast<intptr_t>(p5)),
                                       reinterpret_cast<uint32_t*>(v), nullptr);
    }
    void* n = list_first(obj_of(p1) + 0xd0);
    if (n) {
        uint8_t* o = obj_of(p1);
        const float dx = v[0] - at<float>(o, 0x20);
        const float dy = v[1] - at<float>(o, 0x24);
        float dz = v[2] - at<float>(o, 0x28);
        if (p6 != 0) dz = g_volume_min;
        const float s = dz * dz + dy * dy + dx * dx;
        const float r = at<float>(n, 0x88);
        float lim;
        if (p4 != 0) {
            const float t = r - g_float_55c358;
            lim = t * t;
        } else {
            lim = r * r - g_float_one;
        }
        if (!(s >= lim)) {
            at<uint32_t>(p1, 0x28) |= 0x1000000;
            return 1;
        }
    }
    if (at<uint32_t>(p1, 0x28) & 0x1000000) at<uint32_t>(p1, 0x28) &= 0xfeffffff;
    return 0;
}
RE_HOOK(0x4235f0, range_flag_update_4235f0, "8b 44 24 0c 83 ec 0c 85 c0");

// Dreht p1 über 0x42ba00 schrittweise zum Punkt p3 (Bezug p5/p6 bei p4 != 0, sonst die eigene Position). Die Ausgaben
// von 0x42ba00 landen wie im Original in den Stapelplätzen von p5, p1, p3 und p4. Ist der Winkel nicht 0: Richtung in
// der Ebene über 0x53c3e0 nachführen (nach p8, *p7 = 1), Nachricht 0x1f und 0x1b; bei kleinem Rest +0x114..+0x11c von
// p2 wiederherstellen. Rückgabe 1, wenn der Platz von p1 danach 0 ist.
// FUNCTION: STTA 0x423eb0
int __cdecl turn_toward_point_423eb0(void* p1, void* p2, const float* p3, float p4, const float* p5, const float* p6,
                                     int* p7, float* p8) {
    void* const self = p1;
    const float* const target = p3;
    const uint32_t saved[3] = {at<uint32_t>(p2, 0x114), at<uint32_t>(p2, 0x118), at<uint32_t>(p2, 0x11c)};
    float d[3];
    const float* ref = nullptr;
    if (std::bit_cast<uint32_t>(p4) != 0) {
        d[0] = target[0] - p5[0];
        d[1] = target[1] - p5[1];
        d[2] = target[2] - p5[2];
        ref = p6;
    } else {
        uint8_t* o = obj_of(self);
        d[0] = target[0] - at<float>(o, 0x20);
        d[1] = target[1] - at<float>(o, 0x24);
        d[2] = target[2] - at<float>(o, 0x28);
    }
    uint32_t slot1 = reinterpret_cast<uint32_t>(p1);
    uint32_t slot3 = reinterpret_cast<uint32_t>(p3);
    uint32_t slot4 = std::bit_cast<uint32_t>(p4);
    uint32_t slot5 = reinterpret_cast<uint32_t>(p5);
    const float c = fpu_cos(at<float>(self, 0xbc));
    turn_step_42ba00(p2, at<int>(self, 0xb4), reinterpret_cast<const float*>(at<uint8_t*>(obj_of(self), 0xc4) + 0x54),
                     ref, d, at<float>(self, 0xb8), at<int>(self, 0xbc), c, &slot5, &slot1,
                     reinterpret_cast<float*>(&slot3), reinterpret_cast<float*>(&slot4));
    if (p7) *p7 = 0;
    const float ang = std::bit_cast<float>(slot3);
    if (ang < g_volume_min || ang > g_volume_min) {
        uint8_t* o = obj_of(self);
        float dd[3] = {target[0] - at<float>(o, 0x20), target[1] - at<float>(o, 0x24), 0.0f};
        if (vec3_normalize_53ca50(dd) > static_cast<double>(g_float_one)) {
            const float step = frame_seconds_avg() * g_float_55c344;
            vec3_rotate_toward_53c3e0(reinterpret_cast<const float*>(at<uint8_t*>(obj_of(self), 0xc4) + 0x54), dd, step,
                                      dd);
            if (p7) {
                p8[0] = dd[0];
                p8[1] = dd[1];
                p8[2] = dd[2];
                *p7 = 1;
            }
            input_dispatch(at<int>(obj_of(self), 0xc8), 0x1f, dd, nullptr);
            if (at<int>(self, 0x3c) != 5) input_dispatch(at<int>(obj_of(self), 0xc8), 0x1b, nullptr, nullptr);
        }
        if (!(std::bit_cast<float>(slot4) >= g_float_55c358)) {
            at<uint32_t>(p2, 0x114) = saved[0];
            at<uint32_t>(p2, 0x118) = saved[1];
            at<uint32_t>(p2, 0x11c) = saved[2];
        }
    }
    return slot1 == 0;
}
RE_HOOK(0x423eb0, turn_toward_point_423eb0, "83 ec 18 8b 44 24 20 53 55");

// Bewegungsschritt zum Punkt p3: Drehung über 0x4240b0 (ggf. erst 0x423eb0), Richtung über 0x422fa0, Nachricht
// 0x23c/0x23d an den ersten Eintrag der Liste +0xd0 und Auswertung der Antwortbits: 0x10 nächster Eintrag (0x423a40),
// 4: 5, 8: 3, 2: 4 (ggf. 0x424bf0), 1: Ankunft (0x4213a0, Flag 2, 0x42e340), sonst Nachricht 0x1f mit der Richtung.
// Rückgabe wie EAX.
// FUNCTION: STTA 0x424940
int __cdecl move_to_point_step_424940(int p1, void* p2, const float* p3, int p4, int p5) {
    int turned = 0;
    const int last = list_last_or_dispatch_12a_49ae40(at<int>(p2, 0));
    const int h = input_dispatch(at<int>(obj_of(p2), 0xcc), 0x216, nullptr, nullptr);
    void* const hp = reinterpret_cast<void*>(static_cast<intptr_t>(h));
    void* n = list_first(obj_of(p2) + 0xd0);
    if (!n) return 0;
    uint32_t ang[3];
    float d[3];
    float out[3];
    int r = turn_step_vec_4240b0(p2, hp, p3, ang, 0, nullptr, nullptr);
    if (r == 0 && at<int>(p2, 0x3c) != 5) {
        turn_toward_point_423eb0(p2, hp, p3, 0.0f, nullptr, nullptr, &turned, out);
        r = turn_step_vec_4240b0(p2, hp, p3, ang, 0, nullptr, nullptr);
    }
    dir_from_angles_422fa0(h, reinterpret_cast<float*>(at<uint8_t*>(obj_of(p2), 0xc4) + 0x54), d,
                           reinterpret_cast<float*>(ang));
    if (p4 != 0) {
        turn_toward_point_423eb0(p2, hp, p3, 0.0f, nullptr, nullptr, nullptr, nullptr);
        at<int>(p2, 0x38) = 0x1c;
        at<int>(p2, 0xc0) = 0;
        at<int>(p2, 0x80) = 0;
        at<int>(p2, 0x48) = 0;
        at<int>(p2, 0x50) = 0;
        unit_anim_state_update_4213a0(p1, h, p2);
    }
    const uint32_t res =
        static_cast<uint32_t>(input_dispatch(at<int>(n, 0xcc), p5 != 0 ? 0x23d : 0x23c, const_cast<float*>(p3), d));
    if (!(res & 8) && turned != 0) input_dispatch(at<int>(obj_of(p2), 0xc8), 0x13, nullptr, out);
    if (res & 0x10) return list_select_next_423a40(p2) ? 0 : 1;
    if (res & 4) return 5;
    if (res & 8) return 3;
    if (res & 2) {
        if (at<int>(reinterpret_cast<void*>(static_cast<intptr_t>(last)), 8) != 0xb) move_dir_set_424bf0(p2, p3);
        return 4;
    }
    if ((res & 1) && r != 0) {
        turn_toward_point_423eb0(p2, hp, p3, 0.0f, nullptr, nullptr, nullptr, nullptr);
        at<int>(p2, 0x38) = 0x1c;
        at<int>(p2, 0xc0) = 0;
        at<int>(p2, 0x80) = 0;
        at<int>(p2, 0x48) = 0;
        at<int>(p2, 0x50) = 0;
        unit_anim_state_update_4213a0(p1, h, p2);
        at<uint32_t>(p2, 0x2c) |= 2;
        if (!dispatch_248_42e340(at<int>(p2, 0))) list_select_next_423a40(p2);
        return 1;
    }
    uint8_t* o = obj_of(p2);
    float dd[3] = {p3[0] - at<float>(o, 0x20), p3[1] - at<float>(o, 0x24), p3[2] - at<float>(o, 0x28)};
    input_dispatch(at<int>(o, 0xc8), 0x1f, dd, nullptr);
    return 0;
}
RE_HOOK(0x424940, move_to_point_step_424940, "83 ec 2c 53 55 56 8b 74 24 40");

// Prüft eine Wurfbahn von p1+0x18c (Richtung p2, Gefälle p4) in Schritten von g_float_55c31c bis p3 mit zwei
// Strahltests (0x54a280, 0x549420) je Schritt. Rückgabe 1 bei Treffer oder zu kurzer Bahn (p3 < g_const_55c32c), sonst
// 0.
// FUNCTION: STTA 0x426e80
int __cdecl arc_path_blocked_426e80(const float* p1, const float* p2, float p3, float p4) {
    if (!(p3 >= g_const_55c32c)) return 1;
    float t = 0.0f;
    float d2 = std::bit_cast<float>(0x3eb851ebu);
    float org[3] = {p1[0], p1[1], p1[2] + g_float_55c440};
    const float lim = p3 - g_float_55c31c;
    if (g_volume_min >= lim) return 0;
    const float step_len = std::bit_cast<float>(0x3f199999u);
    for (;;) {
        const float tp4 = t * p4;
        float dir[3] = {p2[0], p2[1], tp4 + p2[2]};
        vec3_normalize_53ca50(dir);
        float out[3];
        d2 = std::bit_cast<float>(0x3eb851ebu);
        const int r1 = ray_vs_bounds_54a280(global_5b7f14_get(), org, dir, step_len, out, &d2);
        const int r2 = ray_sphere_tree_trace_549420(global_5b7f14_get(), org, dir, step_len, out, &d2);
        if (r1 == 1 || r2 != 0) return 1;
        org[0] = t * p2[0] + p1[0];
        org[1] = t * p2[1] + p1[1];
        org[2] = (tp4 * x7_const_55c308 + p2[2]) * t + p1[2] + g_float_55c440;
        t = t + g_float_55c31c;
        if (t >= lim) return 0;
    }
}
RE_HOOK(0x426e80, arc_path_blocked_426e80, "d9 44 24 0c d8 1d 2c c3 55 00");

// Richtet einen Sprung zum Punkt p2 ein: Flugzeit aus der waagerechten Entfernung (Wurzel mal g_float_55c3d4) nach
// +0x178, Steigwert nach +0x17c, Start (+0x18c, +0x198) und Geschwindigkeit (+0x180..+0x188); Bahn über 0x426e80
// prüfen. Frei und Ziel über 0x488dc0 gültig: Nachricht 0x13 mit p2 und 0x17, sonst +0x178 = -1.0. Rückgabe wie EAX.
// FUNCTION: STTA 0x424d90
int __cdecl jump_arc_setup_424d90(void* p1, const float* p2) {
    uint8_t* o = obj_of(p1);
    at<int>(p1, 0x174) = 0;
    const float dx = p2[0] - at<float>(o, 0x20);
    const float dy = p2[1] - at<float>(o, 0x24);
    const float s = dy * dy + dx * dx;
    const float t = static_cast<float>(sqrt_guarded_53c9f0(s)) * g_float_55c3d4;
    const float u = t * x7_const_55c308;
    at<float>(p1, 0x178) = u;
    if (t > g_float_55c358)
        at<float>(p1, 0x17c) = g_float_55c42c / (t * const_55c34c);
    else
        at<uint32_t>(p1, 0x17c) = 0xc21ccccd;
    o = obj_of(p1);
    for (int i = 0; i < 3; ++i) at<uint32_t>(p1, 0x18c + i * 4) = at<uint32_t>(o, 0x20 + i * 4);
    for (int i = 0; i < 3; ++i) at<uint32_t>(p1, 0x198 + i * 4) = at<uint32_t>(o, 0x20 + i * 4);
    const float k = at<float>(p1, 0x17c);
    at<float>(p1, 0x180) = (p2[0] - at<float>(p1, 0x18c)) / t;
    at<float>(p1, 0x184) = (p2[1] - at<float>(p1, 0x190)) / t;
    at<int>(p1, 0x170) = 0;
    at<float>(p1, 0x188) = (p2[2] - at<float>(p1, 0x194)) / t - k * t * x7_const_55c308;
    const int r = arc_path_blocked_426e80(&at<float>(p1, 0x18c), &at<float>(p1, 0x180), u + u, k);
    void* f = find_entry_containing_point_488dc0(g_node_5d20fc, p2);
    if (!f || r == 1) {
        at<uint32_t>(p1, 0x178) = 0xbf800000;
        return reinterpret_cast<int>(f);
    }
    input_dispatch(at<int>(obj_of(p1), 0xc8), 0x13, const_cast<float*>(p2), nullptr);
    return input_dispatch(at<int>(obj_of(p1), 0xc8), 0x17, nullptr, nullptr);
}
RE_HOOK(0x424d90, jump_arc_setup_424d90, "53 55 56 8b 74 24 10 57");

// Zeichnet ein bildschirmparalleles Viereck am Punkt p3: Projektion über den Matrixstapel 0x5cee40 und die Kamera
// (p1+0x54)->+8, Raster der Ausgabe p1+0x50, Farben zwischen den Tabellen 0x561cb0 und 0x561cac nach 0x54e0dd(p2),
// Aufruf über Funktionstabelle +0xd4. Hinter der Kamera nichts. Rückgabe das Ergebnis des Zeichenaufrufs, sonst 0.
// FUNCTION: STTA 0x427540
int __cdecl screen_quad_draw_427540(void* p1, int p2, const float* p3) {
    const float a = static_cast<float>(crt_atof_54e0dd(p2)) * g_float_55c460;
    void* cam = at<void*>(at<void*>(p1, 0x54), 8);
    float v[3];
    vec3_transform(static_cast<const float*>(stack_top_53c8f0(reinterpret_cast<void*>(0x5cee40))), p3, v);
    const float n = at<float>(cam, 0x14);
    if (!(-n > v[2])) return 0;
    void* r = at<void*>(p1, 0x50);
    const float k = -(v[2] * n);
    const float kx = k * at<float>(r, 0x18);
    const float ky = k * at<float>(r, 0x1c);
    const int ix = static_cast<int>(v[0] / kx);
    const float x = static_cast<float>(ix) * kx;
    const int iy = static_cast<int>(v[1] / ky);
    const float y = static_cast<float>(iy) * ky;
    const float z = v[2];
    const float hx = kx * g_float_55c310;
    const float h2 = ky + ky;
    uint32_t q[28] = {};
    const auto* const tb0 = reinterpret_cast<const uint8_t*>(0x561cb0);
    const auto* const tb1 = reinterpret_cast<const uint8_t*>(0x561cac);
    for (int i = 0; i < 4; ++i) {
        const int b0 = tb0[i];
        const int diff = static_cast<int>(tb1[i]) - b0;
        const uint8_t c = static_cast<uint8_t>(static_cast<int>(static_cast<float>(diff) * a + static_cast<float>(b0)));
        reinterpret_cast<uint8_t*>(&q[0 * 7 + 1])[i] = static_cast<uint8_t>(b0);
        reinterpret_cast<uint8_t*>(&q[1 * 7 + 1])[i] = static_cast<uint8_t>(b0);
        reinterpret_cast<uint8_t*>(&q[2 * 7 + 1])[i] = c;
        reinterpret_cast<uint8_t*>(&q[3 * 7 + 1])[i] = c;
    }
    for (int j = 0; j < 4; ++j) {
        at<float>(q, j * 0x1c + 8) = x;
        at<float>(q, j * 0x1c + 0xc) = y;
        at<float>(q, j * 0x1c + 0x10) = z;
        at<uint32_t>(q, j * 0x1c + 0x14) = 0;
        at<uint32_t>(q, j * 0x1c + 0x18) = 0;
    }
    const float sx = (hx + x) * a + (x - hx) * (g_float_one - a);
    at<float>(q, 0x00 + 8) = x - hx;
    at<float>(q, 0x00 + 0xc) = y + h2;
    at<float>(q, 0x1c + 8) = x - hx;
    at<float>(q, 0x1c + 0xc) = y - h2;
    at<float>(q, 0x38 + 8) = sx;
    at<float>(q, 0x38 + 0xc) = y - h2;
    at<float>(q, 0x54 + 8) = sx;
    at<float>(q, 0x54 + 0xc) = y + h2;
    using draw_fn = int(__cdecl*)(void*, void*, int, int, int, int, int);
    const draw_fn draw = *reinterpret_cast<const draw_fn*>(at<uint8_t*>(at<void*>(r, 0x74), 8) + 0xd4);
    return draw(r, q, 4, 1, 0, 0, -1);
}
RE_HOOK(0x427540, screen_quad_draw_427540, "81 ec a0 00 00 00");

// Wie nearest_hit_42d320 mit drittem Kandidaten 0x42d260 (Ziel nach *p6, *p7): Treffer 1/2 kopieren (Rückgabe 1) bzw.
// beim Ziel den Punkt p1 + Wurzel(Abstand) * p2 berechnen (Rückgabe 2). Quadrat des Abstands nach *p5; nichts gefunden:
// 0.
// FUNCTION: STTA 0x42d0a0
int __cdecl nearest_hit_or_target_42d0a0(const float* p1, const float* p2, float p3, float* p4, float* p5, int* p6,
                                         int* p7) {
    const float sq = p3 * p3;
    float d2a = sq;
    float d2b = sq;
    float best = sq;
    int sel = 0;
    *p7 = 0;
    float out1[3];
    float out2[3];
    uint32_t out3[3];
    const int r1 = ray_vs_bounds_54a280(global_5b7f14_get(), p1, p2, p3, out1, &d2a);
    const int r2 = ray_sphere_tree_trace_549420(global_5b7f14_get(), p1, p2, p3, out2, &d2b);
    if (r1) {
        sel = 1;
        best = d2a;
    }
    if (r2 && !(d2b >= d2a)) {
        sel = 2;
        best = d2b;
    }
    const int r3 = find_target_121_42d260(reinterpret_cast<int>(p1), reinterpret_cast<int>(p2),
                                          reinterpret_cast<int>(&best), reinterpret_cast<int>(out3), p7);
    *p6 = r3;
    if (r3 && !(best >= d2b)) sel = 3;
    if (sel == 1) {
        p4[0] = out1[0];
        p4[1] = out1[1];
        p4[2] = out1[2];
        *p5 = d2a;
        return 1;
    }
    if (sel == 2) {
        p4[0] = out2[0];
        p4[1] = out2[1];
        p4[2] = out2[2];
        *p5 = d2b;
        return 1;
    }
    if (sel != 3) return 0;
    p4[0] = static_cast<float>(sqrt_guarded_53c9f0(best)) * p2[0];
    p4[1] = static_cast<float>(sqrt_guarded_53c9f0(best)) * p2[1];
    p4[2] = static_cast<float>(sqrt_guarded_53c9f0(best)) * p2[2];
    p4[0] = p1[0] + p4[0];
    p4[1] = p1[1] + p4[1];
    p4[2] = p1[2] + p4[2];
    *p5 = best;
    return 2;
}
RE_HOOK(0x42d0a0, nearest_hit_or_target_42d0a0, "83 ec 34 d9 44 24 40 d8 4c 24 40");

// Sammelt Hinderungsgründe als Bits: 4 zu weit (p1 > p3+0x88), 2 zu nah (p1 < p13), 0x10 kein Ziel (Liste +0xe0 bzw.
// Nachricht 0x244; sonst Art nach *p4), 0x20 Winkel (p2 * p7 < p12), 0x40 (p10 < p11), 8 wenn 0x4a6340 ablehnt, 0x80
// bei verfehltem Zufallswurf (p14 + 40 gegen 1..100). Ohne Hindernis außer 0x80: Nachricht 0x235 an p15. Rückgabe die
// Bits.
// FUNCTION: STTA 0x42d650
int __cdecl attack_check_flags_42d650(float p1, const float* p2, void* p3, int* p4, void** p5, const float* p6,
                                      const float* p7, const float* p8, int p9, float p10, float p11, float p12,
                                      float p13, float p14, void* p15) {
    uint32_t flags = 0;
    if (p1 > at<float>(p3, 0x88)) flags = 4;
    if (!(p1 >= p13)) flags |= 2;
    *p5 = list_first(static_cast<uint8_t*>(p3) + 0xe0);
    if (!*p5) *p5 = reinterpret_cast<void*>(input_dispatch(at<int>(p3, 0xcc), 0x244, nullptr, nullptr));
    void* e = *p5;
    if (!e)
        flags |= 0x10;
    else
        *p4 = at<int>(e, 0x1c);
    const float dot = p2[2] * p7[2] + p2[1] * p7[1] + p2[0] * p7[0];
    if (!(dot >= p12)) flags |= 0x20;
    if (!(p10 >= p11)) flags |= 0x40;
    if (!fn_4a6340(p2, &p1, p6, p8, p9, p3)) flags |= 8;
    uint32_t s[8] = {};
    const int roll = crt_rand_54e0bf() % 100 + 1;
    if (static_cast<int>(p14) + 0x28 < roll) {
        flags |= 0x80;
        s[7] = 1;
    } else {
        s[6] = 1;
    }
    if (p15 && (flags == 0 || flags == 0x80)) input_dispatch(at<int>(p15, 0xcc), 0x235, s, nullptr);
    return static_cast<int>(flags);
}
RE_HOOK(0x42d650, attack_check_flags_42d650, "d9 44 24 04 83 ec 20 53");

// Lädt das Modell der Waffe von *p1 (Art +0x3c: 1/2 Waffe aus +0x24 -> +0xf8, sonst +0x24): passt sie nicht zur Einheit
// (0x49b780), Meldung "Unit/Weapon Combination Error". Pfad über 0x49b7f0, Laden über 0x545d20. Rückgabe der
// Ausgabewert.
// FUNCTION: STTA 0x42d7d0
int __cdecl unit_weapon_model_load_42d7d0(int* p1, void* p2) {
    char msg[0x100];
    auto report = [&](int weapon) {
        char* const unit_name = *unit_type_entry(p1[0]);
        char* const weapon_name = *unit_type_entry(weapon);
        crt_sprintf(msg, cstr_at(0x563474), weapon_name, unit_name);
        iat_fn<decltype(MessageBoxA)>(0x55c20c)(nullptr, msg, cstr_at(0x563454), 0);
    };
    const int kind = p1[0xf];
    char* path;
    if (kind == 1 || kind == 2) {
        if (!unit_type_flags_and_49b780(at<int>(at<void*>(reinterpret_cast<void*>(p1[9]), 0xf8), 0x1c), p1[0]))
            report(at<int>(at<void*>(reinterpret_cast<void*>(p1[9]), 0xf8), 0x1c));
        path = pow_path_numbered_49b7f0(p1[0], 8, cstr_at(0x563450), cstr_at(kind == 1 ? 0x563448 : 0x56344c));
    } else {
        const int bits = unit_type_flags_and_49b780(at<int>(reinterpret_cast<void*>(p1[9]), 0x1c), p1[0]);
        if (!bits) report(at<int>(reinterpret_cast<void*>(p1[9]), 0x1c));
        path = pow_path_numbered_49b7f0(p1[0], static_cast<uint32_t>(bits), cstr_at(0x563450), &g_5b188c);
    }
    int out = 0;
    file_load_dispatch_wrapper_545d20(path, display_get(), &out, at<int>(p2, 0xa4));
    return out;
}
RE_HOOK(0x42d7d0, unit_weapon_model_load_42d7d0, "81 ec 04 01 00 00 56");

// Erzeugt bis zu p3 Blutspritzer (Bildtabelle 0/1/2 nach p5) an p2: Knoten aus Liste p1+0x10 bzw. 0x24 Byte vom Heap,
// vorn in p1+8, Geschwindigkeit Richtung (0x42e970) mal Restwert (p2+0x2c, je Spritzer um den Zähler kleiner), Sprite
// über 0x538f00 (Größe zufällig mal p2+0x28) mit Rückruf 0x42eda0. Beim ersten mit p4 == 1 in einem Drittel Flag 1.
// FUNCTION: STTA 0x42e760
void __cdecl gib_blood_spawn_42e760(void* p1, const float* p2, int p3, int p4, int p5) {
    int idx;
    if (p5 == 0)
        idx = 0;
    else if (p5 == 1)
        idx = 1;
    else if (p5 == 2)
        idx = 2;
    else
        return;
    const int tbl = table_5bb148_int(idx);
    int src[7] = {std::bit_cast<int>(p2[0]), std::bit_cast<int>(p2[1]), std::bit_cast<int>(p2[2]), 0, 0, 0, 0x3f800000};
    float rem = at<float>(const_cast<float*>(p2), 0x2c);
    float dir[3];
    vec_jitter_rotate_42e970(p2 + 3, p2 + 6, at<float>(const_cast<float*>(p2), 0x30), dir);
    if (p3 <= 0) return;
    for (int i = 0;;) {
        if (!(rem > g_float_55c33c)) return;
        void* g = list_take_first(static_cast<uint8_t*>(p1) + 0x10);
        if (!g) {
            g = heap_alloc(g_main_heap, 0x24);
            if (!g) {
                bt_message(cstr_at(0x5634d8));
                return;
            }
        }
        list_push_front(static_cast<uint8_t*>(p1) + 8, g);
        at<int>(g, 0x18) = 0;
        at<void*>(g, 0x1c) = p1;
        at<int>(g, 8) = 0;
        at<int>(g, 0x20) = p5;
        at<float>(g, 0xc) = dir[0] * rem;
        at<float>(g, 0x10) = dir[1] * rem;
        at<float>(g, 0x14) = dir[2] * rem;
        if (i == 0 && p4 == 1 && crt_rand_54e0bf() % 3 == 0) at<uint32_t>(g, 8) |= 1;
        const int rnd = crt_rand_54e0bf();
        const float size = ((static_cast<float>(rnd) * g_float_55c4ac) * g_const_55c32c + g_float_55c4a8) *
                           at<float>(const_cast<float*>(p2), 0x28) * g_float_55c4a4;
        void* e = list_d0_add_entry_538f00(global_5b7f14_get(), tbl, src, fbits(size), fbits(size), 0x3e99999a, nullptr,
                                           0x4008c8);
        if (!e) {
            bt_message(cstr_at(0x5634ac));
            list_delete(g);
            return;
        }
        fields58_5c_set_538ee0(e, 0x42eda0, reinterpret_cast<int>(g));
        rem = rem - static_cast<float>(i);
        ++i;
        if (i >= p3) return;
    }
}
RE_HOOK(0x42e760, gib_blood_spawn_42e760, "8b 44 24 14 83 ec 34 83 e8 00");

// Erzeugt ein Gib-Sprite (Bildtabelle 3/4/5 nach p5) an p2: Knoten aus Liste p1+0x20 bzw. 0x14 Byte vom Heap, vorn in
// p1+0x18, Sprite über 0x538f00 (Drehung und Größe zufällig, Größe mal p4), Fläche über 0x53e0d0, Rückruf 0x42f0b0.
// FUNCTION: STTA 0x42ef10
void __cdecl gib_sprite_spawn_42ef10(void* p1, const float* p2, int, float p4, int p5) {
    int idx;
    if (p5 == 0)
        idx = 3;
    else if (p5 == 1)
        idx = 4;
    else if (p5 == 2)
        idx = 5;
    else
        return;
    const int tbl = table_5bb148_int(idx);
    void* g = list_take_first(static_cast<uint8_t*>(p1) + 0x20);
    if (!g) {
        g = heap_alloc(g_main_heap, 0x14);
        if (!g) {
            bt_message(cstr_at(0x5635dc));
            return;
        }
    }
    list_push_front(static_cast<uint8_t*>(p1) + 0x18, g);
    const int r1 = crt_rand_54e0bf();
    int src[7] = {std::bit_cast<int>(p2[0]),
                  std::bit_cast<int>(p2[1]),
                  std::bit_cast<int>(p2[2]),
                  fbits(static_cast<float>(r1) * g_float_55c4b4),
                  0,
                  0,
                  0};
    const int r2 = crt_rand_54e0bf();
    const float size =
        ((static_cast<float>(r2) * g_float_55c4ac) * g_float_55c380 + g_float_55c4b0) * p4 * g_float_55c320;
    src[6] = fbits(size);
    void* e =
        list_d0_add_entry_538f00(global_5b7f14_get(), tbl, src, fbits(size), fbits(size), 0x3f800000, nullptr, 0x1048);
    if (!e) {
        bt_log(cstr_at(0x56359c));
        return;
    }
    const int surf = fn_53e0d0(e, 2.0f, 0x109, 2, -1, 0, 0, 5, 0x10, 1.0f, 1.0f);
    if (!surf) {
        bt_log(cstr_at(0x563574));
        list_delete_safe(e);
        return;
    }
    at<int>(g, 8) = 0;
    at<void*>(g, 0x10) = p1;
    at<int>(g, 0xc) = surf;
    fields58_5c_set_538ee0(e, 0x42f0b0, reinterpret_cast<int>(g));
}
RE_HOOK(0x42ef10, gib_sprite_spawn_42ef10, "8b 44 24 14 83 ec 1c 83 e8 00");

// Bewegungsschritt mit Abprallen: Beschleunigung (0x42fac0, +4..+0xc mal Bildzeit) auf die Geschwindigkeit
// +0x10..+0x18, Betrag nach +0x1c, Strahltest 0x4a59c0 von +0x2c. Treffer: bis zu 5 Abpraller an flachen Flächen
// (Nachricht 0x361, Geschwindigkeit = Betrag mal Normale, +0x4c erhöht), sonst Halt (0x360). Neue Position über
// 0x42fd80 nach +0x20, alte nach +0x2c. Rückgabe wie EAX: p + 0x20.
// FUNCTION: STTA 0x42fe10
int __cdecl bounce_step_42fe10(void* p) {
    motion_accel_42fac0(p);
    const float a = frame_seconds_avg() * at<float>(p, 4);
    const float b = frame_seconds_avg() * at<float>(p, 8);
    const float c = frame_seconds_avg() * at<float>(p, 0xc);
    const float vx = a + at<float>(p, 0x10);
    at<float>(p, 0x10) = vx;
    const float vy = b + at<float>(p, 0x14);
    at<float>(p, 0x14) = vy;
    const float vz = c + at<float>(p, 0x18);
    at<float>(p, 0x18) = vz;
    const float s = vz * vz + vy * vy + vx * vx;
    at<float>(p, 0x1c) = static_cast<float>(sqrt_guarded_53c9f0(s));
    float m[3];
    m[0] = frame_seconds_avg() * at<float>(p, 0x10);
    m[1] = frame_seconds_avg() * at<float>(p, 0x14);
    m[2] = frame_seconds_avg() * at<float>(p, 0x18);
    float dir[3] = {m[0], m[1], m[2]};
    const float len = static_cast<float>(vec3_normalize_53ca50(dir));
    float hit[3];
    float nrm[3];
    int obj = 0;
    float pos[3];
    if (fn_4a59c0(&at<float>(p, 0x2c), dir, len, hit, nrm, &obj, 1, 0) == 1) {
        pos[0] = hit[0];
        pos[1] = hit[1];
        pos[2] = hit[2];
        bool bounce;
        if (at<int>(p, 0xb8) > 4)
            bounce = false;
        else if (!(nrm[2] > g_float_55c33c))
            bounce = true;
        else if (!obj)
            bounce = false;
        else
            bounce = at<int>(reinterpret_cast<void*>(static_cast<intptr_t>(obj)), 0x24) == 0;
        if (bounce) {
            input_dispatch(at<int>(at<void*>(p, 0xa0), 0xcc), 0x361, nullptr, nullptr);
            at<float>(p, 0x10) = at<float>(p, 0x1c) * nrm[0];
            at<int>(p, 0xb8) += 1;
            at<float>(p, 0x14) = at<float>(p, 0x1c) * nrm[1];
            at<float>(p, 0x18) = at<float>(p, 0x1c) * nrm[2];
            at<float>(p, 0x4c) = at<float>(p, 0x4c) + g_float_55c338;
        } else {
            input_dispatch(at<int>(at<void*>(p, 0xa0), 0xcc), 0x360, nullptr, nullptr);
            at<int>(p, 0xb8) = 0;
        }
    } else {
        pos[0] = m[0] + at<float>(p, 0x20);
        pos[1] = m[1] + at<float>(p, 0x24);
        pos[2] = m[2] + at<float>(p, 0x28);
        at<int>(p, 0xb8) = 0;
    }
    clamp_to_camera_42fd80(pos);
    at<uint32_t>(p, 0x2c) = at<uint32_t>(p, 0x20);
    at<uint32_t>(p, 0x30) = at<uint32_t>(p, 0x24);
    at<uint32_t>(p, 0x34) = at<uint32_t>(p, 0x28);
    at<float>(p, 0x20) = pos[0];
    at<float>(p, 0x24) = pos[1];
    at<float>(p, 0x28) = pos[2];
    return reinterpret_cast<int>(static_cast<uint8_t*>(p) + 0x20);
}
RE_HOOK(0x42fe10, bounce_step_42fe10, "83 ec 44 56 8b 74 24 4c 57");

// ---- Paket w16_0
namespace {
auto* const id_in_set_41f960 = re::orig<int __cdecl(int)>(0x41f960);
auto* const id_in_set_41f9b0 = re::orig<int __cdecl(int)>(0x41f9b0);
auto* const id_in_set_41fb40 = re::orig<int __cdecl(int)>(0x41fb40);
auto* const matrix_transform_vec3_53c7d0 = re::orig<void __cdecl(const float*, const float*, float*)>(0x53c7d0);
auto* const icon_add_496d70 = re::orig<void* __cdecl(const char*, uint32_t)>(0x496d70);
auto* const dispatch_13c_field10_49b8f0 = re::orig<int __cdecl(int, int*)>(0x49b8f0);
auto* const spw_set_slot_speed = re::orig<int __cdecl(void*, uint32_t, float)>(0x540300);
auto* const list_init = re::orig<void* __cdecl(void*)>(0x53bf30);
auto* const object_sample_rgb_4970c0 = re::orig<int __cdecl(void*)>(0x4970c0);
auto* const rzone_table_update_4f2b10 = re::orig<void __cdecl(void*, void*, int)>(0x4f2b10);
const float& g_float_55c354 = re::global<const float>(0x55c354);
const float& g_float_55c370 = re::global<const float>(0x55c370);
const float& g_float_55c448 = re::global<const float>(0x55c448);
const float& g_float_55c44c = re::global<const float>(0x55c44c);
const float& g_float_55c450 = re::global<const float>(0x55c450);
const float& g_float_55c454 = re::global<const float>(0x55c454);
const float& g_float_55c458 = re::global<const float>(0x55c458);
const float& g_float_55c45c = re::global<const float>(0x55c45c);
uint8_t* unit_of_p(void* p) {
    return static_cast<uint8_t*>(as_ptr(at<int>(p, 0)));
}

// Eckpunkt für die Zeichenfunktion +0xf0 bzw. 0x53e340 (28 Byte): Wort 0, Farbe, Position, Texturkoordinaten.
struct QuadVertex {
    uint32_t w0;
    uint32_t color;
    float pos[3];
    float s;
    float t;
};
}  // namespace

// Nächstes Ziel für p (*p = Einheit) aus deren Liste (+0xf0, Zahl +0xf4): Maske +0x14 passt zu +0x18 des Objekts von
// Meldung 0x123, Typ +0x1c unter 0x1d oder über 0x1e außer 0x2d, 0x21c meldet 0, nicht ausgeschlossen (0x423720 bei
// Modus p+0x64 & 3 <= 1, 0x4a5730) und innerhalb Reichweite (+0x88 mal Faktor aus Meldung 0x250, im Quadrat). Das
// bisherige Ziel (Id p+4) wird sofort genommen, wenn erlaubt (0x429d40) und Modus 3 oder p+0x84 > 0, sonst das nächste
// erlaubte. Bei Zielwechsel Ort über 0x42d480 neu bestimmen. Ohne Ziel p+4 = 0 und p+0x84 = -1. *out_dist = Abstand im
// Quadrat (1e17 ohne Ziel), *out_flag aus 0x4235f0. Rückgabe: das Zielobjekt oder 0. Vergleiche mit NaN-Verhalten des
// Originals.
// FUNCTION: STTA 0x423260
int __cdecl target_find_nearest_423260(void* p, float* out_dist, int* out_flag) {
    void* const first = list_first(unit_of_p(p) + 0xd0);
    int type = 0;
    if (first) {
        type = at<int>(first, 0x1c);
        if (type == 0xc2) type = input_dispatch(at<int>(first, 0xcc), 0x426, nullptr, nullptr);
    }
    int mode_ok = (at<uint32_t>(p, 0x64) & 3) == 3 ? 1 : 0;
    if (at<float>(p, 0x84) > g_volume_min) mode_ok = 1;
    float best_d = std::bit_cast<float>(0x5bb1a2bcu);  // 1e17
    uint8_t* best = nullptr;
    int self_seen = 0;
    void* const q = as_ptr(input_dispatch(global_5b7ec4_get(), 0x123, as_ptr(at<int>(unit_of_p(p), 0x14)), nullptr));
    uint8_t* u = unit_of_p(p);
    for (uint32_t i = 0; i < at<uint32_t>(u, 0xf4); ++i, u = unit_of_p(p)) {
        uint8_t* o = at<uint8_t**>(u, 0xf0)[i];
        if (!(at<uint32_t>(q, 0x18) & at<uint32_t>(o, 0x14))) continue;
        const uint32_t ot = at<uint32_t>(o, 0x1c);
        if (ot >= 0x1d && (ot <= 0x1e || ot == 0x2d)) continue;
        if (input_dispatch(at<int>(o, 0xcc), 0x21c, nullptr, nullptr)) continue;
        int excluded = 0;
        if ((at<uint32_t>(p, 0x64) & 3) <= 1 && !field1c_not_10_1b(at<uint8_t**>(unit_of_p(p), 0xf0)[i])) excluded = 1;
        if (is_33_36_or_39_3b_4a5730(at<int>(at<uint8_t**>(unit_of_p(p), 0xf0)[i], 0x1c))) excluded = 1;
        const int allowed = cmd_allowed_for_type_429d40(type, at<int>(p, 0), at<uint8_t**>(unit_of_p(p), 0xf0)[i]);
        uint8_t* const uu = unit_of_p(p);
        const float range = at<float>(uu, 0x88);
        o = at<uint8_t**>(uu, 0xf0)[i];
        const float dx = at<float>(o, 0x20) - at<float>(uu, 0x20);
        const float dy = at<float>(o, 0x24) - at<float>(uu, 0x24);
        const float dz = at<float>(o, 0x28) - at<float>(uu, 0x28);
        const float d2 = dz * dz + dy * dy + dx * dx;
        const float* const factor =
            static_cast<const float*>(as_ptr(input_dispatch(at<int>(o, 0xcc), 0x250, nullptr, nullptr)));
        const float r = range * *factor;
        // FCOMPP, TEST AH,1: kleiner oder NaN gilt als in Reichweite.
        if (d2 >= r * r || excluded) continue;
        o = at<uint8_t**>(unit_of_p(p), 0xf0)[i];
        if (at<int>(o, 0x10) == at<int>(p, 4)) {
            self_seen = 1;
            if (allowed && mode_ok == 1) {
                best_d = d2;
                best = at<uint8_t**>(unit_of_p(p), 0xf0)[i];
                break;
            }
        }
        if (!(d2 >= best_d) && allowed) {
            best = o;
            best_d = d2;
        }
    }
    auto drop_selection = [p] {
        if (at<uint32_t>(p, 0x2c) & 0x100) {
            list_select_entry_423930(p, at<int>(p, 0x24), 0);
            at<uint32_t>(p, 0x2c) &= ~0x100u;
        }
    };
    if (best) {
        at<int>(p, 0xc0) = 0;
        if (at<int>(p, 4) != at<int>(best, 0x10)) {
            float pos[3];
            uint32_t dir[3];
            if (first) {
                locator_pos_dir_get_423de0(first, reinterpret_cast<uint32_t*>(pos), dir);
            } else {
                uint8_t* const un = unit_of_p(p);
                pos[0] = at<float>(un, 0x20);
                pos[1] = at<float>(un, 0x24);
                pos[2] = at<float>(un, 0x28);
                pos[2] = pos[2] + g_float_one;
            }
            locator_find_or_default_42d480(best, reinterpret_cast<int>(pos), &at<int>(p, 0xc), &at<uint32_t>(p, 0x14),
                                           nullptr);
            drop_selection();
        }
        at<int>(p, 4) = at<int>(best, 0x10);
        if (!mode_ok) at<uint32_t>(p, 0x84) = 0x3ecccccd;
        if (out_flag)
            *out_flag = range_flag_update_4235f0(p, nullptr, reinterpret_cast<int>(best), 1,
                                                 reinterpret_cast<int>(&at<int>(p, 0xc)), 0);
    } else {
        if (at<uint32_t>(p, 0x28) & 0x1000000) at<uint32_t>(p, 0x28) &= ~0x1000000u;
        at<int>(p, 4) = 0;
        at<uint32_t>(p, 0x84) = 0xbf800000;
        if (out_flag) *out_flag = 0;
        drop_selection();
    }
    if (!self_seen) at<int>(p, 0x6c) = 0;
    if (out_dist) *out_dist = best_d;
    return reinterpret_cast<int>(best);
}
RE_HOOK(0x423260, target_find_nearest_423260, "83 ec 38 53 55 56 8b 74 24 48");

// Befehlsschritt gegen ein Ziel: Ort und Richtung vom ersten Eintrag der Liste +0xd0 (0x423de0), Zielpunkt über
// 0x42d5d0, Drehen über 0x4240b0 / 0x423eb0, dann Meldung 0x23b an den Eintrag; deren Bits steuern Anhalten (4),
// Rückgabe 3 (8), Bewegungsrichtung (2, Rückgabe 4) oder Weiterschalten (1, Rückgabe 1). Ohne Freigabe 0x42e340 oder
// bei Bit 0x10: 2, wenn 0x423a40 nichts liefert, sonst 0. Rückgabe 1 auch, wenn 0x42cfa0 greift und der letzte Befehl
// nicht Typ 1 ist.
// FUNCTION: STTA 0x4241d0
int __cdecl cmd_target_step_4241d0(int a0, void* p, void* target, int* arg3, int arg4) {
    int turned = 0;
    uint8_t* const cmd = static_cast<uint8_t*>(as_ptr(list_last_or_dispatch_12a_49ae40(at<int>(p, 0))));
    void* const q = as_ptr(input_dispatch(at<int>(unit_of_p(p), 0xcc), 0x216, nullptr, nullptr));
    void* const first = list_first(unit_of_p(p) + 0xd0);
    if (!first) return 0;
    int type = at<int>(first, 0x1c);
    if (type == 0xc2) type = input_dispatch(at<int>(first, 0xcc), 0x426, nullptr, nullptr);
    select_entry_c8_42b3a0(p);
    float loc_pos[3];
    float loc_dir[3];
    const int loc =
        locator_pos_dir_get_423de0(first, reinterpret_cast<uint32_t*>(loc_pos), reinterpret_cast<uint32_t*>(loc_dir));
    if (at<uint8_t>(send_122_49ab00(), 0x80) & 8)
        draw_dir_line_427740(&at<float>(unit_of_p(p), 0x20), &at<float>(at<void*>(unit_of_p(p), 0xc4), 0x54),
                             at<float>(first, 0x88));
    if (first_entry_type_in_set_42cfa0(unit_of_p(p)) && at<int>(cmd, 8) != 1) {
        if ((at<uint32_t>(p, 0x64) & 3) == 3) select_best_entry_42b8b0(p);
        return 1;
    }
    if (!cmd_allowed_for_type_429d40(static_cast<uint32_t>(type), at<int>(p, 0), target)) return 0;
    float goal[3] = {};
    uint32_t angles[3] = {};
    float turn_dir[3] = {};
    const float loc_f = std::bit_cast<float>(loc);  // 0x423eb0 erhält den Rückgabewert von 0x423de0 als viertes Wort
    locator_resolve_checked_42d5d0(target, arg3, reinterpret_cast<uint32_t*>(goal), nullptr);
    int r = turn_step_vec_4240b0(p, q, goal, angles, loc, loc_pos, loc_dir);
    if (r == 0 && at<int>(p, 0x3c) != 5) {
        turn_toward_point_423eb0(p, q, goal, loc_f, loc_pos, loc_dir, &turned, turn_dir);
        r = turn_step_vec_4240b0(p, q, goal, angles, loc, loc_pos, loc_dir);
    }
    auto start_move = [&] {
        turn_toward_point_423eb0(p, q, goal, loc_f, loc_pos, loc_dir, nullptr, nullptr);
        at<int>(p, 0x38) = 0x1c;
        at<int>(p, 0xc0) = 0;
        at<int>(p, 0x80) = 0;
        at<int>(p, 0x48) = 0;
        at<int>(p, 0x50) = 0;
        unit_anim_state_update_4213a0(a0, reinterpret_cast<int>(q), p);
    };
    if (arg4) {
        start_move();
    } else if (at<int>(p, 0x3c) == 5) {
        at<int>(q, 0x114) = 0;
        at<int>(q, 0x11c) = 0;
    }
    const uint32_t flags = static_cast<uint32_t>(input_dispatch(at<int>(first, 0xcc), 0x23b, target, as_ptr(*arg3)));
    const uint32_t stop = flags & 8;
    if (!stop && turned) input_dispatch(at<int>(unit_of_p(p), 0xc8), 0x13, nullptr, turn_dir);
    if (!(flags & 0x10) && dispatch_248_42e340(at<int>(p, 0))) {
        if (flags & 4) {
            if (at<int>(p, 0xe4) != 0) return 0;
            if (at<uint8_t>(p, 0x28) & 0x10) return 0;
            if (at<int>(cmd, 8) == 0xb) return 0;
            if ((at<uint32_t>(p, 0x64) & 3) != 3) return 0;
            input_dispatch(at<int>(unit_of_p(p), 0xc8), 0x15, goal, nullptr);
            at<int>(p, 0x38) = 5;
            at<int>(p, 0x3c) = 5;
            at<int>(p, 0xc0) = 0;
            at<int>(p, 0xc4) = 0;
            return 0;
        }
        if (stop) return 3;
        if (flags & 2) {
            if (at<int>(cmd, 8) != 0xb) move_dir_set_424bf0(p, goal);
            return 4;
        }
        if (!(flags & 1) || r == 0) return 0;
        start_move();
        at<uint32_t>(p, 0x2c) |= 1;
        if (!dispatch_248_42e340(at<int>(p, 0))) list_select_next_423a40(p);
        input_dispatch_21e_42bec0(p);
        return 1;
    }
    return list_select_next_423a40(p) ? 0 : 2;
}
RE_HOOK(0x4241d0, cmd_target_step_4241d0, "83 ec 44 53 55 56 8b 74 24 58");

// Auf ein Ziel drehen (Punkt aus Meldung 0x24d des Ziels oder point): 0x4240b0 / 0x423eb0 wie bei 0x4241d0, Richtung
// über 0x422fa0. Ist das Drehen nicht fertig und 0x41fc40 meldet 0, nur Blickrichtung 0x1f setzen und 0 zurückgeben.
// Sonst Meldung 0x23b (Daten: Id, Mündungspunkt aus Kindknoten 0x5631b4 oder 0x5631b0/0x560a78 je nach Typ, Zielpunkt,
// Richtung der Mündung) an das Objekt aus Meldung 0x113 (Typ 0xc5); Rückgabe 1.
// FUNCTION: STTA 0x424590
int __cdecl turn_to_target_send_23b_424590(int, void* p, void* target, const float* point) {
    int turned = 0;
    void* const q = as_ptr(input_dispatch(at<int>(unit_of_p(p), 0xcc), 0x216, nullptr, nullptr));
    const int qi = reinterpret_cast<int>(q);
    float goal[3];
    if (!target) {
        goal[0] = point[0];
        goal[1] = point[1];
        goal[2] = point[2];
    } else {
        input_dispatch(at<int>(target, 0xcc), 0x24d, goal, nullptr);
    }
    uint32_t angles[3] = {};
    float turn_dir[3] = {};
    float v[3] = {};
    int r = turn_step_vec_4240b0(p, q, goal, angles, 0, nullptr, nullptr);
    if (r == 0 && at<int>(p, 0x3c) != 5) {
        turn_toward_point_423eb0(p, q, goal, 0.0f, nullptr, nullptr, &turned, turn_dir);
        if (turned) input_dispatch(at<int>(unit_of_p(p), 0xc8), 0x13, nullptr, turn_dir);
        uint8_t* const u = unit_of_p(p);
        v[0] = goal[0] - at<float>(u, 0x20);
        v[1] = goal[1] - at<float>(u, 0x24);
        v[2] = goal[2] - at<float>(u, 0x28);
        input_dispatch(at<int>(u, 0xc8), 0x1f, v, nullptr);
        r = turn_step_vec_4240b0(p, q, goal, angles, 0, nullptr, nullptr);
    }
    dir_from_angles_422fa0(qi, &at<float>(at<void*>(unit_of_p(p), 0xc4), 0x54), v, reinterpret_cast<float*>(angles));
    if (r != 1 && !field3c_in_10_14(p)) {
        uint8_t* const u = unit_of_p(p);
        v[0] = goal[0] - at<float>(u, 0x20);
        v[1] = goal[1] - at<float>(u, 0x24);
        v[2] = goal[2] - at<float>(u, 0x28);
        input_dispatch(at<int>(u, 0xc8), 0x1f, v, nullptr);
        return 0;
    }
    uint32_t m[16] = {};
    int has_muzzle = 0;
    const float x_axis[3] = {1.0f, 0.0f, 0.0f};
    m[14] = 6;
    float mat[16] = {};  // im Original ungesetzt, wenn keiner der beiden Typen passt
    int scratch = 0;
    float muzzle[3] = {};
    if (id_in_set_41f960(at<int>(unit_of_p(p), 0x1c))) {
        if (spw_find_named_child_then_541430_541a60(qi, game_str(0x5631b4), mat, &scratch)) {
            muzzle[0] = mat[12];
            muzzle[1] = mat[13];
            muzzle[2] = mat[14];
            has_muzzle = 1;
        }
        if (!spw_find_named_child_then_541430_541a60(qi, game_str(0x5631b0), mat, &scratch)) return 1;
        m[14] = 10;
    } else if (id_in_set_41f9b0(at<int>(unit_of_p(p), 0x1c))) {
        if (!spw_find_named_child_then_541430_541a60(qi, game_str(0x560a78), mat, &scratch)) return 1;
    }
    uint8_t* const u = unit_of_p(p);
    m[9] = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(u));
    m[1] = at<uint32_t>(u, 0x14);
    m[10] = 1;
    m[8] = 0;
    m[0] = 0xc5;
    void* const obj = as_ptr(dispatch_113_49ade0(reinterpret_cast<int>(m), 0));
    if (!obj) return 1;
    // Meldungsdaten (80 Byte): Id, Mündung vorhanden, Zielpunkt, Ort der Mündung, deren x-Achse, Wörter 11 bis 16 im
    // Original ungesetzt, Mündungspunkt aus 0x5631b4.
    uint32_t s[20] = {};
    float* const sf = reinterpret_cast<float*>(s);
    sf[5] = mat[12];
    sf[6] = mat[13];
    sf[7] = mat[14];
    vec3_transform(mat, x_axis, sf + 8);
    sf[8] = sf[8] - sf[5];
    sf[2] = goal[0];
    sf[3] = goal[1];
    sf[4] = goal[2];
    sf[9] = sf[9] - sf[6];
    sf[10] = sf[10] - sf[7];
    s[0] = at<uint32_t>(unit_of_p(p), 0x10);
    s[1] = static_cast<uint32_t>(has_muzzle);
    if (has_muzzle) {
        sf[17] = muzzle[0];
        sf[18] = muzzle[1];
        sf[19] = muzzle[2];
    }
    input_dispatch(at<int>(obj, 0xcc), 0x23b, s, nullptr);
    return 1;
}
RE_HOOK(0x424590, turn_to_target_send_23b_424590, "81 ec 14 01 00 00 53 56");

// Zeichnet ein senkrechtes Band (vier Eckpunkte) an pos, quer zur Blickrichtung (Matrixstapel 0x5d0760) mit zufälliger
// Höhe (rand % 50), Texturausschnitt nach Bild state[2] (0 bis 5, zwei Spalten), über die Funktion +0xf0 des Geräts
// (Textur state[0]). Die Bildzeit state[1] läuft mit frame_seconds_avg und schaltet nach 0x55c33c weiter. Ist die
// Querrichtung null, wird wie im Original ohne gesetzte Eckpunkte gezeichnet (hier mit Nullen).
// FUNCTION: STTA 0x427180
void __cdecl anim_quad_draw_427180(void* obj, int, const float* pos, int* state) {
    uint8_t* const dev = at<uint8_t*>(at<void*>(at<void*>(obj, 8), 0x10), 0x50);
    uint8_t* const tbl = at<uint8_t*>(at<void*>(dev, 0x74), 8);
    const float zn[3] = {0.0f, 0.0f, -1.0f};
    const float* const view = static_cast<const float*>(stack_top_53c8f0(reinterpret_cast<void*>(0x5d0760)));
    const float* const world = static_cast<const float*>(stack_top_53c8f0(reinterpret_cast<void*>(0x5cee40)));
    float w[3];
    matrix_transform_vec3_53c7d0(view, zn, w);
    const float p1 = pos[1];
    const float p2 = pos[2] - g_float_one;
    float e[3] = {pos[0] - pos[0], p1 - pos[1], p2 - pos[2]};
    float n[3];
    n[0] = w[2] * e[1] - w[1] * e[2];
    n[1] = w[0] * e[2] - w[2] * e[0];
    n[2] = w[1] * e[0] - w[0] * e[1];
    QuadVertex v[4] = {};
    const double len = vec3_normalize_53ca50(n);
    // FCOMP, TEST AH,0x40: bei 0 oder NaN keine Eckpunkte.
    if (len < static_cast<double>(g_volume_min) || len > static_cast<double>(g_volume_min)) {
        for (int k = 0; k < 2; ++k) {
            v[k].pos[0] = pos[0];
            v[k].pos[1] = pos[1];
            v[k].pos[2] = pos[2];
        }
        const int rnd = crt_rand_54e0bf() % 50;
        const float f = (static_cast<float>(rnd) * g_float_55c370 + x7_const_55c308) * g_float_55c354;
        e[0] = f * e[0];
        e[1] = f * e[1];
        const float fe2 = f * e[2];
        v[2].pos[0] = v[0].pos[0] + e[0];
        v[2].pos[1] = v[0].pos[1] + e[1];
        v[2].pos[2] = v[0].pos[2] + fe2;
        v[3].pos[0] = v[1].pos[0] + e[0];
        v[3].pos[1] = v[1].pos[1] + e[1];
        const float z3 = fe2 + v[1].pos[2];
        n[0] = n[0] * g_float_55c45c;
        n[1] = n[1] * g_float_55c45c;
        n[2] = n[2] * g_float_55c45c;
        for (int i = 0; i < 3; ++i) {
            v[0].pos[i] = v[0].pos[i] + n[i];
            v[1].pos[i] = v[1].pos[i] - n[i];
            v[2].pos[i] = v[2].pos[i] - n[i];
        }
        v[3].pos[0] = v[3].pos[0] + n[0];
        v[3].pos[1] = v[3].pos[1] + n[1];
        v[3].pos[2] = z3 + n[2];
        const uint32_t frame = static_cast<uint32_t>(state[2]);
        const float s0 = static_cast<float>(frame & 1) * g_float_55c458 * g_float_55c454;
        v[1].s = s0;
        v[0].s = s0;
        v[3].s = s0 + g_float_55c450;
        v[2].s = v[3].s;
        const float t0 = static_cast<float>(frame >> 1) * g_float_55c44c * g_float_55c454;
        v[3].t = t0;
        v[0].t = t0;
        v[2].t = t0 + g_float_55c448;
        v[1].t = v[2].t;
        for (QuadVertex& q : v) {
            float t[3];
            vec3_transform(world, q.pos, t);
            q.pos[0] = t[0];
            q.pos[1] = t[1];
            q.pos[2] = t[2];
            q.color = 0xffffffff;
        }
    }
    using DrawFn = int(__cdecl*)(void*, const void*, int, int, int, const float*, int);
    reinterpret_cast<DrawFn>(at<void*>(tbl, 0xf0))(dev, v, 4, 1, state[0], w, -1);
    const float acc = frame_seconds_avg() + at<float>(state, 4);
    at<float>(state, 4) = acc;
    // FCOM, TEST AH,0x41: weiterschalten nur bei echt größer.
    if (acc > g_float_55c33c) {
        ++state[2];
        at<float>(state, 4) = acc - g_float_55c33c;
    }
    if (state[2] == 6) state[2] = 0;
}
RE_HOOK(0x427180, anim_quad_draw_427180, "81 ec c0 00 00 00");

// Grundzustand des Steuerblocks p für die Einheit unit (spw = Objekt der Einheit): Felder zurücksetzen, Symbol
// (0x496d70) außer für Typen aus 0x41fb40 (dort nur 0x85 und 0x8b), Animationen über Meldung 0x13c (Name 0x561884) nach
// p+0x9c, alle gültigen Animationsplätze auf Tempo 1, Ereignisse (0x4212e0), Ausrichtung (0x423eb0 auf den Nullpunkt),
// Meldungen 0x24, 0x22, 0x17, Reichweiten +0x1a4 (250 / 150 / -1) und +0x1a8 (1 für Typ 0x5c bis 0x5f, sonst -1), Liste
// +0x1f0 leer, Zone der Position über 0x488dc0 / 0x4f2b10. Rückgabe 1.
// FUNCTION: STTA 0x4299a0
int __cdecl unit_ai_init_4299a0(void* p, void* unit, void* spw) {
    at<int>(p, 0x28) = 0;
    at<int>(p, 0x2c) = 0;
    at<int>(p, 0x1ac) = 0;
    at<int>(p, 0x8c) = 0;
    at<int>(p, 0x1bc) = 0;
    at<int>(p, 0x20) = -1;
    at<int>(p, 0x24) = -1;
    at<int>(p, 0x64) = 1;
    at<int>(p, 0x88) = 0;
    at<void*>(p, 0) = unit;
    at<int>(p, 0x48) = 0;
    at<int>(p, 0x4c) = 1;
    at<int>(p, 0x38) = 1;
    at<int>(p, 0x3c) = 1;
    at<int>(p, 0x50) = 0;
    at<int>(p, 4) = 0;
    at<int>(p, 8) = 0;
    at<int>(p, 0xec) = 0;
    at<int>(p, 0xf0) = 0;
    at<int>(p, 0xf4) = 0;
    at<uint32_t>(p, 0x84) = 0xbf800000;
    at<int>(p, 0xe0) = 0;
    at<int>(p, 0xe4) = 0;
    at<int>(p, 0xe8) = 0;
    at<int>(p, 0x7c) = 0;
    at<uint32_t>(p, 0x78) = 0xbf800000;
    at<int>(p, 0xc8) = 0;
    at<int>(p, 0xcc) = 0;
    if (!id_in_set_41fb40(at<int>(unit_of_p(p), 0x1c))) {
        icon_add_496d70(at<const char*>(unit_of_p(p), 0x10), at<uint32_t>(unit_of_p(p), 0x14));
    } else {
        const int id = at<int>(unit_of_p(p), 0x1c);
        if (id == 0x85 || id == 0x8b)
            icon_add_496d70(at<const char*>(unit_of_p(p), 0x10), at<uint32_t>(unit_of_p(p), 0x14));
    }
    at<int>(p, 0xd0) = 0;
    at<int>(p, 0xd4) = 0;
    at<int>(p, 0xd8) = -1;
    at<int>(p, 0xdc) = -1;
    at<int>(p, 0x30) = 0;
    at<int>(p, 0xc) = -1;
    at<int>(p, 0x10) = -1;
    int msg[4] = {at<int>(unit_of_p(p), 0x1c), 0xd2, reinterpret_cast<int>(spw), 0x561884};
    dispatch_13c_field10_49b8f0(reinterpret_cast<int>(msg), &at<int>(p, 0x9c));
    at<int>(p, 0x1f8) = 0;
    id_names_lookup_420050(p, at<uint32_t>(unit_of_p(p), 0x1c), reinterpret_cast<int>(spw));
    bone_list_lookup_420160(p, at<uint32_t>(unit_of_p(p), 0x1c), reinterpret_cast<int>(spw));
    at<int>(p, 0xa0) = 0;
    at<int>(p, 0xa4) = table_entry_at_423040(p, 0);
    at<int>(p, 0xa8) = table_entry_at_423040(p, 0);
    at<int>(unit_of_p(p), 0x3c) = 0x88;
    at<int>(p, 0xc4) = 0;
    at<int>(p, 0xc0) = 0;
    at<uint32_t>(p, 0x80) = 0x3f800000;
    for (uint32_t off = 0; off < 0x348; off += 4) {
        const int slot = at<int>(at<void*>(p, 0x9c), static_cast<int>(off));
        if (slot >= 0) spw_set_slot_speed(spw, static_cast<uint32_t>(slot), 1.0f);
    }
    events_insert_all_4212e0(p, spw);
    at<uint32_t>(p, 0xb8) = 0x3f860a92;
    at<uint32_t>(p, 0xbc) = 0x3f860a92;
    const float zero[3] = {0.0f, 0.0f, 0.0f};
    turn_toward_point_423eb0(p, spw, zero, 0.0f, nullptr, nullptr, nullptr, nullptr);
    at<int>(spw, 0x114) = 0;
    at<int>(spw, 0x118) = 0;
    at<int>(spw, 0x11c) = 0;
    at<uint32_t>(p, 0x68) = 0x3f800000;
    at<int>(p, 0x20c) = 0;
    at<int>(p, 0x21c) = 0;
    at<int>(p, 0x220) = 0;
    at<int>(p, 0x224) = 0;
    at<int>(p, 0x1dc) = 0;
    at<int>(p, 0x1e0) = 0;
    at<int>(p, 0x1e4) = 0;
    at<int>(p, 0x1e8) = 0;
    at<uint32_t>(p, 0x1b4) = 0x3f800000;
    at<uint32_t>(p, 0x1b8) = 0x3f800000;
    input_dispatch(at<int>(unit_of_p(p), 0xc8), 0x24, as_ptr(1), nullptr);
    input_dispatch(at<int>(unit_of_p(p), 0xc8), 0x22, as_ptr(5), nullptr);
    input_dispatch(at<int>(unit_of_p(p), 0xc8), 0x17, nullptr, nullptr);
    if (id_in_set_41f960(at<int>(unit_of_p(p), 0x1c)))
        at<uint32_t>(p, 0x1a4) = 0x437a0000;
    else if (id_in_set_41f9b0(at<int>(unit_of_p(p), 0x1c)))
        at<uint32_t>(p, 0x1a4) = 0x43160000;
    else
        at<uint32_t>(p, 0x1a4) = 0xbf800000;
    const uint32_t t = at<uint32_t>(unit_of_p(p), 0x1c);
    at<uint32_t>(p, 0x1a8) = (t < 0x5c || t > 0x5f) ? 0xbf800000 : 0x3f800000;
    at<int>(p, 0x1ec) = -1;
    std::memset(&at<uint8_t>(p, 0x22c), 0, 0x20);
    list_init(&at<uint8_t>(p, 0x1f0));
    at<int>(p, 0x24c) = 0;
    object_sample_rgb_4970c0(spw);
    void* const zone = find_entry_containing_point_488dc0(g_node_5d20fc, unit_of_p(p) + 0x20);
    if (zone) rzone_table_update_4f2b10(zone, unit_of_p(p), 1);
    return 1;
}
RE_HOOK(0x4299a0, unit_ai_init_4299a0, "83 ec 10 8b 4c 24 18 b8 01 00 00 00");

// ---- Welle 17, Paket 0
namespace {
auto* const sample_stop_4f4c70 = re::orig<int __cdecl(int)>(0x4f4c70);
auto* const node_release_492030 = re::orig<void __cdecl(void*)>(0x492030);
auto* const pow_slot_set_first_free_4587e0 = re::orig<int __cdecl(int, const void*, unsigned)>(0x4587e0);
auto* const unit_replace_ids_4f1ee0 = re::orig<void __cdecl(int, int)>(0x4f1ee0);
auto* const slot_by_field40_164_4b03a0 = re::orig<int __cdecl(void*, int)>(0x4b03a0);
auto* const add_slot_block_4b1470 = re::orig<int __cdecl(void*, float*)>(0x4b1470);
auto* const send_71e_42c740 = re::orig<int __cdecl()>(0x42c740);
auto* const send_71f_42c720 = re::orig<int __cdecl()>(0x42c720);
auto* const sound_say_for_unit_4f53c0 = re::orig<int __cdecl(void*, int)>(0x4f53c0);
auto* const global_5b7f28_addr = re::orig<void* __cdecl()>(0x4f00d0);
auto* const dispatch_736_4ae0c0 = re::orig<int __cdecl()>(0x4ae0c0);
auto* const sound_set_entry_value_4f5410 = re::orig<int __cdecl(int, int)>(0x4f5410);
const float& g_float_55c368 = re::global<const float>(0x55c368);
const float& g_float_55c3c0 = re::global<const float>(0x55c3c0);
const float& g_float_55c418 = re::global<const float>(0x55c418);
const float& g_float_55c474 = re::global<const float>(0x55c474);
const float& g_float_55c478 = re::global<const float>(0x55c478);
const float& g_float_55c47c = re::global<const float>(0x55c47c);
const float& g_float_55c4bc = re::global<const float>(0x55c4bc);
const float& g_float_55c4c0 = re::global<const float>(0x55c4c0);
const float& g_float_55c4c4 = re::global<const float>(0x55c4c4);
}  // namespace

// Einmalig (Bit 0x8000 in +0x2c): Laut +0xd8 und Knoten +0x1ac lösen, Objekt p[0xd] an der Position von *p (Höhe über
// 0x544540) anlegen und in die Liste *p+0x30 hängen (zwei Ereignisse 10/25 mit Rückruf 0x4206d0), Slot-Block (Typ 0xc,
// z + g_float_55c354) in p[0x6c] eintragen und das Ziel aus 0x42a670 mit Ids, Blöcken 0x233/0x235/0x240 und (a2 == 0)
// 0x219 versorgen. Rückgabe 1, 0 bei Abbruch. Der Puffer f bildet den Stapelrahmen des Originals nach (Index =
// Offset/4); Wörter, die das Original nicht setzt, sind hier 0.
// FUNCTION: STTA 0x4201d0
int __cdecl obj_spawn_once_8000_4201d0(int* p, int a2) {
    if (p[0xb] & 0x8000) return 0;
    if (p[0x36] != -1) {
        sample_stop_4f4c70(p[0x36]);
        p[0x36] = -1;
    }
    if (p[0x6b]) {
        node_release_492030(as_ptr(p[0x6b]));
        p[0x6b] = 0;
    }
    auto self = [p]() { return static_cast<uint8_t*>(as_ptr(p[0])); };
    send_122_49ab00();
    if (void* const n = list_first(self() + 0x30)) {
        if (const int c = at<int>(n, 8)) at<uint32_t>(as_ptr(c), 0xc) |= 0x40;
    }
    int f[41] = {};
    int* const A = f + 7;  // +0x1c
    A[0] = at<int>(self(), 0x20);
    A[1] = at<int>(self(), 0x24);
    A[2] = at<int>(self(), 0x28);
    grid_tri_height_544540(global_5b7f14_get(), reinterpret_cast<float*>(A));
    A[3] = 0;
    A[4] = 0;
    A[5] = 0x3f800000;
    A[6] = 0;
    A[7] = 0x3f800000;
    const int kind = p[0xd];
    const int obj = dynamic_object_create_5400b0(global_5b7f14_get(), kind, 0, 0, reinterpret_cast<int>(A), 0);
    if (!obj) return 0;
    void* const node = list_take_first_14_497330(send_122_49ab00());
    if (!node) {
        spw_object_free_53f970(as_ptr(obj));
        return 0;
    }
    at<int>(node, 8) = obj;
    list_push_back(self() + 0x30, node);
    f[0] = reinterpret_cast<int>(p);
    f[1] = 10;
    at<uint32_t>(as_ptr(obj), 0xc) &= ~0x40u;
    event_insert_scaled_542160(as_ptr(obj), 10.0f, 0, 0, 0x4206d0, f);
    f[1] = 25;
    event_insert_scaled_542160(as_ptr(obj), 25.0f, 0, 0, 0x4206d0, f);
    spw_field_flags_or_540350(as_ptr(obj), 0, 8);
    int* const S = f + 15;  // +0x3c, 0x4c Byte
    S[7] = 0xc;
    S[11] = 25;
    S[9] = 0x40a00000;  // 5.0f
    S[10] = 0;
    S[8] = 0x3f19999a;  // 0.6f
    S[16] = at<int>(self(), 0x20);
    S[17] = at<int>(self(), 0x24);
    S[18] = at<int>(self(), 0x28);
    at<float>(&S[18], 0) = at<float>(&S[18], 0) + g_float_55c354;
    pow_slot_set_first_free_4587e0(p[0x6c], S, 3);
    flag7c_bit8_update_49eb90(at<void*>(self(), 0xc4), 0);
    flag7c_bit10_update_49ebc0(at<void*>(self(), 0xc4), 0);
    uint8_t* const u = static_cast<uint8_t*>(as_ptr(send_7a_7b_42a670(at<int>(self(), 0x18) & 2)));
    if (u) {
        unit_replace_ids_4f1ee0(at<int>(self(), 0x10), at<int>(u, 0x10));
        input_dispatch(at<int>(u, 0xcc), 0x24b, self() + 0x20, at<uint8_t*>(self(), 0xc4) + 0x54);
        int* const C = f + 34;  // +0x88, 7 Wörter
        const int id = at<int>(u, 0x10);
        const int s = slot_by_field40_164_4b03a0(as_ptr(global_5b7e90_field_94_4f0290()), id);
        if (s) {
            add_slot_block_4b1470(as_ptr(s), reinterpret_cast<float*>(C));
        } else {
            const int* src =
                static_cast<const int*>(as_ptr(input_dispatch(at<int>(self(), 0xcc), 0x234, nullptr, nullptr)));
            for (int i = 0; i < 7; ++i) C[i] = src[i];
            C[6] = 0;
        }
        input_dispatch(at<int>(u, 0xcc), 0x233, C, nullptr);
        input_dispatch(at<int>(u, 0xcc), 0x235, self() + 0x158, as_ptr(1));
        f[1] = -1;
        f[0] = -1;
        uint32_t cnt = 0;
        int* d = f;
        for (void* n = list_first(self() + 0xe8); n; n = list_next(self() + 0xe8, n)) {
            const int t = at<int>(n, 0x1c);
            if ((t == 0xc3 || t == 0xc4) && cnt < 2) {
                *d++ = t;
                ++cnt;
            }
        }
        for (int k = 0; k < 2; ++k)
            if (f[k] >= 0) input_dispatch(at<int>(u, 0xcc), 0x240, as_ptr(f[k]), nullptr);
        const int owner = global_5b7e90_field_94_4f0290();
        const int s2 = slot_by_field40_from_24_4b03e0(owner, at<int>(u, 0x10));
        if (s2) {
            if (f[0] != -1) at<int>(as_ptr(s2), 0x90) = f[0];
            if (f[1] != -1) at<int>(as_ptr(s2), 0x94) = f[1];
        }
        if (a2 == 0) {
            f[0] = 0;
            f[1] = 0x3f800000;
            f[2] = 0;
            f[4] = 0;
            f[5] = 0;
            f[6] = 0;
            at<int>(u, 0x84) = 0;
            at<int>(u, 0x80) = 0;
            int* const E = f + 15;                // +0x3c
            E[0] = static_cast<int>(0xc47a0000);  // -1000.0f
            E[1] = static_cast<int>(0xc47a0000);
            E[2] = 0;
            E[3] = 0;
            E[4] = 0x41a00000;  // 20.0f
            E[5] = 0;
            E[6] = 0;
            E[7] = 0;
            E[8] = 0;
            E[9] = 0;
            E[10] = 0x3f800000;
            E[11] = 0;
            E[12] = -1;
            E[13] = 0;
            input_dispatch(at<int>(u, 0xcc), 0x219, as_ptr(1), E);
            if (at<int>(u, 0xc4)) {
                flag7c_bit8_update_49eb90(at<void*>(u, 0xc4), 0);
                flag7c_bit10_update_49ebc0(at<void*>(u, 0xc4), 0);
            }
        }
    }
    p[0xb] |= 0x8000;
    return 1;
}
RE_HOOK(0x4201d0, obj_spawn_once_8000_4201d0, "81 ec a4 00 00 00 53");

// Unter den Einträgen (*p)+0xf0 (Anzahl +0xf4), deren Maske +0x14 die Maske +0x18 der Antwort auf 0x123 trifft, den
// nächsten in Reichweite ((*p)+0x88 * Antwort 0x250, Abstand über g_float_one) wählen, den das Ziel (Antwort 0x11a auf
// a2+0xc) über 0x1c1d annimmt. Mit Treffer: Winkel zum Ziel (fpatan über 0x53c590) gegen die Blickrichtung (*p)+0xc4
// +0x54/+0x58, Drehrichtung p[0x1d] (1/2) und Schritt per 0x1c1a/0x1c1c; danach Blöcke 0x1c16..0x1c18 an (*p)+0xc8
// (0x13, 0x1f, 0x1b) und Antwort 0x216 +0x114. L bildet die Stapelwerte ESP+0x10 bis +0x57 nach. Rückgabe 0.
// FUNCTION: STTA 0x42ad40
int __cdecl unit_aim_nearest_42ad40(int* p, uint8_t* a2) {
    uint8_t* const m = static_cast<uint8_t*>(send_11a_49ad60(at<int>(a2, 0xc)));
    if (!m) return 0;
    auto self = [p]() { return static_cast<uint8_t*>(as_ptr(p[0])); };
    float L[18] = {};
    at<uint32_t>(&L[1], 0) = 0x5bb1a2bc;  // bester Abstand im Quadrat, Startwert
    const int key = at<int>(self(), 0x14);
    uint8_t* const q = static_cast<uint8_t*>(as_ptr(input_dispatch(global_5b7ec4_get(), 0x123, as_ptr(key), nullptr)));
    uint8_t* best = nullptr;
    for (uint32_t i = 0; i < at<uint32_t>(self(), 0xf4); ++i) {
        uint8_t* const e0 = at<uint8_t**>(self(), 0xf0)[i];
        if ((at<uint32_t>(q, 0x18) & at<uint32_t>(e0, 0x14)) == 0) continue;
        if (is_33_36_or_39_3b_4a5730(at<int>(e0, 0x1c))) continue;
        if (input_dispatch(at<int>(at<uint8_t**>(self(), 0xf0)[i], 0xcc), 0x21c, nullptr, nullptr)) continue;
        uint8_t* const s = self();
        L[3] = at<float>(at<uint8_t**>(s, 0xf0)[i], 0x20) - at<float>(s, 0x20);
        L[4] = at<float>(at<uint8_t**>(s, 0xf0)[i], 0x24) - at<float>(s, 0x24);
        L[5] = at<float>(at<uint8_t**>(s, 0xf0)[i], 0x28) - at<float>(s, 0x28);
        at<int>(&L[2], 0) = at<int>(s, 0x88);
        const float d2 = (L[5] * L[5] + L[4] * L[4]) + L[3] * L[3];
        const float* r = static_cast<const float*>(
            as_ptr(input_dispatch(at<int>(at<uint8_t**>(s, 0xf0)[i], 0xcc), 0x250, nullptr, nullptr)));
        const float lim = L[2] * r[0];
        if (d2 >= lim * lim) continue;  // weiter bei kleiner oder NaN
        if (!(d2 > g_float_one)) continue;
        if (d2 >= L[1]) continue;
        if (input_dispatch(at<int>(m, 0xcc), 0x1c1d, &L[3], nullptr)) {
            L[1] = d2;
            best = at<uint8_t**>(self(), 0xf0)[i];
        }
    }
    uint8_t* const r216 = static_cast<uint8_t*>(as_ptr(input_dispatch(at<int>(self(), 0xcc), 0x216, nullptr, nullptr)));
    p[0x1d] = 0;
    auto report = [&]() -> float {
        const int* v1 = static_cast<const int*>(as_ptr(input_dispatch(at<int>(m, 0xcc), 0x1c16, nullptr, nullptr)));
        at<int>(&L[12], 0) = v1[0];
        at<int>(&L[13], 0) = v1[1];
        at<int>(&L[14], 0) = v1[2];
        const int* v2 = static_cast<const int*>(as_ptr(input_dispatch(at<int>(m, 0xcc), 0x1c17, nullptr, nullptr)));
        at<int>(&L[6], 0) = v2[0];
        at<int>(&L[7], 0) = v2[1];
        at<int>(&L[8], 0) = v2[2];
        const float* v3 = static_cast<const float*>(as_ptr(input_dispatch(at<int>(m, 0xcc), 0x1c18, nullptr, nullptr)));
        const float t = g_float_55c47c - v3[0];
        input_dispatch(at<int>(self(), 0xc8), 0x13, &L[12], &L[6]);
        input_dispatch(at<int>(self(), 0xc8), 0x1f, &L[6], nullptr);
        input_dispatch(at<int>(self(), 0xc8), 0x1b, nullptr, nullptr);
        return t;
    };
    if (!best) {
        const float t = report();
        if (r216) at<float>(r216, 0x114) = t;
        return 0;
    }
    p[0x20] = 0;
    input_dispatch(at<int>(best, 0xcc), 0x24d, &L[15], nullptr);
    {
        uint8_t* const s = self();
        L[9] = L[15] - at<float>(s, 0x20);
        L[10] = L[16] - at<float>(s, 0x24);
        L[11] = L[17] - at<float>(s, 0x28);
    }
    vec3_normalize_53ca50(&L[9]);
    uint8_t* const o = at<uint8_t*>(self(), 0xc4);
    const float y = -(L[9] * at<float>(o, 0x58) - L[10] * at<float>(o, 0x54));
    const float x = L[9] * at<float>(o, 0x54) + L[10] * at<float>(o, 0x58);
    const float ang = static_cast<float>(fpu_atan2(y, x));
    if (ang > g_float_55c478 && !(ang >= g_float_55c368)) {
        L[0] = 0.0f;
        input_dispatch(at<int>(m, 0xcc), 0x1c1a, as_ptr(at<int>(best, 0x10)), &L[15]);
    } else {
        const float dt = frame_seconds_avg();
        const float ndt = -dt;
        if (!(ang >= ndt)) {
            p[0x1d] = 1;
            L[0] = ndt;
        } else if (ang > dt) {
            L[0] = dt;
            p[0x1d] = 2;
        } else {
            const float k = dt * g_float_55c474;
            if (-k > ang)
                p[0x1d] = 1;
            else if (ang > k)
                p[0x1d] = 2;
            L[0] = ang;
        }
    }
    if (input_dispatch(at<int>(m, 0xcc), 0x1c1c, &L[0], &L[15])) p[0x1d] = 0;
    const float t = report();
    if (r216) at<float>(r216, 0x114) = t;
    if (p[0x1d]) p[0x1c] = 0;
    return 0;
}
RE_HOOK(0x42ad40, unit_aim_nearest_42ad40, "8b 44 24 08 83 ec 48 8b 48 0c");

// Ereignis p[0xc] (ein Bit) in eine Sprachausgabe für *p übersetzen (0x4f53c0, Handle nach p[0x37]), nur wenn noch
// keine läuft (p[0x37] == -1). Viele Fälle würfeln zwischen zwei Nachbar-Ids (rand % 2) oder hängen an Rang (0x42c6c0
// <= 3), Auswahl (0x42c740/0x42c720/0x42ce70) oder Zufall. Danach p[0xc] = 0 und Laut an (*p)+0xcc binden.
// Sprungtabellen 0x42c624/0x42c640, 0x42c680 und 0x42c690 aus der Exe gelesen. Rückgabe: Ergebnis von 0x4f5410, sonst
// -1; beim frühen Ausstieg ist EAX im Original unbestimmt (hier p[0x37]).
// FUNCTION: STTA 0x42c190
int __cdecl unit_voice_event_42c190(int* p) {
    if (p[0x37] != -1) return p[0x37];
    auto self = [p]() { return static_cast<uint8_t*>(as_ptr(p[0])); };
    auto say = [p](int v) { p[0x37] = sound_say_for_unit_4f53c0(as_ptr(p[0]), v); };
    const int rank = slot_field54_42c6c0(at<int>(self(), 0x10));
    const int r = crt_rand_54e0bf() % 2;
    switch (static_cast<uint32_t>(p[0xc])) {
        case 1:
            if (send_71e_42c740()) {
                if (input_dispatch_71d_equals_42c6f0(at<int>(self(), 0x10))) say(r + 4);
            } else if (entry_pick_42ce70() == at<int>(self(), 0x10)) {
                say(send_71f_42c720() ? r + 2 : r);
            }
            break;
        case 4:
            if (entry_pick_42ce70() == at<int>(self(), 0x10)) say(r + 0xc);
            break;
        case 8:
            say(r + 0xe);
            break;
        case 0x10:
            crt_rand_54e0bf();
            switch (crt_rand_54e0bf() % 3) {  // Tabellenfall 3 (r + 0x10) ist unerreichbar
                case 0:
                    say(0x2d);
                    break;
                case 1:
                    say(0x2e);
                    break;
                case 2:
                    say(0x2f);
                    break;
                default:
                    break;
            }
            break;
        case 0x20:
            say(r + 0x12);
            break;
        case 0x40:
            if (crt_rand_54e0bf() % 100 < 10 && rank <= 3) say(r + 0x14);
            break;
        case 0x80:
            if (rank <= 3) say(r + 0x16);
            break;
        case 0x100:
            say(r + 0x18);
            break;
        case 0x200:
            say(0x1a);
            break;
        case 0x400:
            say(0x1b + (id_class_41fae0(at<int>(self(), 0x1c)) != 1 ? 1 : 0));
            break;
        case 0x1000:
            if (rank <= 3) {
                const int t = at<int>(global_5b7f28_addr(), 0x68);
                say(t >= 5 && t <= 6 ? 0x1d : r + 0x1f);
            }
            break;
        case 0x4000:
            say(0x21);
            break;
        case 0x8000: {
            const int k = crt_rand_54e0bf() % 10;
            if (static_cast<uint32_t>(k) <= 9) say(0x30 + k);
            break;
        }
        case 0x10000:
            say(0x22);
            break;
        case 0x40000:
            if (send_71e_42c740()) {
                if (input_dispatch_71d_equals_42c6f0(at<int>(self(), 0x10))) say(0x25);
            } else if (entry_pick_42ce70() == at<int>(self(), 0x10)) {
                say(send_71f_42c720() ? 0x24 : 0x23);
            }
            break;
        case 0x80000:
            if (dispatch_736_4ae0c0() > 1 && entry_pick_42ce70() != at<int>(self(), 0x10)) break;
            switch (p[0x19] & 3) {
                case 2:
                    say(0x27);
                    break;
                case 3:
                    say(0x28);
                    break;
                default:
                    break;
            }
            break;
        case 0x100000:
            say(0x29);
            break;
        case 0x400000:
            say(0x2a);
            break;
        case 0x800000:
            say(0x2b);
            break;
        case 0x1000000:
            say(0x2c);
            break;
        case 0x4000000:
            switch (crt_rand_54e0bf() % 3) {
                case 0:
                    say(0x2d);
                    break;
                case 1:
                    say(0x2e);
                    break;
                case 2:
                    say(0x2f);
                    break;
                default:
                    break;
            }
            break;
        case 0x8000000:
            if (send_71e_42c740()) {
                if (input_dispatch_71d_equals_42c6f0(at<int>(self(), 0x10))) say(r + 10);
            } else if (entry_pick_42ce70() == at<int>(self(), 0x10)) {
                say(send_71f_42c720() ? r + 8 : r + 6);
            }
            break;
        case 0x10000000:
            if (scan_list_d0_42b7c0(p)) say(0x1b);
            break;
        case 0x20000000: {
            const uint32_t t = at<uint32_t>(self(), 0x1c);
            if (t >= 0x62 && t <= 0x65 && !entry_id_in_list_42e1d0(self())) say(0x1b);
            break;
        }
        default:
            break;
    }
    const int h = p[0x37];
    p[0xc] = 0;
    if (h == -1) return h;
    return sound_set_entry_value_4f5410(p[0x37], at<int>(self(), 0xcc));
}
RE_HOOK(0x42c190, unit_voice_event_42c190, "56 8b 74 24 08 83 be dc 00 00 00 ff");

// Bodenkontakt per Strahltests (0x54a280 Hüllen, 0x549420 Kugelbaum) ab der Position p+0x20: senkrecht nach unten
// (Länge p+0xb4), entlang der Bewegung p+0x74 (Länge Geschwindigkeit p+0x1c * Faktoren, bei Bit 0x200 nach p+0x48
// gewichtet) und zwei schräge Strahlen aus p+0x80..+0x88. Die Anteile ergeben Neigungen, die p+0x40 (mit 0x430360) und
// p+0x44 ändern und Bit 2 setzen. Bei Bit 0x400 nichts. F bildet den Stapelrahmen nach (Index = Offset/4).
// FUNCTION: STTA 0x42f3a0
void __cdecl move_probe_rays_42f3a0(uint32_t* p) {
    global_5b7f14_get();  // Ergebnis verworfen, wie im Original
    float F[18] = {};
    if (p[0] & 0x400) return;
    const float R = at<float>(p, 0xb4);
    float* const D2 = &F[0];
    float* const DIR = &F[6];
    float* const ORG = &F[9];
    float* const HIT = &F[12];
    at<uint32_t>(&ORG[0], 0) = p[8];
    at<uint32_t>(&ORG[1], 0) = p[9];
    at<uint32_t>(&ORG[2], 0) = p[10];
    F[2] = at<float>(p, 0x1c) * g_float_55c4c8 * g_float_55c4c4;  // Geschwindigkeit
    *D2 = R * R;
    DIR[0] = 0.0f;
    DIR[1] = 0.0f;
    at<uint32_t>(&DIR[2], 0) = 0xbf800000;  // -1.0f
    int hit_a = ray_vs_bounds_54a280(global_5b7f14_get(), ORG, DIR, R, HIT, D2);
    int hit_b = ray_sphere_tree_trace_549420(global_5b7f14_get(), ORG, DIR, R, HIT, D2);
    if ((!(at<float>(p, 0x48) >= g_float_55c320) && hit_a) || hit_b)
        F[3] = ((R - (at<float>(p, 0x28) - HIT[2])) / R) * const_55c34c;
    float S = F[2];
    if (p[0] & 0x200) {
        float w;
        if (!(at<float>(p, 0x48) >= g_volume_min))
            w = -at<float>(p, 0x48) * g_float_55c4c0 + x7_const_55c308;
        else
            w = (g_float_55c3c0 - at<float>(p, 0x48)) * g_float_55c4c0;
        S = w * F[2];
    }
    const float* const V = &at<float>(p, 0x74);
    at<uint32_t>(&DIR[0], 0) = at<uint32_t>(p, 0x74);
    at<uint32_t>(&DIR[1], 0) = at<uint32_t>(p, 0x78);
    at<uint32_t>(&DIR[2], 0) = at<uint32_t>(p, 0x7c);
    *D2 = S * S;
    hit_a = ray_vs_bounds_54a280(global_5b7f14_get(), ORG, DIR, S, HIT, D2);
    hit_b = ray_sphere_tree_trace_549420(global_5b7f14_get(), ORG, DIR, S, HIT, D2);
    if (hit_a || hit_b) F[3] = (S - static_cast<float>(sqrt_guarded_53c9f0(*D2))) / S + F[3];
    {
        const float a = at<float>(p, 0x80) * g_float_55c4bc;
        DIR[1] = at<float>(p, 0x84) * g_float_55c4bc;
        DIR[2] = at<float>(p, 0x88) * g_float_55c4bc - at<float>(p, 0xb4);
        F[1] = F[2] * g_float_55c418;
        const float kv0 = F[1] * V[0];
        F[16] = F[1] * at<float>(p, 0x78);
        F[17] = F[1] * at<float>(p, 0x7c);
        DIR[0] = kv0 + a;
        DIR[1] = F[16] + DIR[1];
        DIR[2] = F[17] + DIR[2];
    }
    const float len = static_cast<float>(sqrt_guarded_53c9f0((DIR[2] * DIR[2] + DIR[1] * DIR[1]) + DIR[0] * DIR[0]));
    const float inv = g_float_one / len;
    F[2] = inv;
    DIR[0] = inv * DIR[0];
    DIR[1] = inv * DIR[1];
    DIR[2] = inv * DIR[2];
    F[5] = len * len;
    *D2 = F[5];
    hit_a = ray_vs_bounds_54a280(global_5b7f14_get(), ORG, DIR, len, HIT, D2);
    hit_b = ray_sphere_tree_trace_549420(global_5b7f14_get(), ORG, DIR, len, HIT, D2);
    if (hit_a || hit_b) F[4] = -((len - static_cast<float>(sqrt_guarded_53c9f0(*D2))) / len);
    {
        const float a = at<float>(p, 0x80) * g_float_55c4b0;
        DIR[1] = at<float>(p, 0x84) * g_float_55c4b0;
        *D2 = F[5];
        DIR[2] = at<float>(p, 0x88) * g_float_55c4b0 - at<float>(p, 0xb4);
        const float kv0 = F[1] * V[0];
        F[16] = F[1] * at<float>(p, 0x78);
        F[17] = F[1] * at<float>(p, 0x7c);
        const float x0 = a + kv0;
        DIR[1] = F[16] + DIR[1];
        DIR[2] = F[17] + DIR[2];
        DIR[0] = F[2] * x0;
        DIR[1] = F[2] * DIR[1];
        DIR[2] = F[2] * DIR[2];
    }
    hit_a = ray_vs_bounds_54a280(global_5b7f14_get(), ORG, DIR, len, HIT, D2);
    hit_b = ray_sphere_tree_trace_549420(global_5b7f14_get(), ORG, DIR, len, HIT, D2);
    if (hit_a || hit_b) F[4] = (len - static_cast<float>(sqrt_guarded_53c9f0(*D2))) / len + F[4];
    // FCOMP/TEST AH,0x40: nur bei geordnet ungleich (NaN zählt als gleich)
    if (F[3] < g_volume_min || F[3] > g_volume_min) {
        at<float>(p, 0x40) = F[3] * g_float_55c3c0;
        p[0] |= 2;
        at<float>(p, 0x40) = delta_wrap_430360(at<float>(p, 0x48), at<float>(p, 0x50)) + at<float>(p, 0x40);
    }
    if (F[4] < g_volume_min || F[4] > g_volume_min) {
        const float v = F[4] * g_float_55c3c0 + at<float>(p, 0x44);
        p[0] |= 2;
        at<float>(p, 0x44) = v;
    }
}
RE_HOOK(0x42f3a0, move_probe_rays_42f3a0, "83 ec 48 56 e8 d7 0c 0c 00");

// ---- Welle 20, Paket 0: große Funktionen als naked asm 1:1 ----
namespace {
auto* const id_in_set_41f900 = re::orig<int __cdecl(int id)>(0x41f900);
auto* const id_in_set_41faa0 = re::orig<int __cdecl(int id)>(0x41faa0);
auto* const sound_play_slot_plain_4f4870 = re::orig<int __cdecl(int, const void*)>(0x4f4870);
auto* const sound_set_entry_vec3_4f55d0 = re::orig<int* __cdecl(int, const void*)>(0x4f55d0);
auto* const part_kind_4a6540 = re::orig<int __cdecl(void* p)>(0x4a6540);
auto* const effect_spawn_40a050 = re::orig<void* __cdecl(void* p)>(0x40a050);
auto* const effect_timer_spawn_409dd0 = re::orig<void __cdecl(void* p)>(0x409dd0);
auto* const global_5b7f1c_get = re::orig<int __cdecl()>(0x4f00b0);
auto* const node_acquire_491fa0 =
    re::orig<void* __cdecl(int list, int a2, int* counter, int a4, uint32_t flags)>(0x491fa0);
auto* const dispatch_by_mode64_429e90 = re::orig<int __cdecl(int*, const float*)>(0x429e90);
auto* const global_5b7ec8_get = re::orig<int __cdecl()>(0x4edae0);
auto* const global_5b7f08_thunk_4a71c0 = re::orig<int __cdecl()>(0x4a71c0);
auto* const global_5b7e88_get = re::orig<void* __cdecl()>(0x4effd0);
auto* const engine_noop = re::orig<void __cdecl()>(0x53f5c0);
}  // namespace

// Einheitenton nach Zustand: frame_seconds_avg holen, dann nach mode (zweites Argument). 1/2: id_in_set_41f900 auf
// (*obj)+0x1c, danach crt_rand (bei 2 nur, wenn die Kennung nicht im Satz liegt). 0: nach obj+0x3c (3 bis 12,
// Sprungtabelle 0x422d68) Ton über sound_play_slot_plain_4f4870 bzw. sound_set_entry_vec3_4f55d0 an (*obj)+0x20; in den
// Zweigen mit Zeitzähler obj+0xd0 (+= Frame-Zeit, Schwelle 0x55c424/0x55c308/0x55c30c) Wechsel von obj+0xd4 und Ton je
// part_kind_4a6540 und Klasse (id_in_set_41f960/41f9b0/41faa0), teils mit effect_spawn_40a050. Rückgabe: EAX wie im
// Original (letzter Aufruf). Ablauf als naked asm 1:1 (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen;
// abweichend nur DS-Präfix, call über Zeiger und Sprungtabellen als cmp/je-Kette).
// FUNCTION: STTA 0x421ec0
__declspec(naked) int __cdecl unit_state_sound_421ec0(void* /*obj*/, int /*mode*/) {
    __asm {
        push ecx
        push esi
        push edi
        call dword ptr [frame_seconds_avg]
        mov eax, dword ptr [esp + 0x14]
        xor edi, edi
        fstp dword ptr [esp + 0x8]
        sub eax, edi
        jz L_421f1f
        dec eax
        jz L_421f04
        dec eax
        jnz L_422d61
        mov eax, dword ptr [esp + 0x10]
        mov ecx, dword ptr [eax]
        mov edx, dword ptr [ecx + 0x1c]
        push edx
        call dword ptr [id_in_set_41f900]
        add esp, 0x4
        cmp eax, 0x1
        jz L_422d61
        call dword ptr [crt_rand_54e0bf]
        pop edi
        pop esi
        pop ecx
        ret
    L_421f04:
        mov eax, dword ptr [esp + 0x10]
        mov ecx, dword ptr [eax]
        mov edx, dword ptr [ecx + 0x1c]
        push edx
        call dword ptr [id_in_set_41f900]
        add esp, 0x4
        call dword ptr [crt_rand_54e0bf]
        pop edi
        pop esi
        pop ecx
        ret
    L_421f1f:
        mov esi, dword ptr [esp + 0x10]
        mov eax, dword ptr [esi + 0x3c]
        add eax, -0x3
        cmp eax, 0x9
        ja L_422d61
        cmp eax, 0
        je L_422670
        cmp eax, 1
        je L_422670
        cmp eax, 2
        je L_421f9f
        cmp eax, 3
        je L_422d61
        cmp eax, 4
        je L_422d61
        cmp eax, 5
        je L_421f39
        cmp eax, 6
        je L_422d61
        cmp eax, 7
        je L_421f50
        cmp eax, 8
        je L_421f67
        cmp eax, 9
        je L_421f88
        int 3  // Sprungtabelle 0x422d68 (10 Einträge), eax vorher geprüft
    L_421f39:
        mov eax, dword ptr [esi]
        mov ecx, dword ptr [eax + 0x1c]
        push ecx
        call dword ptr [id_in_set_41f900]
        add esp, 0x4
        call dword ptr [crt_rand_54e0bf]
        pop edi
        pop esi
        pop ecx
        ret
    L_421f50:
        mov edx, dword ptr [esi]
        add edx, 0x20
        push edx
        push 0x18e
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_421f67:
        mov eax, dword ptr [esi + 0xd8]
        cmp eax, edi
        jl L_422d61
        mov ecx, dword ptr [esi]
        add ecx, 0x20
        push ecx
        push eax
        call dword ptr [sound_set_entry_vec3_4f55d0]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_421f88:
        mov edx, dword ptr [esi]
        add edx, 0x20
        push edx
        push 0x18d
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_421f9f:
        fld dword ptr [esp + 0x8]
        fadd dword ptr [esi + 0xd0]
        mov eax, dword ptr [esi]
        fstp dword ptr [esi + 0xd0]
        mov ecx, dword ptr [eax + 0x1c]
        push ecx
        call dword ptr [id_in_set_41f960]
        add esp, 0x4
        cmp eax, 0x1
        jnz L_422165
        fld dword ptr [esi + 0xd0]
        fcomp dword ptr ds:[0x55c424]
        fnstsw ax
        test ah, 0x41
        jnz L_422d61
        mov edx, dword ptr [esi]
        mov eax, dword ptr [edx + 0xc4]
        mov ecx, dword ptr [eax + 0x9c]
        push ecx
        call dword ptr [part_kind_4a6540]
        mov edx, dword ptr [esi + 0xd4]
        add esp, 0x4
        xor ecx, ecx
        cmp edx, edi
        setz cl
        cmp ecx, edi
        mov dword ptr [esi + 0xd0], edi
        mov dword ptr [esi + 0xd4], ecx
        jz L_4220bd
        add eax, -0x2
        cmp eax, 0x5
        ja L_4220a6
        cmp eax, 0
        je L_42209b
        cmp eax, 1
        je L_422028
        cmp eax, 2
        je L_42203f
        cmp eax, 3
        je L_422056
        cmp eax, 4
        je L_42206d
        cmp eax, 5
        je L_422084
        int 3  // Sprungtabelle 0x422d90 (6 Einträge), eax vorher geprüft
    L_422028:
        mov edx, dword ptr [esi]
        add edx, 0x20
        push edx
        push 0x1bb
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_42203f:
        mov eax, dword ptr [esi]
        add eax, 0x20
        push eax
        push 0x1bd
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_422056:
        mov ecx, dword ptr [esi]
        add ecx, 0x20
        push ecx
        push 0x1bf
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_42206d:
        mov edx, dword ptr [esi]
        add edx, 0x20
        push edx
        push 0x1c1
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_422084:
        mov eax, dword ptr [esi]
        add eax, 0x20
        push eax
        push 0x1c3
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_42209b:
        mov ecx, dword ptr [esi]
        add ecx, 0x20
        push ecx
        jmp L_422772
    L_4220a6:
        mov edx, dword ptr [esi]
        add edx, 0x20
        push edx
        push 0x1b7
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_4220bd:
        add eax, -0x2
        cmp eax, 0x5
        ja L_42214e
        cmp eax, 0
        je L_422143
        cmp eax, 1
        je L_4220d0
        cmp eax, 2
        je L_4220e7
        cmp eax, 3
        je L_4220fe
        cmp eax, 4
        je L_422115
        cmp eax, 5
        je L_42212c
        int 3  // Sprungtabelle 0x422da8 (6 Einträge), eax vorher geprüft
    L_4220d0:
        mov eax, dword ptr [esi]
        add eax, 0x20
        push eax
        push 0x1bc
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_4220e7:
        mov ecx, dword ptr [esi]
        add ecx, 0x20
        push ecx
        push 0x1be
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_4220fe:
        mov edx, dword ptr [esi]
        add edx, 0x20
        push edx
        push 0x1c0
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_422115:
        mov eax, dword ptr [esi]
        add eax, 0x20
        push eax
        push 0x1c2
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_42212c:
        mov ecx, dword ptr [esi]
        add ecx, 0x20
        push ecx
        push 0x1c4
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_422143:
        mov edx, dword ptr [esi]
        add edx, 0x20
        push edx
        jmp L_42282c
    L_42214e:
        mov eax, dword ptr [esi]
        add eax, 0x20
        push eax
        push 0x1b8
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_422165:
        mov ecx, dword ptr [esi]
        mov edx, dword ptr [ecx + 0x1c]
        push edx
        call dword ptr [id_in_set_41f9b0]
        add esp, 0x4
        cmp eax, 0x1
        jnz L_4222e1
        fld dword ptr [esi + 0xd0]
        fcomp dword ptr ds:[0x55c308]
        fnstsw ax
        test ah, 0x41
        jnz L_422d61
        mov eax, dword ptr [esi]
        mov ecx, dword ptr [eax + 0xc4]
        mov edx, dword ptr [ecx + 0x9c]
        push edx
        call dword ptr [part_kind_4a6540]
        mov edx, dword ptr [esi + 0xd4]
        add esp, 0x4
        xor ecx, ecx
        cmp edx, edi
        setz cl
        cmp ecx, edi
        mov dword ptr [esi + 0xd0], edi
        mov dword ptr [esi + 0xd4], ecx
        jz L_422256
        add eax, -0x2
        cmp eax, 0x5
        ja L_42223f
        cmp eax, 0
        je L_422236
        cmp eax, 1
        je L_42223f
        cmp eax, 2
        je L_4221da
        cmp eax, 3
        je L_4221f1
        cmp eax, 4
        je L_422208
        cmp eax, 5
        je L_42221f
        int 3  // Sprungtabelle 0x422dc0 (6 Einträge), eax vorher geprüft
    L_4221da:
        mov eax, dword ptr [esi]
        add eax, 0x20
        push eax
        push 0x1c7
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_4221f1:
        mov ecx, dword ptr [esi]
        add ecx, 0x20
        push ecx
        push 0x1c9
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_422208:
        mov edx, dword ptr [esi]
        add edx, 0x20
        push edx
        push 0x1cb
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_42221f:
        mov eax, dword ptr [esi]
        add eax, 0x20
        push eax
        push 0x1cd
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_422236:
        push esi
        call dword ptr [effect_spawn_40a050]
        add esp, 0x4
    L_42223f:
        mov ecx, dword ptr [esi]
        add ecx, 0x20
        push ecx
        push 0x1c5
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_422256:
        add eax, -0x2
        cmp eax, 0x5
        ja L_4222ca
        cmp eax, 0
        je L_4222c1
        cmp eax, 1
        je L_4222ca
        cmp eax, 2
        je L_422265
        cmp eax, 3
        je L_42227c
        cmp eax, 4
        je L_422293
        cmp eax, 5
        je L_4222aa
        int 3  // Sprungtabelle 0x422dd8 (6 Einträge), eax vorher geprüft
    L_422265:
        mov edx, dword ptr [esi]
        add edx, 0x20
        push edx
        push 0x1c8
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_42227c:
        mov eax, dword ptr [esi]
        add eax, 0x20
        push eax
        push 0x1ca
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_422293:
        mov ecx, dword ptr [esi]
        add ecx, 0x20
        push ecx
        push 0x1cc
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_4222aa:
        mov edx, dword ptr [esi]
        add edx, 0x20
        push edx
        push 0x1ce
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_4222c1:
        push esi
        call dword ptr [effect_spawn_40a050]
        add esp, 0x4
    L_4222ca:
        mov eax, dword ptr [esi]
        add eax, 0x20
        push eax
        push 0x1c6
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_4222e1:
        mov ecx, dword ptr [esi]
        mov edx, dword ptr [ecx + 0x1c]
        push edx
        call dword ptr [id_in_set_41faa0]
        fld dword ptr [esi + 0xd0]
        fcomp dword ptr ds:[0x55c308]
        add esp, 0x4
        cmp eax, 0x1
        fnstsw ax
        jnz L_4224bb
        test ah, 0x41
        jnz L_422d61
        mov eax, dword ptr [esi]
        mov ecx, dword ptr [eax + 0xc4]
        mov edx, dword ptr [ecx + 0x9c]
        push edx
        call dword ptr [part_kind_4a6540]
        mov edx, dword ptr [esi + 0xd4]
        add esp, 0x4
        xor ecx, ecx
        cmp edx, edi
        setz cl
        cmp ecx, edi
        mov dword ptr [esi + 0xd0], edi
        mov dword ptr [esi + 0xd4], ecx
        jz L_422401
        add eax, -0x2
        cmp eax, 0x5
        ja L_4223ea
        cmp eax, 0
        je L_4223cd
        cmp eax, 1
        je L_42235a
        cmp eax, 2
        je L_422371
        cmp eax, 3
        je L_422388
        cmp eax, 4
        je L_42239f
        cmp eax, 5
        je L_4223b6
        int 3  // Sprungtabelle 0x422df0 (6 Einträge), eax vorher geprüft
    L_42235a:
        mov eax, dword ptr [esi]
        add eax, 0x20
        push eax
        push 0x1d7
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_422371:
        mov ecx, dword ptr [esi]
        add ecx, 0x20
        push ecx
        push 0x1db
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_422388:
        mov edx, dword ptr [esi]
        add edx, 0x20
        push edx
        push 0x1df
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_42239f:
        mov eax, dword ptr [esi]
        add eax, 0x20
        push eax
        push 0x1e3
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_4223b6:
        mov ecx, dword ptr [esi]
        add ecx, 0x20
        push ecx
        push 0x1e7
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_4223cd:
        mov edx, dword ptr [esi]
        add edx, 0x20
        push edx
        push 0x1d3
        call dword ptr [sound_play_slot_plain_4f4870]
        push esi
        call dword ptr [effect_spawn_40a050]
        add esp, 0xc
        pop edi
        pop esi
        pop ecx
        ret
    L_4223ea:
        mov eax, dword ptr [esi]
        add eax, 0x20
        push eax
        push 0x1cf
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_422401:
        add eax, -0x2
        cmp eax, 0x5
        ja L_4224a4
        cmp eax, 0
        je L_422487
        cmp eax, 1
        je L_422414
        cmp eax, 2
        je L_42242b
        cmp eax, 3
        je L_422442
        cmp eax, 4
        je L_422459
        cmp eax, 5
        je L_422470
        int 3  // Sprungtabelle 0x422e08 (6 Einträge), eax vorher geprüft
    L_422414:
        mov ecx, dword ptr [esi]
        add ecx, 0x20
        push ecx
        push 0x1d8
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_42242b:
        mov edx, dword ptr [esi]
        add edx, 0x20
        push edx
        push 0x1dc
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_422442:
        mov eax, dword ptr [esi]
        add eax, 0x20
        push eax
        push 0x1e0
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_422459:
        mov ecx, dword ptr [esi]
        add ecx, 0x20
        push ecx
        push 0x1e4
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_422470:
        mov edx, dword ptr [esi]
        add edx, 0x20
        push edx
        push 0x1e8
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_422487:
        mov eax, dword ptr [esi]
        add eax, 0x20
        push eax
        push 0x1d4
        call dword ptr [sound_play_slot_plain_4f4870]
        push esi
        call dword ptr [effect_spawn_40a050]
        add esp, 0xc
        pop edi
        pop esi
        pop ecx
        ret
    L_4224a4:
        mov ecx, dword ptr [esi]
        add ecx, 0x20
        push ecx
        push 0x1d0
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_4224bb:
        test ah, 0x41
        jnz L_422d61
        mov edx, dword ptr [esi]
        mov eax, dword ptr [edx + 0xc4]
        mov ecx, dword ptr [eax + 0x9c]
        push ecx
        call dword ptr [part_kind_4a6540]
        mov edx, dword ptr [esi + 0xd4]
        add esp, 0x4
        xor ecx, ecx
        cmp edx, edi
        setz cl
        cmp ecx, edi
        mov dword ptr [esi + 0xd0], edi
        mov dword ptr [esi + 0xd4], ecx
        jz L_4225b6
        add eax, -0x2
        cmp eax, 0x5
        ja L_42259f
        cmp eax, 0
        je L_422582
        cmp eax, 1
        je L_42250f
        cmp eax, 2
        je L_422526
        cmp eax, 3
        je L_42253d
        cmp eax, 4
        je L_422554
        cmp eax, 5
        je L_42256b
        int 3  // Sprungtabelle 0x422e20 (6 Einträge), eax vorher geprüft
    L_42250f:
        mov edx, dword ptr [esi]
        add edx, 0x20
        push edx
        push 0x1a7
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_422526:
        mov eax, dword ptr [esi]
        add eax, 0x20
        push eax
        push 0x1ab
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_42253d:
        mov ecx, dword ptr [esi]
        add ecx, 0x20
        push ecx
        push 0x1af
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_422554:
        mov edx, dword ptr [esi]
        add edx, 0x20
        push edx
        push 0x1af
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_42256b:
        mov eax, dword ptr [esi]
        add eax, 0x20
        push eax
        push 0x1b3
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_422582:
        mov ecx, dword ptr [esi]
        add ecx, 0x20
        push ecx
        push 0x1a3
        call dword ptr [sound_play_slot_plain_4f4870]
        push esi
        call dword ptr [effect_spawn_40a050]
        add esp, 0xc
        pop edi
        pop esi
        pop ecx
        ret
    L_42259f:
        mov edx, dword ptr [esi]
        add edx, 0x20
        push edx
        push 0x19f
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_4225b6:
        add eax, -0x2
        cmp eax, 0x5
        ja L_422659
        cmp eax, 0
        je L_42263c
        cmp eax, 1
        je L_4225c9
        cmp eax, 2
        je L_4225e0
        cmp eax, 3
        je L_4225f7
        cmp eax, 4
        je L_42260e
        cmp eax, 5
        je L_422625
        int 3  // Sprungtabelle 0x422e38 (6 Einträge), eax vorher geprüft
    L_4225c9:
        mov eax, dword ptr [esi]
        add eax, 0x20
        push eax
        push 0x1a8
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_4225e0:
        mov ecx, dword ptr [esi]
        add ecx, 0x20
        push ecx
        push 0x1ac
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_4225f7:
        mov edx, dword ptr [esi]
        add edx, 0x20
        push edx
        push 0x1b0
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_42260e:
        mov eax, dword ptr [esi]
        add eax, 0x20
        push eax
        push 0x1b0
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_422625:
        mov ecx, dword ptr [esi]
        add ecx, 0x20
        push ecx
        push 0x1b4
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_42263c:
        mov edx, dword ptr [esi]
        add edx, 0x20
        push edx
        push 0x1a4
        call dword ptr [sound_play_slot_plain_4f4870]
        push esi
        call dword ptr [effect_spawn_40a050]
        add esp, 0xc
        pop edi
        pop esi
        pop ecx
        ret
    L_422659:
        mov eax, dword ptr [esi]
        add eax, 0x20
        push eax
        push 0x1a0
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_422670:
        fld dword ptr [esp + 0x8]
        fadd dword ptr [esi + 0xd0]
        mov ecx, dword ptr [esi]
        fstp dword ptr [esi + 0xd0]
        mov edx, dword ptr [ecx + 0x1c]
        push edx
        call dword ptr [id_in_set_41f960]
        add esp, 0x4
        cmp eax, 0x1
        jnz L_42285a
        fld dword ptr [esi + 0xd0]
        fcomp dword ptr ds:[0x55c30c]
        fnstsw ax
        test ah, 0x41
        jnz L_422d61
        mov eax, dword ptr [esi]
        mov ecx, dword ptr [eax + 0xc4]
        mov edx, dword ptr [ecx + 0x9c]
        push edx
        call dword ptr [part_kind_4a6540]
        mov edx, dword ptr [esi + 0xd4]
        add esp, 0x4
        xor ecx, ecx
        cmp edx, edi
        setz cl
        cmp ecx, edi
        mov dword ptr [esi + 0xd0], edi
        mov dword ptr [esi + 0xd4], ecx
        jz L_4227a0
        add eax, -0x2
        cmp eax, 0x5
        ja L_422789
        cmp eax, 0
        je L_42276c
        cmp eax, 1
        je L_4226f9
        cmp eax, 2
        je L_422710
        cmp eax, 3
        je L_422727
        cmp eax, 4
        je L_42273e
        cmp eax, 5
        je L_422755
        int 3  // Sprungtabelle 0x422e50 (6 Einträge), eax vorher geprüft
    L_4226f9:
        mov eax, dword ptr [esi]
        add eax, 0x20
        push eax
        push 0x1bb
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_422710:
        mov ecx, dword ptr [esi]
        add ecx, 0x20
        push ecx
        push 0x1bd
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_422727:
        mov edx, dword ptr [esi]
        add edx, 0x20
        push edx
        push 0x1bf
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_42273e:
        mov eax, dword ptr [esi]
        add eax, 0x20
        push eax
        push 0x1c1
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_422755:
        mov ecx, dword ptr [esi]
        add ecx, 0x20
        push ecx
        push 0x1c3
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_42276c:
        mov edx, dword ptr [esi]
        add edx, 0x20
        push edx
    L_422772:
        push 0x1b9
        call dword ptr [sound_play_slot_plain_4f4870]
        push esi
        call dword ptr [effect_spawn_40a050]
        add esp, 0xc
        pop edi
        pop esi
        pop ecx
        ret
    L_422789:
        mov eax, dword ptr [esi]
        add eax, 0x20
        push eax
        push 0x1b7
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_4227a0:
        add eax, -0x2
        cmp eax, 0x5
        ja L_422843
        cmp eax, 0
        je L_422826
        cmp eax, 1
        je L_4227b3
        cmp eax, 2
        je L_4227ca
        cmp eax, 3
        je L_4227e1
        cmp eax, 4
        je L_4227f8
        cmp eax, 5
        je L_42280f
        int 3  // Sprungtabelle 0x422e68 (6 Einträge), eax vorher geprüft
    L_4227b3:
        mov ecx, dword ptr [esi]
        add ecx, 0x20
        push ecx
        push 0x1bc
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_4227ca:
        mov edx, dword ptr [esi]
        add edx, 0x20
        push edx
        push 0x1be
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_4227e1:
        mov eax, dword ptr [esi]
        add eax, 0x20
        push eax
        push 0x1c0
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_4227f8:
        mov ecx, dword ptr [esi]
        add ecx, 0x20
        push ecx
        push 0x1c2
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_42280f:
        mov edx, dword ptr [esi]
        add edx, 0x20
        push edx
        push 0x1c4
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_422826:
        mov eax, dword ptr [esi]
        add eax, 0x20
        push eax
    L_42282c:
        push 0x1ba
        call dword ptr [sound_play_slot_plain_4f4870]
        push esi
        call dword ptr [effect_spawn_40a050]
        add esp, 0xc
        pop edi
        pop esi
        pop ecx
        ret
    L_422843:
        mov ecx, dword ptr [esi]
        add ecx, 0x20
        push ecx
        push 0x1b8
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_42285a:
        mov edx, dword ptr [esi]
        mov eax, dword ptr [edx + 0x1c]
        push eax
        call dword ptr [id_in_set_41f9b0]
        add esp, 0x4
        cmp eax, 0x1
        jnz L_4229d6
        fld dword ptr [esi + 0xd0]
        fcomp dword ptr ds:[0x55c30c]
        fnstsw ax
        test ah, 0x41
        jnz L_422d61
        mov ecx, dword ptr [esi]
        mov edx, dword ptr [ecx + 0xc4]
        mov eax, dword ptr [edx + 0x9c]
        push eax
        call dword ptr [part_kind_4a6540]
        mov edx, dword ptr [esi + 0xd4]
        add esp, 0x4
        xor ecx, ecx
        cmp edx, edi
        setz cl
        cmp ecx, edi
        mov dword ptr [esi + 0xd0], edi
        mov dword ptr [esi + 0xd4], ecx
        jz L_42294b
        add eax, -0x2
        cmp eax, 0x5
        ja L_422934
        cmp eax, 0
        je L_42292b
        cmp eax, 1
        je L_422934
        cmp eax, 2
        je L_4228cf
        cmp eax, 3
        je L_4228e6
        cmp eax, 4
        je L_4228fd
        cmp eax, 5
        je L_422914
        int 3  // Sprungtabelle 0x422e80 (6 Einträge), eax vorher geprüft
    L_4228cf:
        mov ecx, dword ptr [esi]
        add ecx, 0x20
        push ecx
        push 0x1c7
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_4228e6:
        mov edx, dword ptr [esi]
        add edx, 0x20
        push edx
        push 0x1c9
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_4228fd:
        mov eax, dword ptr [esi]
        add eax, 0x20
        push eax
        push 0x1cb
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_422914:
        mov ecx, dword ptr [esi]
        add ecx, 0x20
        push ecx
        push 0x1cd
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_42292b:
        push esi
        call dword ptr [effect_spawn_40a050]
        add esp, 0x4
    L_422934:
        mov edx, dword ptr [esi]
        add edx, 0x20
        push edx
        push 0x1c5
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_42294b:
        add eax, -0x2
        cmp eax, 0x5
        ja L_4229bf
        cmp eax, 0
        je L_4229b6
        cmp eax, 1
        je L_4229bf
        cmp eax, 2
        je L_42295a
        cmp eax, 3
        je L_422971
        cmp eax, 4
        je L_422988
        cmp eax, 5
        je L_42299f
        int 3  // Sprungtabelle 0x422e98 (6 Einträge), eax vorher geprüft
    L_42295a:
        mov eax, dword ptr [esi]
        add eax, 0x20
        push eax
        push 0x1c8
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_422971:
        mov ecx, dword ptr [esi]
        add ecx, 0x20
        push ecx
        push 0x1ca
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_422988:
        mov edx, dword ptr [esi]
        add edx, 0x20
        push edx
        push 0x1cc
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_42299f:
        mov eax, dword ptr [esi]
        add eax, 0x20
        push eax
        push 0x1ce
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_4229b6:
        push esi
        call dword ptr [effect_spawn_40a050]
        add esp, 0x4
    L_4229bf:
        mov ecx, dword ptr [esi]
        add ecx, 0x20
        push ecx
        push 0x1c6
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_4229d6:
        mov edx, dword ptr [esi]
        mov eax, dword ptr [edx + 0x1c]
        push eax
        call dword ptr [id_in_set_41faa0]
        fld dword ptr [esi + 0xd0]
        fcomp dword ptr ds:[0x55c30c]
        add esp, 0x4
        cmp eax, 0x1
        fnstsw ax
        jnz L_422bb0
        test ah, 0x41
        jnz L_422d61
        mov ecx, dword ptr [esi]
        mov edx, dword ptr [ecx + 0xc4]
        mov eax, dword ptr [edx + 0x9c]
        push eax
        call dword ptr [part_kind_4a6540]
        mov edx, dword ptr [esi + 0xd4]
        add esp, 0x4
        xor ecx, ecx
        cmp edx, edi
        setz cl
        cmp ecx, edi
        mov dword ptr [esi + 0xd0], edi
        mov dword ptr [esi + 0xd4], ecx
        jz L_422af6
        add eax, -0x2
        cmp eax, 0x5
        ja L_422adf
        cmp eax, 0
        je L_422ac2
        cmp eax, 1
        je L_422a4f
        cmp eax, 2
        je L_422a66
        cmp eax, 3
        je L_422a7d
        cmp eax, 4
        je L_422a94
        cmp eax, 5
        je L_422aab
        int 3  // Sprungtabelle 0x422eb0 (6 Einträge), eax vorher geprüft
    L_422a4f:
        mov ecx, dword ptr [esi]
        add ecx, 0x20
        push ecx
        push 0x1d9
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_422a66:
        mov edx, dword ptr [esi]
        add edx, 0x20
        push edx
        push 0x1dd
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_422a7d:
        mov eax, dword ptr [esi]
        add eax, 0x20
        push eax
        push 0x1e1
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_422a94:
        mov ecx, dword ptr [esi]
        add ecx, 0x20
        push ecx
        push 0x1e5
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_422aab:
        mov edx, dword ptr [esi]
        add edx, 0x20
        push edx
        push 0x1e9
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_422ac2:
        mov eax, dword ptr [esi]
        add eax, 0x20
        push eax
        push 0x1d5
        call dword ptr [sound_play_slot_plain_4f4870]
        push esi
        call dword ptr [effect_spawn_40a050]
        add esp, 0xc
        pop edi
        pop esi
        pop ecx
        ret
    L_422adf:
        mov ecx, dword ptr [esi]
        add ecx, 0x20
        push ecx
        push 0x1d1
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_422af6:
        add eax, -0x2
        cmp eax, 0x5
        ja L_422b99
        cmp eax, 0
        je L_422b7c
        cmp eax, 1
        je L_422b09
        cmp eax, 2
        je L_422b20
        cmp eax, 3
        je L_422b37
        cmp eax, 4
        je L_422b4e
        cmp eax, 5
        je L_422b65
        int 3  // Sprungtabelle 0x422ec8 (6 Einträge), eax vorher geprüft
    L_422b09:
        mov edx, dword ptr [esi]
        add edx, 0x20
        push edx
        push 0x1da
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_422b20:
        mov eax, dword ptr [esi]
        add eax, 0x20
        push eax
        push 0x1de
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_422b37:
        mov ecx, dword ptr [esi]
        add ecx, 0x20
        push ecx
        push 0x1e2
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_422b4e:
        mov edx, dword ptr [esi]
        add edx, 0x20
        push edx
        push 0x1e6
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_422b65:
        mov eax, dword ptr [esi]
        add eax, 0x20
        push eax
        push 0x1ea
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_422b7c:
        mov ecx, dword ptr [esi]
        add ecx, 0x20
        push ecx
        push 0x1d6
        call dword ptr [sound_play_slot_plain_4f4870]
        push esi
        call dword ptr [effect_spawn_40a050]
        add esp, 0xc
        pop edi
        pop esi
        pop ecx
        ret
    L_422b99:
        mov edx, dword ptr [esi]
        add edx, 0x20
        push edx
        push 0x1d2
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_422bb0:
        test ah, 0x41
        jnz L_422d61
        mov eax, dword ptr [esi]
        mov ecx, dword ptr [eax + 0xc4]
        mov edx, dword ptr [ecx + 0x9c]
        push edx
        call dword ptr [part_kind_4a6540]
        mov edx, dword ptr [esi + 0xd4]
        add esp, 0x4
        xor ecx, ecx
        cmp edx, edi
        setz cl
        cmp ecx, edi
        mov dword ptr [esi + 0xd0], edi
        mov dword ptr [esi + 0xd4], ecx
        jz L_422cab
        add eax, -0x2
        cmp eax, 0x5
        ja L_422c94
        cmp eax, 0
        je L_422c77
        cmp eax, 1
        je L_422c04
        cmp eax, 2
        je L_422c1b
        cmp eax, 3
        je L_422c32
        cmp eax, 4
        je L_422c49
        cmp eax, 5
        je L_422c60
        int 3  // Sprungtabelle 0x422ee0 (6 Einträge), eax vorher geprüft
    L_422c04:
        mov eax, dword ptr [esi]
        add eax, 0x20
        push eax
        push 0x1a9
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_422c1b:
        mov ecx, dword ptr [esi]
        add ecx, 0x20
        push ecx
        push 0x1ad
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_422c32:
        mov edx, dword ptr [esi]
        add edx, 0x20
        push edx
        push 0x1b1
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_422c49:
        mov eax, dword ptr [esi]
        add eax, 0x20
        push eax
        push 0x1b1
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_422c60:
        mov ecx, dword ptr [esi]
        add ecx, 0x20
        push ecx
        push 0x1b5
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_422c77:
        mov edx, dword ptr [esi]
        add edx, 0x20
        push edx
        push 0x1a5
        call dword ptr [sound_play_slot_plain_4f4870]
        push esi
        call dword ptr [effect_spawn_40a050]
        add esp, 0xc
        pop edi
        pop esi
        pop ecx
        ret
    L_422c94:
        mov eax, dword ptr [esi]
        add eax, 0x20
        push eax
        push 0x1a1
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_422cab:
        add eax, -0x2
        cmp eax, 0x5
        ja L_422d4e
        cmp eax, 0
        je L_422d31
        cmp eax, 1
        je L_422cbe
        cmp eax, 2
        je L_422cd5
        cmp eax, 3
        je L_422cec
        cmp eax, 4
        je L_422d03
        cmp eax, 5
        je L_422d1a
        int 3  // Sprungtabelle 0x422ef8 (6 Einträge), eax vorher geprüft
    L_422cbe:
        mov ecx, dword ptr [esi]
        add ecx, 0x20
        push ecx
        push 0x1aa
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_422cd5:
        mov edx, dword ptr [esi]
        add edx, 0x20
        push edx
        push 0x1ae
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_422cec:
        mov eax, dword ptr [esi]
        add eax, 0x20
        push eax
        push 0x1b2
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_422d03:
        mov ecx, dword ptr [esi]
        add ecx, 0x20
        push ecx
        push 0x1b2
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_422d1a:
        mov edx, dword ptr [esi]
        add edx, 0x20
        push edx
        push 0x1b6
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        pop ecx
        ret
    L_422d31:
        mov eax, dword ptr [esi]
        add eax, 0x20
        push eax
        push 0x1a6
        call dword ptr [sound_play_slot_plain_4f4870]
        push esi
        call dword ptr [effect_spawn_40a050]
        add esp, 0xc
        pop edi
        pop esi
        pop ecx
        ret
    L_422d4e:
        mov ecx, dword ptr [esi]
        add ecx, 0x20
        push ecx
        push 0x1a2
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
    L_422d61:
        pop edi
        pop esi
        pop ecx
        ret
    }
}
RE_HOOK(0x421ec0, unit_state_sound_421ec0, "51 56 57 e8 48 20 11 00");

// Befehlsverarbeitung der Einheit self (viertes Argument, kein Aufrufer im Code, Aufruf über Zeiger): letzter Befehl
// der Liste *self (0x49ae40), Typ an +0x8 verzweigt über die Sprungtabelle 0x426dbc (22 Fälle) in Zielsuche, Bewegung,
// Drehen, Angriff und Töne (0x4241d0, 0x424940, 0x424590, 0x421ec0 ...), Nachrichten über input_dispatch, erledigte
// Befehle über entry_pop_last_49afd0. Rückgabe: EAX wie im Original. Ablauf als naked asm 1:1 (mit cl übersetzt und
// Befehl für Befehl gegen die Exe verglichen; abweichend nur DS-Präfix, call über Zeiger und Sprungtabellen als
// cmp/je-Kette).
// FUNCTION: STTA 0x424f70
__declspec(naked) int __cdecl unit_command_update_424f70(int /*a1*/, int /*a2*/, int /*a3*/, int* /*self*/) {
    __asm {
        sub esp, 0x28
        push ebx
        push ebp
        push esi
        mov esi, dword ptr [esp + 0x44]
        push edi
        mov edi, dword ptr [esi]
        push edi
        call dword ptr [list_last_or_dispatch_12a_49ae40]
        mov ebp, eax
        mov eax, dword ptr [esi + 0x4c]
        xor ebx, ebx
        add esp, 0x4
        cmp eax, ebx
        jz L_424f9d
        mov eax, dword ptr [esi + 0x38]
        mov ecx, dword ptr [esi + 0x3c]
        mov dword ptr [esi + 0x40], eax
        mov dword ptr [esi + 0x44], ecx
    L_424f9d:
        mov ecx, dword ptr [esi + 0x38]
        mov eax, 0x1
        cmp ecx, eax
        jnz L_424fae
        cmp dword ptr [esi + 0x3c], eax
        jz L_424fb1
    L_424fae:
        mov dword ptr [esi + 0x48], ebx
    L_424fb1:
        call dword ptr [frame_seconds_avg]
        fstp dword ptr [esp + 0x48]
        push esi
        call debug_num_attackers_429d00
        add esp, 0x4
        call dword ptr [send_122_49ab00]
        test byte ptr [eax + 0x80], 0x4
        jz L_424ff0
        mov eax, dword ptr [esi]
        mov edx, dword ptr [edi + 0x88]
        push edx
        mov ecx, dword ptr [eax + 0xc4]
        add eax, 0x20
        add ecx, 0x54
        push ecx
        push eax
        call draw_dir_line_4277e0
        add esp, 0xc
    L_424ff0:
        cmp dword ptr [ebp + 0x8], ebx
        jz L_424ff8
        mov dword ptr [esi + 0x48], ebx
    L_424ff8:
        fld dword ptr [esp + 0x48]
        fadd dword ptr [esi + 0x80]
        mov eax, dword ptr [esi + 0x28]
        test ah, 0x4
        fstp dword ptr [esi + 0x80]
        jz L_425019
        push esi
        call target_list_prune_42a290
        add esp, 0x4
    L_425019:
        mov edx, dword ptr [esi + 0x2c]
        mov eax, dword ptr [esi + 0x3c]
        and edx, 0xfffffffc
        cmp eax, 0x8
        mov dword ptr [esi + 0x2c], edx
        jz L_426daf
        cmp eax, 0x9
        jz L_426daf
        push edi
        call input_dispatch_13b_42b9b0
        fld dword ptr [esi + 0x84]
        fcomp dword ptr ds:[0x55c324]
        add esp, 0x4
        fnstsw ax
        test ah, 0x41
        jnz L_425064
        call dword ptr [frame_seconds_avg]
        fsubr dword ptr [esi + 0x84]
        fstp dword ptr [esi + 0x84]
    L_425064:
        mov eax, dword ptr [esi + 0xe4]
        mov ecx, 0x1
        cmp eax, ecx
        jnz L_4250e7
        fld dword ptr [esi + 0xe0]
        fsub dword ptr [esp + 0x48]
        fst dword ptr [esi + 0xe0]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        _emit 0x84  // test cl, ah (Kodierung wie im Original)
        _emit 0xe1
        jz L_4250bc
        mov eax, dword ptr [esi + 0x1ac]
        mov dword ptr [esi + 0xe0], ebx
        cmp eax, ebx
        mov dword ptr [esi + 0xe8], ebx
        mov dword ptr [esi + 0xe4], ebx
        jz L_4250e7
        push eax
        call dword ptr [node_release_492030]
        add esp, 0x4
        mov dword ptr [esi + 0x1ac], ebx
        jmp L_4250e2
    L_4250bc:
        cmp dword ptr [esi + 0x1ac], ebx
        jnz L_4250e7
        mov edx, dword ptr [esp + 0x44]
        push 0x1
        push 0x3
        push ebx
        push edx
        call dword ptr [global_5b7f1c_get]
        push eax
        call dword ptr [node_acquire_491fa0]
        add esp, 0x14
        mov dword ptr [esi + 0x1ac], eax
    L_4250e2:
        mov ecx, 0x1
    L_4250e7:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x6
        jz L_426daf
        cmp eax, 0x7
        jz L_426daf
        cmp eax, 0xd
        jnz L_42515b
        test byte ptr [esi + 0x28], 0x1
        jnz L_426daf
        mov eax, dword ptr [esi]
        fld dword ptr [eax + 0x80]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jz L_42513f
        push ebx
        push esi
        call obj_spawn_once_8000_4201d0
        add esp, 0x8
        mov eax, 0x9
        mov dword ptr [esi + 0x3c], eax
        mov dword ptr [esi + 0x38], eax
        pop edi
        pop esi
        pop ebp
        xor eax, eax
        pop ebx
        add esp, 0x28
        ret
    L_42513f:
        mov dword ptr [esi + 0x3c], ecx
        mov dword ptr [esi + 0x38], ecx
        mov dword ptr [esi + 0xc4], ebx
        mov dword ptr [esi + 0xc0], ebx
        pop edi
        pop esi
        pop ebp
        xor eax, eax
        pop ebx
        add esp, 0x28
        ret
    L_42515b:
        mov eax, dword ptr [esi + 0x28]
        test ah, 0x1
        jz L_425171
        push esi
        call dword ptr [effect_timer_spawn_409dd0]
        add esp, 0x4
        mov ecx, 0x1
    L_425171:
        mov edx, dword ptr [esi + 0x64]
        mov eax, dword ptr [esi + 0xe4]
        and edx, 0x3
        cmp dl, 0x3
        jz L_4251c2
        cmp eax, ecx
        jz L_426daf
        fld dword ptr [esi + 0xe0]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jnz L_4251f7
        fld dword ptr [esi + 0xe0]
        fsub dword ptr [esp + 0x48]
        fst dword ptr [esi + 0xe0]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x1
        jz L_4251f7
        mov dword ptr [esi + 0xe0], ebx
        jmp L_4251f7
    L_4251c2:
        cmp eax, ebx
        jnz L_426d71
        fld dword ptr [esp + 0x48]
        fadd dword ptr [esi + 0xe0]
        fst dword ptr [esi + 0xe0]
        fcomp dword ptr ds:[0x55c310]
        fnstsw ax
        test ah, 0x41
        jnz L_4251f7
        mov dword ptr [esi + 0xe0], 0x41800000
        mov dword ptr [esi + 0xe4], ecx
    L_4251f7:
        mov eax, dword ptr [ebp + 0x8]
        cmp eax, 0x15
        ja L_426daf
        cmp eax, 0
        je L_42520a
        cmp eax, 1
        je L_425487
        cmp eax, 2
        je L_425915
        cmp eax, 3
        je L_425aeb
        cmp eax, 4
        je L_426daf
        cmp eax, 5
        je L_425ba7
        cmp eax, 6
        je L_425de0
        cmp eax, 7
        je L_426d4b
        cmp eax, 8
        je L_426d4b
        cmp eax, 9
        je L_4261a5
        cmp eax, 10
        je L_4263f3
        cmp eax, 11
        je L_42642b
        cmp eax, 12
        je L_426468
        cmp eax, 13
        je L_4266ea
        cmp eax, 14
        je L_426769
        cmp eax, 15
        je L_42687b
        cmp eax, 16
        je L_426daf
        cmp eax, 17
        je L_426a1a
        cmp eax, 18
        je L_426ab4
        cmp eax, 19
        je L_426b05
        cmp eax, 20
        je L_426d04
        cmp eax, 21
        je L_426d45
        int 3  // Sprungtabelle 0x426dbc (22 Einträge), eax vorher geprüft
    L_42520a:
        push esi
        mov dword ptr [esp + 0x14], ebx
        call kind_class_423db0
        mov dword ptr [esp + 0x18], eax
        lea eax, dword ptr [esp + 0x14]
        push eax
        push ebx
        push esi
        call target_find_nearest_423260
        mov ebp, eax
        add esp, 0x10
        cmp ebp, ebx
        jz L_42533d
        cmp dword ptr [esp + 0x14], ebx
        jnz L_426daf
        fld dword ptr [esp + 0x48]
        mov ecx, dword ptr [esp + 0x10]
        mov eax, 0x1
        fadd dword ptr [esi + 0x48]
        lea edx, dword ptr [esi + 0xc]
        push ecx
        mov dword ptr [esi + 0x3c], eax
        mov dword ptr [esi + 0x38], eax
        mov eax, dword ptr [esp + 0x48]
        push edx
        fstp dword ptr [esi + 0x48]
        push ebp
        push esi
        push eax
        call cmd_target_step_4241d0
        mov ecx, dword ptr [esi + 0x64]
        add esp, 0x14
        and ecx, 0x3
        sub ecx, 0x2
        jz L_425304
        dec ecx
        jz L_4252c5
        push ebp
        push esi
        call object_near_and_aligned_423740
        add esp, 0x8
        cmp eax, 0x1
        jnz L_4252e7
        cmp dword ptr [esp + 0x10], ebx
        jz L_4269c4
        add ebp, 0x20
        push ebp
        push esi
        call move_dir_set_424bf0
        add esp, 0x8
        cmp eax, 0x1
        jnz L_4269c4
        push edi
        mov dword ptr [esi + 0x48], ebx
        mov dword ptr [esi + 0x50], ebx
        call dword ptr [entry_pop_last_49afd0]
        add esp, 0x4
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x28
        ret
    L_4252c5:
        cmp eax, 0x1
        mov dword ptr [esi + 0xe8], ebx
        jnz L_4269c4
        mov ecx, dword ptr [edi + 0xc8]
        push ebx
        push ebx
        push 0x17
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_4252e7:
        push edi
        mov dword ptr [esi + 0x3c], 0x1
        call dword ptr [entry_pop_last_49afd0]
        add esp, 0x4
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x28
        ret
    L_425304:
        cmp eax, 0x1
        jnz L_4269c4
        mov edx, dword ptr [edi + 0xc8]
        push ebx
        push ebx
        push 0x17
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
        mov dword ptr [esi + 0x3c], 0x1
        push edi
        call dword ptr [entry_pop_last_49afd0]
        add esp, 0x4
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x28
        ret
    L_42533d:
        fld dword ptr [esp + 0x48]
        fadd dword ptr [esi + 0x48]
        mov eax, dword ptr [esi + 0x64]
        and eax, 0x3
        cmp al, 0x3
        fstp dword ptr [esi + 0x48]
        jz L_425372
        mov eax, 0x1
        push edi
        mov dword ptr [esi + 0x38], eax
        mov dword ptr [esi + 0x3c], eax
        call dword ptr [entry_pop_last_49afd0]
        add esp, 0x4
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x28
        ret
    L_425372:
        mov eax, dword ptr [esi + 0xe8]
        cmp eax, ebx
        jz L_42543d
        mov ecx, dword ptr [edi + 0xc4]
        fld dword ptr [ecx + 0x1c]
        fsub dword ptr [eax]
        fld dword ptr [ecx + 0x20]
        fsub dword ptr [eax + 0x4]
        fld st
        fmul st, st(1)
        fld st(2)
        fmul st, st(3)
        faddp st(1), st
        fcomp dword ptr ds:[0x55c43c]
        fnstsw ax
        fstp st
        test ah, 0x1
        fstp st
        jz L_425410
        xor ebp, ebp
    L_4253ae:
        mov ecx, dword ptr [edi + 0xc8]
        push ebx
        push ebx
        push 0x1d
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
        cmp eax, ebx
        mov dword ptr [esi + 0xe8], eax
        jnz L_4253e7
        inc ebp
        cmp ebp, 0xa
        jc L_4253ae
        push edi
        call dword ptr [entry_pop_last_49afd0]
        add esp, 0x4
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x28
        ret
    L_4253e7:
        mov edx, dword ptr [edi + 0xc8]
        push ebx
        push eax
        push 0x15
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
        push edi
        call dword ptr [entry_pop_last_49afd0]
        add esp, 0x4
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x28
        ret
    L_425410:
        mov eax, 0x5
        push edi
        mov dword ptr [esi + 0x38], eax
        mov dword ptr [esi + 0x3c], eax
        mov dword ptr [esi + 0xc0], ebx
        mov dword ptr [esi + 0xc4], ebx
        call dword ptr [entry_pop_last_49afd0]
        add esp, 0x4
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x28
        ret
    L_42543d:
        mov eax, dword ptr [edi + 0xc8]
        push ebx
        push ebx
        push 0x1d
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        cmp eax, ebx
        mov dword ptr [esi + 0xe8], eax
        jz L_4269c4
        mov ecx, dword ptr [edi + 0xc8]
        push ebx
        push eax
        push 0x15
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
        push edi
        call dword ptr [entry_pop_last_49afd0]
        add esp, 0x4
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x28
        ret
    L_425487:
        mov dword ptr [esi + 0xc4], ebx
        mov dword ptr [esi + 0xc0], ebx
        mov dword ptr [esi + 0x50], ebx
        mov al, byte ptr [ebp + 0x34]
        test al, 0x8
        jz L_4254c7
        mov ebp, 0x1
        push edi
        mov dword ptr [esi + 0x38], ebp
        mov dword ptr [esi + 0x3c], ebp
        mov dword ptr [esi + 0xc4], ebx
        mov dword ptr [esi + 0xc0], ebx
        call dword ptr [entry_pop_last_49afd0]
        add esp, 0x4
        mov eax, ebp
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x28
        ret
    L_4254c7:
        mov edx, dword ptr [ebp + 0xc]
        push ebx
        push edx
        push 0x11a
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        mov ebp, eax
        cmp ebp, ebx
        push ebx
        push ebx
        jnz L_425511
        mov eax, dword ptr [edi + 0xc8]
        push 0x17
        push eax
        call dword ptr [input_dispatch]
        push edi
        call dword ptr [entry_pop_last_49afd0]
        push esi
        call move_value_42b260
        add esp, 0x18
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x28
        ret
    L_425511:
        mov ecx, dword ptr [ebp + 0xcc]
        push 0x21c
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
        cmp eax, 0x1
        push ebx
        push ebx
        jnz L_425556
        mov edx, dword ptr [edi + 0xc8]
        push 0x17
        push edx
        call dword ptr [input_dispatch]
        push edi
        call dword ptr [entry_pop_last_49afd0]
        push esi
        call move_value_42b260
        add esp, 0x18
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x28
        ret
    L_425556:
        mov eax, dword ptr [ebp + 0xcc]
        push 0x24c
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        test eax, eax
        jz L_42559a
    L_42556e:
        mov ecx, dword ptr [edi + 0xc8]
        push ebx
        push ebx
        push 0x17
        push ecx
    L_425579:
        call dword ptr [input_dispatch]
        push edi
        call dword ptr [entry_pop_last_49afd0]
        push esi
        call move_value_42b260
        add esp, 0x18
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x28
        ret
    L_42559a:
        mov eax, dword ptr [esi + 0x28]
        test ah, 0x2
        jz L_42564c
        call dword ptr [global_5b7b3c_get]
        lea edx, dword ptr [ebp + 0x20]
        add eax, 0x6798
        mov ecx, dword ptr [edx]
        mov dword ptr [esp + 0x20], ecx
        mov ecx, dword ptr [edx + 0x4]
        mov dword ptr [esp + 0x24], ecx
        mov ecx, dword ptr [esi]
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [esp + 0x28], edx
        fld dword ptr [ecx + 0x20]
        fsub dword ptr [esp + 0x20]
        fld dword ptr [ecx + 0x24]
        fsub dword ptr [esp + 0x24]
        fld dword ptr [ecx + 0x28]
        fsub dword ptr [esp + 0x28]
        fld dword ptr [eax + 0x48]
        fld st(1)
        fmul st, st(2)
        fld st(3)
        fmul st, st(4)
        faddp st(1), st
        fld st(4)
        fmul st, st(5)
        faddp st(1), st
        fld st(1)
        fmul st, st(2)
        fcompp
        fstp st
        fstp st
        fnstsw ax
        fstp st
        test ah, 0x41
        fstp st
        jnz L_425624
        push ebx
        push ebp
    L_425608:
        mov eax, dword ptr [esp + 0x4c]
        push esi
        push eax
        call turn_to_target_send_23b_424590
        add esp, 0x10
        cmp eax, 0x1
        jnz L_426daf
        jmp L_42556e
    L_425624:
        lea edx, dword ptr [esp + 0x2c]
        lea eax, dword ptr [esp + 0x20]
        push edx
        push eax
        push ecx
        call pos_copy_dispatch_15_42c0c0
        lea ecx, dword ptr [esp + 0x38]
        push ecx
        push esi
        call dword ptr [dispatch_by_mode64_429e90]
        add esp, 0x14
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x28
        ret
    L_42564c:
        mov eax, dword ptr [esi + 0x2c]
        test ah, 0x1
        jz L_425662
        mov edx, dword ptr [esi + 0x24]
        push ebx
        push edx
        push esi
        call list_select_entry_423930
        add esp, 0xc
    L_425662:
        lea eax, dword ptr [esi + 0x10]
        push ebx
        push eax
        push 0x1
        push ebp
        push ebx
        push esi
        call range_flag_update_4235f0
        mov dword ptr [esp + 0x60], eax
        lea eax, dword ptr [esp + 0x38]
        push ebx
        push eax
        lea eax, dword ptr [esi + 0x10]
        push eax
        push ebp
        call locator_resolve_checked_42d5d0
        mov eax, dword ptr [esi + 0x64]
        add esp, 0x28
        and eax, 0x3
        cmp eax, 0x2
        jc L_4257ab
        cmp eax, 0x3
        ja L_4257ab
        mov ecx, dword ptr [esi]
        push ecx
        call first_entry_type_in_set_42cfa0
        add esp, 0x4
        test eax, eax
        jnz L_4256bb
        mov eax, dword ptr [esi + 0x2c]
        test ah, 0x10
        jnz L_42556e
    L_4256bb:
        mov edx, dword ptr [esi]
        push edx
        call first_entry_type_in_set_42cfa0
        add esp, 0x4
        test eax, eax
        jz L_4256e5
        mov eax, dword ptr [esi]
        push eax
        call first_entry_is_ba_bb_42d040
        add esp, 0x4
        test eax, eax
        jnz L_4256e5
        mov eax, dword ptr [esi + 0x2c]
        test ah, 0x10
        jz L_42556e
    L_4256e5:
        cmp dword ptr [esp + 0x48], ebx
        jz L_42584a
        lea eax, dword ptr [esi + 0x10]
        push 0x1
        push eax
        mov eax, dword ptr [esp + 0x4c]
        push ebp
        push esi
        push eax
        call cmd_target_step_4241d0
        add esp, 0x14
        dec eax
        jz L_42573f
        sub eax, 0x2
        jz L_425715
        sub eax, 0x2
        jnz L_426daf
    L_425715:
        mov eax, dword ptr [esi]
        lea ecx, dword ptr [esp + 0x2c]
        lea edx, dword ptr [esp + 0x20]
        push ecx
        push edx
        push eax
        call pos_copy_dispatch_15_42c0c0
        lea ecx, dword ptr [esp + 0x38]
        push ecx
        push esi
        call dword ptr [dispatch_by_mode64_429e90]
        add esp, 0x14
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x28
        ret
    L_42573f:
        mov ebp, 0x1
        push ebx
        mov dword ptr [esi + 0x38], ebp
        mov dword ptr [esi + 0x3c], ebp
        mov edx, dword ptr [edi + 0xc8]
        push ebx
        push 0x17
        push edx
        call dword ptr [input_dispatch]
        mov edx, dword ptr [esi + 0x28]
        mov eax, dword ptr [esi]
        or edx, 0x2
        push eax
        mov dword ptr [esi + 0x28], edx
        call first_entry_type_in_set_42cfa0
        add esp, 0x14
        test eax, eax
        jnz L_426daf
        mov eax, dword ptr [esi + 0x2c]
        test ah, 0x10
        jz L_426daf
        mov ecx, dword ptr [edi + 0xc8]
        push ebx
        push ebx
        push 0x17
        push ecx
        call dword ptr [input_dispatch]
        push edi
        call dword ptr [entry_pop_last_49afd0]
        push esi
        call move_value_42b260
        add esp, 0x18
        mov eax, ebp
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x28
        ret
    L_4257ab:
        mov edx, dword ptr [esi]
        push edx
        call first_entry_type_in_set_42cfa0
        add esp, 0x4
        test eax, eax
        jnz L_4257c2
        mov eax, dword ptr [esi + 0x2c]
        test ah, 0x10
        jnz L_4257e8
    L_4257c2:
        mov eax, dword ptr [esi]
        push eax
        call first_entry_type_in_set_42cfa0
        add esp, 0x4
        test eax, eax
        jz L_4257f8
        mov ecx, dword ptr [esi]
        push ecx
        call first_entry_is_ba_bb_42d040
        add esp, 0x4
        test eax, eax
        jnz L_4257f8
        mov eax, dword ptr [esi + 0x2c]
        test ah, 0x10
        jnz L_4257f8
    L_4257e8:
        mov edx, dword ptr [edi + 0xc8]
        push ebx
        push ebx
        push 0x17
        push edx
        jmp L_425579
    L_4257f8:
        cmp dword ptr [esp + 0x48], ebx
        jnz L_425828
        mov edx, dword ptr [esi]
        lea eax, dword ptr [esp + 0x2c]
        lea ecx, dword ptr [esp + 0x20]
        push eax
        push ecx
        push edx
        call pos_copy_dispatch_15_42c0c0
        lea eax, dword ptr [esp + 0x38]
        push eax
        push esi
        call dword ptr [dispatch_by_mode64_429e90]
        add esp, 0x14
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x28
        ret
    L_425828:
        mov ecx, dword ptr [esp + 0x44]
        lea eax, dword ptr [esi + 0x10]
        push 0x1
        push eax
        push ebp
        push esi
        push ecx
        call cmd_target_step_4241d0
        add esp, 0x14
        dec eax
        cmp eax, 0x4
        ja L_425895
        cmp eax, 0
        je L_425874
        cmp eax, 1
        je L_425895
        cmp eax, 2
        je L_42584a
        cmp eax, 3
        je L_426daf
        cmp eax, 4
        je L_42584a
        int 3  // Sprungtabelle 0x426e14 (5 Einträge), eax vorher geprüft
    L_42584a:
        mov ecx, dword ptr [esi]
        lea edx, dword ptr [esp + 0x2c]
        lea eax, dword ptr [esp + 0x20]
        push edx
        push eax
        push ecx
        call pos_copy_dispatch_15_42c0c0
        lea edx, dword ptr [esp + 0x38]
        push edx
        push esi
        call dword ptr [dispatch_by_mode64_429e90]
        add esp, 0x14
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x28
        ret
    L_425874:
        mov ecx, dword ptr [esi + 0x28]
        mov eax, dword ptr [esi + 0x2c]
        or ecx, 0x2
        test ah, 0x10
        mov dword ptr [esi + 0x28], ecx
        jz L_425895
        mov eax, dword ptr [edi + 0xc8]
        push ebx
        push ebx
        push 0x17
        push eax
        jmp L_425579
    L_425895:
        push ebp
        push esi
        call object_near_and_aligned_423740
        add esp, 0x8
        test eax, eax
        jz L_4258ed
        add ebp, 0x20
        push ebp
        push esi
        call move_dir_set_424bf0
        add esp, 0x8
        cmp eax, 0x1
        jnz L_4258c5
        mov dword ptr [esi + 0x48], ebx
        mov dword ptr [esi + 0x50], ebx
        pop edi
        pop esi
        pop ebp
        xor eax, eax
        pop ebx
        add esp, 0x28
        ret
    L_4258c5:
        mov eax, 0x1
        push ebx
        mov dword ptr [esi + 0x38], eax
        mov dword ptr [esi + 0x3c], eax
        mov ecx, dword ptr [edi + 0xc8]
        push ebx
        push 0x17
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x28
        ret
    L_4258ed:
        mov eax, 0x1
        push ebx
        mov dword ptr [esi + 0x38], eax
        mov dword ptr [esi + 0x3c], eax
        mov edx, dword ptr [edi + 0xc8]
        push ebx
        push 0x17
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x28
        ret
    L_425915:
        mov dword ptr [esi + 0xc4], ebx
        mov dword ptr [esi + 0xc0], ebx
        mov dword ptr [esi + 0x50], ebx
        mov al, byte ptr [ebp + 0x34]
        test al, 0x8
        jnz L_4269c4
        mov eax, dword ptr [esi + 0x28]
        test al, 0x2
        jnz L_4269c4
        test ah, 0x2
        jz L_4259d7
        call dword ptr [global_5b7b3c_get]
        add ebp, 0x18
        add eax, 0x6798
        mov ecx, dword ptr [ebp]
        mov dword ptr [esp + 0x20], ecx
        mov edx, dword ptr [ebp + 0x4]
        mov dword ptr [esp + 0x24], edx
        mov ecx, dword ptr [ebp + 0x8]
        mov dword ptr [esp + 0x28], ecx
        mov ecx, dword ptr [esi]
        fld dword ptr [ecx + 0x20]
        fsub dword ptr [esp + 0x20]
        fld dword ptr [ecx + 0x24]
        fsub dword ptr [esp + 0x24]
        fld dword ptr [ecx + 0x28]
        fsub dword ptr [esp + 0x28]
        fld dword ptr [eax + 0x48]
        fld st(1)
        fmul st, st(2)
        fld st(3)
        fmul st, st(4)
        faddp st(1), st
        fld st(4)
        fmul st, st(5)
        faddp st(1), st
        fld st(1)
        fmul st, st(2)
        fcompp
        fstp st
        fstp st
        fnstsw ax
        fstp st
        test ah, 0x41
        fstp st
        jnz L_4259af
        lea edx, dword ptr [esp + 0x20]
        push edx
        push ebx
        jmp L_425608
    L_4259af:
        lea edx, dword ptr [esp + 0x2c]
        lea eax, dword ptr [esp + 0x20]
        push edx
        push eax
        push ecx
        call pos_copy_dispatch_15_42c0c0
        lea ecx, dword ptr [esp + 0x38]
        push ecx
        push esi
        call dword ptr [dispatch_by_mode64_429e90]
        add esp, 0x14
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x28
        ret
    L_4259d7:
        mov eax, dword ptr [esi + 0x2c]
        test ah, 0x1
        jz L_4259ed
        mov edx, dword ptr [esi + 0x24]
        push ebx
        push edx
        push esi
        call list_select_entry_423930
        add esp, 0xc
    L_4259ed:
        add ebp, 0x18
        push ebx
        mov eax, dword ptr [ebp]
        mov dword ptr [esp + 0x24], eax
        lea eax, dword ptr [esi + 0xc]
        mov ecx, dword ptr [ebp + 0x4]
        push eax
        mov dword ptr [esp + 0x2c], ecx
        push ebx
        mov edx, dword ptr [ebp + 0x8]
        lea ecx, dword ptr [esp + 0x2c]
        mov dword ptr [esp + 0x34], edx
        push ebx
        fld dword ptr [esp + 0x38]
        fadd dword ptr ds:[0x55c30c]
        push ecx
        push esi
        fstp dword ptr [esp + 0x40]
        call range_flag_update_4235f0
        add esp, 0x18
        test eax, eax
        mov eax, dword ptr [esi + 0x2c]
        jnz L_425a66
        test ah, 0x40
        jz L_425a3c
        mov eax, dword ptr [esi + 0x28]
        or al, 0x2
        mov dword ptr [esi + 0x28], eax
    L_425a3c:
        mov ecx, dword ptr [esi]
        lea edx, dword ptr [esp + 0x2c]
        lea eax, dword ptr [esp + 0x20]
        push edx
        push eax
        push ecx
        call pos_copy_dispatch_15_42c0c0
        lea edx, dword ptr [esp + 0x38]
        push edx
        push esi
        call dword ptr [dispatch_by_mode64_429e90]
        add esp, 0x14
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x28
        ret
    L_425a66:
        mov edx, dword ptr [esp + 0x44]
        and eax, 0x4000
        mov ebp, 0x1
        push eax
        lea ecx, dword ptr [esp + 0x24]
        push ebp
        push ecx
        push esi
        push edx
        call move_to_point_step_424940
        add esp, 0x14
        dec eax
        jz L_425ac0
        sub eax, 0x2
        jz L_425a96
        sub eax, 0x2
        jnz L_426daf
    L_425a96:
        mov edx, dword ptr [esi]
        lea eax, dword ptr [esp + 0x2c]
        lea ecx, dword ptr [esp + 0x20]
        push eax
        push ecx
        push edx
        call pos_copy_dispatch_15_42c0c0
        lea eax, dword ptr [esp + 0x38]
        push eax
        push esi
        call dword ptr [dispatch_by_mode64_429e90]
        add esp, 0x14
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x28
        ret
    L_425ac0:
        mov dword ptr [esi + 0x38], ebp
        mov dword ptr [esi + 0x3c], ebp
        mov ecx, dword ptr [edi + 0xc8]
        push ebx
        push ebx
        push 0x17
        push ecx
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esi + 0x28]
        add esp, 0x10
        or al, 0x2
        mov dword ptr [esi + 0x28], eax
        pop edi
        pop esi
        pop ebp
        xor eax, eax
        pop ebx
        add esp, 0x28
        ret
    L_425aeb:
        mov dword ptr [esi + 0xc4], ebx
        mov dword ptr [esi + 0xc0], ebx
        mov dword ptr [esi + 0x50], ebx
        mov al, byte ptr [ebp + 0x34]
        test al, 0x8
        jnz L_4269c4
        mov eax, dword ptr [esi]
        lea edx, dword ptr [esp + 0x2c]
        add ebp, 0x18
        push edx
        push ebp
        push eax
        call pos_copy_dispatch_15_42c0c0
        lea ecx, dword ptr [esp + 0x38]
        push ecx
        push esi
        call dword ptr [dispatch_by_mode64_429e90]
        mov eax, dword ptr [edi + 0xc4]
        add esp, 0x14
        fld dword ptr [eax + 0x1c]
        fsub dword ptr [esp + 0x2c]
        fld dword ptr [eax + 0x20]
        fsub dword ptr [esp + 0x30]
        fld dword ptr [eax + 0x24]
        fsub dword ptr [esp + 0x34]
        fld st(1)
        fmul st, st(2)
        fld st(3)
        fmul st, st(4)
        faddp st(1), st
        fld st(1)
        fmul st, st(2)
        faddp st(1), st
        fcomp dword ptr ds:[0x55c3b0]
        fstp st
        fnstsw ax
        fstp st
        test ah, 0x1
        fstp st
        jz L_426daf
        mov eax, dword ptr [esi + 0x38]
        mov ebp, 0x1
        cmp eax, 0x1c
        mov dword ptr [esi + 0x3c], ebp
        jz L_425b79
        mov dword ptr [esi + 0x38], ebp
    L_425b79:
        push edi
        call dword ptr [entry_pop_last_49afd0]
        mov edx, dword ptr [esi]
        mov eax, dword ptr [edi + 0xc8]
        add edx, 0x20
        push ebx
        push edx
        push 0x15
        push eax
        call dword ptr [input_dispatch]
        push esi
        call move_value_42b260
        add esp, 0x18
        mov eax, ebp
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x28
        ret
    L_425ba7:
        mov al, byte ptr [ebp + 0x34]
        mov dword ptr [esp + 0x48], ebx
        test al, 0x8
        jnz L_4269c4
        lea ecx, dword ptr [esp + 0x2c]
        push ecx
        push esi
        call table_entry_read_424cd0
        add esp, 0x8
        test eax, eax
        jnz L_425bea
    L_425bc8:
        push esi
        call clear_fields_424f10
        push esi
        call reset_state_424f30
    L_425bd4:
        push edi
        call dword ptr [entry_pop_last_49afd0]
        add esp, 0xc
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x28
        ret
    L_425bea:
        mov eax, dword ptr [edi + 0xc4]
        fld dword ptr [eax + 0x1c]
        fsub dword ptr [esp + 0x2c]
        fld dword ptr [eax + 0x20]
        fsub dword ptr [esp + 0x30]
        fld st
        fmul st, st(1)
        fld st(2)
        fmul st, st(3)
        faddp st(1), st
        fst dword ptr [esp + 0x10]
        fstp st(2)
        fstp st
        fld dword ptr [ebp + 0x30]
        fld st
        fmul st, st(1)
        fxch st(1)
        fxch st(2)
        fcompp
        fnstsw ax
        test ah, 0x1
        fstp st
        jz L_425c39
        push esi
        call index_pingpong_424d30
        add esp, 0x4
        test eax, eax
        jnz L_426daf
        jmp L_425bc8
    L_425c39:
        mov eax, 0x5
        lea edx, dword ptr [esp + 0x48]
        mov dword ptr [esi + 0x38], eax
        mov dword ptr [esi + 0x3c], eax
        lea eax, dword ptr [esp + 0x10]
        push edx
        push eax
        push esi
        call target_find_nearest_423260
        fld dword ptr [esp + 0x1c]
        fcomp dword ptr ds:[0x55c3b8]
        mov ebp, eax
        add esp, 0xc
        fnstsw ax
        test ah, 0x1
        jz L_425da8
        cmp ebp, ebx
        jz L_425da8
        cmp dword ptr [ebp + 0x1c], 0x22
        jz L_425da8
        cmp dword ptr [esp + 0x48], ebx
        jnz L_425ca8
        mov edx, dword ptr [edi + 0xc8]
        lea ecx, dword ptr [ebp + 0x20]
        push ebx
        push ecx
        push 0x15
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
        mov dword ptr [esi + 0xc0], ebx
        mov dword ptr [esi + 0xc4], ebx
    L_425ca8:
        mov eax, dword ptr [esp + 0x48]
        mov edx, dword ptr [esp + 0x44]
        lea ecx, dword ptr [esi + 0xc]
        push eax
        push ecx
        push ebp
        push esi
        push edx
        call cmd_target_step_4241d0
        mov ecx, dword ptr [esi + 0x64]
        add esp, 0x14
        and ecx, 0x3
        sub ecx, 0x2
        jz L_425d7e
        dec ecx
        jz L_425d51
        push ebp
        push esi
        call object_near_and_aligned_423740
        add esp, 0x8
        cmp eax, 0x1
        jnz L_425d2d
        cmp dword ptr [esp + 0x48], ebx
        jz L_425d09
        add ebp, 0x20
        push ebp
        push esi
        call move_dir_set_424bf0
        add esp, 0x8
        cmp eax, 0x1
        jnz L_425d09
        mov dword ptr [esi + 0x48], ebx
        mov dword ptr [esi + 0x50], ebx
        pop edi
        pop esi
        pop ebp
        xor eax, eax
        pop ebx
        add esp, 0x28
        ret
    L_425d09:
        mov dword ptr [esi + 0x3c], 0x1
        mov eax, dword ptr [edi + 0xc8]
        push ebx
        push ebx
        push 0x17
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x28
        ret
    L_425d2d:
        mov ecx, dword ptr [edi + 0xc8]
        push ebx
        push ebx
        push 0x17
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
        mov dword ptr [esi + 0x3c], 0x1
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x28
        ret
    L_425d51:
        cmp eax, 0x1
        jnz L_426daf
        mov edx, dword ptr [edi + 0xc8]
        push ebx
        push ebx
        push 0x17
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
        mov dword ptr [esi + 0x3c], 0x1
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x28
        ret
    L_425d7e:
        mov eax, dword ptr [edi + 0xc8]
        push ebx
        push ebx
        push 0x17
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        mov dword ptr [esi + 0x3c], 0x1
        mov dword ptr [esi + 0x48], ebx
        mov dword ptr [esi + 0x50], ebx
        pop edi
        pop esi
        pop ebp
        xor eax, eax
        pop ebx
        add esp, 0x28
        ret
    L_425da8:
        mov edx, dword ptr [edi + 0xc8]
        lea ecx, dword ptr [esp + 0x2c]
        push ebx
        push ecx
        push 0x15
        push edx
        call dword ptr [input_dispatch]
        lea eax, dword ptr [esp + 0x3c]
        push eax
        push esi
        call dword ptr [dispatch_by_mode64_429e90]
        add esp, 0x18
        mov dword ptr [esi + 0xc0], ebx
        mov dword ptr [esi + 0xc4], ebx
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x28
        ret
    L_425de0:
        test byte ptr [ebp + 0x34], 0x8
        jnz L_4269c4
        mov ecx, dword ptr [ebp + 0xc]
        push ebx
        push ecx
        push 0x11a
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        cmp eax, ebx
        mov dword ptr [esp + 0x10], eax
        jz L_4269c4
        mov edx, eax
        push ebx
        push ebx
        push 0x21c
        mov eax, dword ptr [edx + 0xcc]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        cmp eax, 0x1
        jz L_4269c4
        mov ecx, dword ptr [esp + 0x10]
        push ecx
        push esi
        call near_check_423090
        add esp, 0x8
        cmp eax, 0x1
        jnz L_42612f
        lea edx, dword ptr [esp + 0x1c]
        lea eax, dword ptr [esp + 0x14]
        push edx
        push eax
        push esi
        call target_find_nearest_423260
        add esp, 0xc
        cmp eax, ebx
        mov dword ptr [esp + 0x18], eax
        jz L_425ede
        fld dword ptr [esp + 0x14]
        fcomp dword ptr ds:[0x55c438]
        fnstsw ax
        test ah, 0x1
        jz L_425ede
        mov ebp, dword ptr [esp + 0x18]
        mov edx, dword ptr [esp + 0x44]
        lea ecx, dword ptr [esi + 0xc]
        push 0x1
        push ecx
        push ebp
        push esi
        push edx
        mov dword ptr [esi + 0x16c], 0xbf800000
        call cmd_target_step_4241d0
        add esp, 0x14
        test eax, eax
        jnz L_426daf
        cmp dword ptr [esp + 0x1c], ebx
        jnz L_426daf
        mov eax, dword ptr [edi + 0xc8]
        add ebp, 0x20
        push ebx
        push ebp
        push 0x15
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        mov eax, 0x5
        mov dword ptr [esi + 0xc0], ebx
        mov dword ptr [esi + 0xc4], ebx
        mov dword ptr [esi + 0x38], eax
        mov dword ptr [esi + 0x3c], eax
        pop edi
        pop esi
        pop ebp
        xor eax, eax
        pop ebx
        add esp, 0x28
        ret
    L_425ede:
        fld dword ptr [esp + 0x48]
        fadd dword ptr [esi + 0x164]
        fst dword ptr [esi + 0x164]
        fld dword ptr [esi + 0x16c]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jnz L_425f9e
        fld dword ptr [esp + 0x48]
        fadd dword ptr [esi + 0x16c]
        mov dword ptr [esi + 0x48], ebx
        fst dword ptr [esi + 0x16c]
        fxch st(1)
        fsub dword ptr [esp + 0x48]
        fstp dword ptr [esi + 0x164]
        fcomp dword ptr ds:[0x55c340]
        fnstsw ax
        test ah, 0x41
        jnz L_425f49
        mov dword ptr [esi + 0x16c], 0xbf800000
        mov dword ptr [esi + 0xc0], ebx
        mov dword ptr [esi + 0xc4], ebx
        jmp L_425fa0
    L_425f49:
        mov ecx, dword ptr [edi + 0xc8]
        push ebx
        push ebx
        push 0x17
        push ecx
        call dword ptr [input_dispatch]
        mov edx, dword ptr [esi]
        mov eax, 0x1
        mov dword ptr [esi + 0x38], eax
        mov dword ptr [esi + 0x3c], eax
        mov dword ptr [esi + 0xc0], ebx
        mov dword ptr [esi + 0xc4], ebx
        mov eax, dword ptr [edx + 0xcc]
        push ebx
        push ebx
        push 0x216
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [esp + 0x64]
        push esi
        push eax
        push ecx
        call unit_anim_state_update_4213a0
        add esp, 0x2c
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x28
        ret
    L_425f9e:
        fstp st
    L_425fa0:
        cmp dword ptr [esi + 0x168], ebx
        jnz L_425fb1
        mov edx, dword ptr [esp + 0x10]
        lea ecx, dword ptr [edx + 0x20]
        jmp L_425fb7
    L_425fb1:
        lea ecx, dword ptr [esi + 0x158]
    L_425fb7:
        mov eax, dword ptr [edi + 0xc4]
        xor edx, edx
        fld dword ptr [eax + 0x1c]
        fsub dword ptr [ecx]
        fld dword ptr [eax + 0x20]
        fsub dword ptr [ecx + 0x4]
        fld st
        fmul st, st(1)
        fld st(2)
        fmul st, st(3)
        faddp st(1), st
        fst dword ptr [esp + 0x14]
        fstp st(2)
        fstp st
        fld dword ptr [eax + 0x44]
        fmul dword ptr [esi + 0x164]
        fcomp dword ptr ds:[0x55c434]
        fnstsw ax
        test ah, 0x41
        jnz L_425ff7
        mov edx, 0x1
    L_425ff7:
        fld dword ptr [ebp + 0x30]
        fld st
        fmul st, st(1)
        fxch st(1)
        fxch st(2)
        fcompp
        fnstsw ax
        test ah, 0x1
        fstp st
        jnz L_426066
        cmp edx, ebx
        jnz L_426066
        mov eax, dword ptr [edi + 0xc8]
        push ebx
        push ecx
        push 0x15
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [esi]
        mov eax, 0x5
        mov dword ptr [esi + 0x38], eax
        mov dword ptr [esi + 0x3c], eax
        mov dword ptr [esi + 0xc4], ebx
        mov dword ptr [esi + 0xc0], ebx
        mov edx, dword ptr [ecx + 0xcc]
        push ebx
        push ebx
        push 0x216
        push edx
        call dword ptr [input_dispatch]
        push esi
        push eax
        mov eax, dword ptr [esp + 0x6c]
        push eax
        call unit_anim_state_update_4213a0
        add esp, 0x2c
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x28
        ret
    L_426066:
        cmp dword ptr [esi + 0x168], ebx
        jnz L_426102
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0xb4
        idiv ecx
        mov dword ptr [esp + 0x44], edx
        fild dword ptr [esp + 0x44]
        fmul dword ptr ds:[0x55c430]
        fstp dword ptr [esp + 0x44]
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0xb4
        idiv ecx
        mov dword ptr [esp + 0x48], edx
        fild dword ptr [esp + 0x48]
        fmul dword ptr ds:[0x55c430]
        fadd dword ptr [esp + 0x44]
        fstp dword ptr [esp + 0x44]
        mov edi, dword ptr [esp + 0x44]
        push edi
        call dword ptr [fpu_cos]
        fstp dword ptr [esp + 0x30]
        push edi
        call dword ptr [fpu_sin]
        fld dword ptr [esp + 0x34]
        fmul dword ptr ds:[0x55c434]
        mov eax, dword ptr [esp + 0x18]
        add esp, 0x8
        fstp dword ptr [esp + 0x2c]
        fmul dword ptr ds:[0x55c434]
        fld dword ptr [esp + 0x2c]
        fadd dword ptr [eax + 0x20]
        fstp dword ptr [esi + 0x158]
        fadd dword ptr [eax + 0x24]
        fstp dword ptr [esi + 0x15c]
        fld dword ptr [eax + 0x28]
        fstp dword ptr [esi + 0x160]
    L_426102:
        mov eax, dword ptr [esi + 0x168]
        xor edx, edx
        cmp eax, ebx
        mov dword ptr [esi + 0x164], ebx
        setz dl
        mov dword ptr [esi + 0x168], edx
        mov dword ptr [esi + 0x16c], 0x3f800000
        pop edi
        pop esi
        pop ebp
        xor eax, eax
        pop ebx
        add esp, 0x28
        ret
    L_42612f:
        mov eax, dword ptr [esp + 0x10]
        mov dword ptr [esi + 0x168], ebx
        add eax, 0x20
        mov dword ptr [esi + 0x164], ebx
        mov dword ptr [esi + 0x16c], 0xbf800000
        mov ecx, dword ptr [edi + 0xc8]
        push ebx
        push eax
        push 0x15
        push ecx
        call dword ptr [input_dispatch]
        push ebx
        mov eax, 0x5
        push ebx
        push esi
        mov dword ptr [esi + 0x38], eax
        mov dword ptr [esi + 0x3c], eax
        mov dword ptr [esi + 0xc4], ebx
        mov dword ptr [esi + 0xc0], ebx
        call target_find_nearest_423260
        add esp, 0x1c
        cmp eax, ebx
        jz L_426daf
        lea edx, dword ptr [esi + 0xc]
        push 0x1
        push edx
        push eax
        mov eax, dword ptr [esp + 0x50]
        push esi
        push eax
        call cmd_target_step_4241d0
        add esp, 0x14
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x28
        ret
    L_4261a5:
        test byte ptr [ebp + 0x34], 0x8
        jnz L_4269c4
        mov eax, dword ptr [ebp + 0xc]
        sub eax, 0xc3
        jz L_426310
        dec eax
        jnz L_4269c4
        cmp dword ptr [ebp + 0x10], ebx
        jnz L_426298
        push 0xc4
        push edi
        call list_find_msg_23d_423d50
        add esp, 0x8
        cmp eax, ebx
        mov dword ptr [esp + 0x48], eax
        jz L_4269c4
        mov eax, dword ptr [esi]
        lea ecx, dword ptr [ebp + 0x18]
        mov dword ptr [esp + 0x44], ecx
        fld dword ptr [ecx]
        fsub dword ptr [eax + 0x20]
        fld dword ptr [ebp + 0x1c]
        fsub dword ptr [eax + 0x24]
        fld dword ptr [ebp + 0x20]
        fsub dword ptr [eax + 0x28]
        fld dword ptr [ebp + 0x30]
        fld st(1)
        fmul st, st(2)
        fld st(3)
        fmul st, st(4)
        faddp st(1), st
        fld st(4)
        fmul st, st(5)
        faddp st(1), st
        fld st(1)
        fmul st, st(2)
        fcompp
        fstp st
        fstp st
        fnstsw ax
        fstp st
        test ah, 0x41
        fstp st
        jnz L_426287
        mov esi, dword ptr [esp + 0x48]
        mov dword ptr [ebp + 0x10], 0x1
        mov edx, dword ptr [edi + 0x10]
        mov ecx, dword ptr [esi + 0x1c]
        push ecx
        push edx
        push 0x73c
        call dword ptr [global_5b7ec8_get]
        push eax
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esi + 0xcc]
        push ebx
        push ebx
        push 0x23b
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [esi + 0x1c]
        mov edx, dword ptr [edi + 0x10]
        add esp, 0x20
        push ecx
        push edx
        push 0x73c
        call dword ptr [global_5b7f08_thunk_4a71c0]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x28
        ret
    L_426287:
        mov ebp, dword ptr [esp + 0x44]
        mov eax, dword ptr [edi + 0xc8]
        push ebx
        push ebp
        push 0x15
        push eax
        jmp L_4262eb
    L_426298:
        mov eax, dword ptr [esi]
        lea ecx, dword ptr [ebp + 0x24]
        mov dword ptr [esp + 0x44], ecx
        fld dword ptr [ecx]
        fsub dword ptr [eax + 0x20]
        fld dword ptr [ebp + 0x28]
        fsub dword ptr [eax + 0x24]
        fld dword ptr [ebp + 0x2c]
        fsub dword ptr [eax + 0x28]
        fld dword ptr [ebp + 0x30]
        fld st(1)
        fmul st, st(2)
        fld st(3)
        fmul st, st(4)
        faddp st(1), st
        fld st(4)
        fmul st, st(5)
        faddp st(1), st
        fld st(1)
        fmul st, st(2)
        fcompp
        fstp st
        fstp st
        fnstsw ax
        fstp st
        test ah, 0x41
        fstp st
        jz L_4269c4
        mov ebp, ecx
        mov ecx, dword ptr [edi + 0xc8]
        push ebx
        push ebp
        push 0x15
        push ecx
    L_4262eb:
        call dword ptr [input_dispatch]
        push ebp
        push esi
        mov dword ptr [esi + 0xc4], ebx
        mov dword ptr [esi + 0xc0], ebx
        call dword ptr [dispatch_by_mode64_429e90]
        add esp, 0x18
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x28
        ret
    L_426310:
        push 0xc3
        push edi
        call list_find_msg_23d_423d50
        add esp, 0x8
        cmp eax, ebx
        mov dword ptr [esp + 0x48], eax
        jz L_4269c4
        mov edx, dword ptr [ebp + 0x10]
        push ebx
        push edx
        push 0x11a
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        cmp eax, ebx
        mov dword ptr [esp + 0x44], eax
        jz L_4269c4
        mov eax, dword ptr [ebp + 0x30]
        mov ecx, dword ptr [esp + 0x44]
        push eax
        push ecx
        push esi
        call dist2_less_4230e0
        add esp, 0xc
        test eax, eax
        jnz L_42637b
        mov edx, dword ptr [esp + 0x44]
        mov eax, dword ptr [edi + 0xc8]
        push ebx
        lea ebp, dword ptr [edx + 0x20]
        push ebp
        push 0x15
        push eax
        jmp L_4262eb
    L_42637b:
        mov ecx, dword ptr [esp + 0x44]
        mov esi, dword ptr [esp + 0x48]
        push ebx
        mov edx, dword ptr [ecx + 0x10]
        mov eax, dword ptr [esi + 0xcc]
        push edx
        push 0x23b
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [esi + 0x1c]
        mov edx, dword ptr [edi + 0x10]
        add esp, 0x10
        push ecx
        push edx
        push 0x73c
        call dword ptr [global_5b7f08_thunk_4a71c0]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        push ebx
        push 0xc3
        push 0x930
        call dword ptr [global_5b7e88_get]
        push eax
        call dword ptr [input_dispatch]
        mov eax, dword ptr [edi + 0xc8]
        push ebx
        push ebx
        push 0x17
        push eax
        call dword ptr [input_dispatch]
        push edi
        call dword ptr [entry_pop_last_49afd0]
        add esp, 0x24
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x28
        ret
    L_4263f3:
        test byte ptr [ebp + 0x34], 0x8
        jnz L_4269c4
        mov ebp, 0x1
        push ebx
        mov dword ptr [esi + 0x3c], ebp
        mov dword ptr [esi + 0x38], ebp
        mov ecx, dword ptr [edi + 0xc8]
        push ebx
        push 0x17
        push ecx
        call dword ptr [input_dispatch]
        push edi
        call dword ptr [entry_pop_last_49afd0]
        add esp, 0x14
        mov eax, ebp
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x28
        ret
    L_42642b:
        test byte ptr [ebp + 0x34], 0x8
        jnz L_4269c4
        mov ebp, 0x1
        push ebx
        mov dword ptr [esi + 0x3c], ebp
        mov dword ptr [esi + 0x38], ebp
        mov edx, dword ptr [edi + 0xc8]
        push ebx
        push 0x17
        push edx
        call dword ptr [input_dispatch]
        push ebx
        push ebx
        push esi
        call target_find_nearest_423260
        add esp, 0x1c
        cmp eax, ebx
        jz L_426daf
        jmp L_426d9b
    L_426468:
        mov dword ptr [esi + 0x50], ebx
        mov al, byte ptr [ebp + 0x34]
        test al, 0x8
        jnz L_4269c4
        mov eax, dword ptr [esi + 0x3c]
        sub eax, 0xa
        jz L_4265bf
        dec eax
        jnz L_426daf
        mov eax, dword ptr [esi]
        mov ecx, dword ptr [eax + 0x1c]
        push ecx
        call id_class_41fae0
        lea edx, dword ptr [esi + 0x1a4]
        push eax
        push edx
        call float_decay_42b310
        mov eax, dword ptr [esi + 0x28]
        add esp, 0xc
        test ah, 0x2
        jz L_42652a
        mov eax, dword ptr [ebp + 0x10]
        push eax
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        cmp eax, ebx
        mov dword ptr [esp + 0x48], eax
        jz L_426521
        call dword ptr [global_5b7b3c_get]
        mov edx, dword ptr [esp + 0x48]
        mov ecx, dword ptr [esi]
        add eax, 0x6798
        fld dword ptr [edx + 0x20]
        fsub dword ptr [ecx + 0x20]
        fld dword ptr [edx + 0x24]
        fsub dword ptr [ecx + 0x24]
        fld dword ptr [edx + 0x28]
        fsub dword ptr [ecx + 0x28]
        fld dword ptr [eax + 0x48]
        fld st(1)
        fmul st, st(2)
        fld st(3)
        fmul st, st(4)
        faddp st(1), st
        fld st(4)
        fmul st, st(5)
        faddp st(1), st
        fld st(1)
        fmul st, st(2)
        fcompp
        fstp st
        fstp st
        fnstsw ax
        fstp st
        test ah, 0x41
        fstp st
        jnz L_426521
        mov ecx, edx
        mov edx, dword ptr [esp + 0x44]
        push ebx
        push ecx
        push esi
        push edx
        call turn_to_target_send_23b_424590
        add esp, 0x10
        cmp eax, 0x1
        jnz L_42652a
    L_426521:
        mov eax, dword ptr [esi + 0x28]
        and ah, 0xfd
        mov dword ptr [esi + 0x28], eax
    L_42652a:
        push esi
        call motion_update_427010
        add esp, 0x4
        cmp eax, 0x1
        jnz L_426646
        fld dword ptr [esi + 0x178]
        fcomp dword ptr ds:[0x55c324]
        mov eax, 0xc
        mov dword ptr [esi + 0x174], ebx
        mov dword ptr [esi + 0x3c], eax
        mov dword ptr [esi + 0x38], eax
        mov dword ptr [esi + 0xc4], ebx
        mov dword ptr [esi + 0xc0], ebx
        fnstsw ax
        test ah, 0x1
        jnz L_426596
        mov eax, dword ptr [esi]
        add ebp, 0x18
        push ebx
        push ebp
        mov ecx, dword ptr [eax + 0xc8]
        push 0x13
        push ecx
        call dword ptr [input_dispatch]
        mov edx, dword ptr [esi]
        push ebx
        push ebx
        push 0x17
        mov eax, dword ptr [edx + 0xc8]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x20
    L_426596:
        mov eax, dword ptr [esi + 0xd8]
        cmp eax, ebx
        jl L_4265b3
        push eax
        call dword ptr [sample_stop_4f4c70]
        add esp, 0x4
        mov dword ptr [esi + 0xd8], 0xffffffff
    L_4265b3:
        push ebx
        push esi
        call unit_state_sound_421ec0
        jmp L_425bd4
    L_4265bf:
        cmp dword ptr [esi + 0x170], ebx
        jnz L_426659
        call dword ptr [frame_seconds_avg]
        fadd dword ptr [esi + 0x174]
        fst dword ptr [esi + 0x174]
        fcomp dword ptr ds:[0x55c308]
        fnstsw ax
        test ah, 0x41
        jnz L_426646
        mov eax, 0xb
        mov dword ptr [esi + 0x174], ebx
        mov dword ptr [esi + 0x3c], eax
        mov dword ptr [esi + 0x38], eax
        mov eax, dword ptr [esi + 0xd8]
        mov dword ptr [esi + 0x170], 0x1
        cmp eax, -0x1
        mov dword ptr [esi + 0xc4], ebx
        mov dword ptr [esi + 0xc0], ebx
        jnz L_426646
        mov ecx, dword ptr [esi]
        add ecx, 0x20
        push ecx
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000001
        jns L_426632
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_426632:
        add eax, 0x18f
        push eax
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        mov dword ptr [esi + 0xd8], eax
    L_426646:
        push esi
        call dword ptr [engine_noop]
        add esp, 0x4
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x28
        ret
    L_426659:
        push esi
        call motion_update_427010
        add esp, 0x4
        cmp eax, 0x1
        jnz L_426646
        fld dword ptr [esi + 0x178]
        fcomp dword ptr ds:[0x55c324]
        mov eax, 0xc
        mov dword ptr [esi + 0x174], ebx
        mov dword ptr [esi + 0x3c], eax
        mov dword ptr [esi + 0x38], eax
        mov dword ptr [esi + 0xc4], ebx
        mov dword ptr [esi + 0xc0], ebx
        fnstsw ax
        test ah, 0x1
        jnz L_4266c1
        mov edx, dword ptr [esi]
        add ebp, 0x18
        push ebx
        push ebp
        mov eax, dword ptr [edx + 0xc8]
        push 0x13
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [esi]
        push ebx
        push ebx
        push 0x17
        mov edx, dword ptr [ecx + 0xc8]
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x20
    L_4266c1:
        mov eax, dword ptr [esi + 0xd8]
        cmp eax, ebx
        jl L_4266de
        push eax
        call dword ptr [sample_stop_4f4c70]
        add esp, 0x4
        mov dword ptr [esi + 0xd8], 0xffffffff
    L_4266de:
        push ebx
        push esi
        call unit_state_sound_421ec0
        jmp L_425bd4
    L_4266ea:
        mov dword ptr [esi + 0x50], ebx
        mov al, byte ptr [ebp + 0x34]
        test al, 0x8
        jnz L_4269c4
        lea eax, dword ptr [esi + 0xc]
        push 0x1
        push eax
        add ebp, 0x18
        push ebx
        push ebx
        push ebp
        push esi
        call range_flag_update_4235f0
        add esp, 0x18
        cmp eax, 0x1
        jnz L_42674c
        mov dword ptr [esi + 0x3c], eax
        mov dword ptr [esi + 0x38], eax
        mov ecx, dword ptr [edi + 0xc8]
        push ebx
        push ebx
        push 0x17
        push ecx
        call dword ptr [input_dispatch]
        mov edx, dword ptr [esp + 0x54]
        push ebx
        push 0x1
        push ebp
        push esi
        push edx
        call move_to_point_step_424940
        add esp, 0x24
        cmp eax, 0x1
        jz L_4269c4
        cmp eax, 0x3
        jnz L_426daf
    L_42674c:
        mov eax, dword ptr [edi + 0xc8]
        push ebx
        push ebp
        push 0x15
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        mov eax, 0x5
        jmp L_426984
    L_426769:
        test byte ptr [ebp + 0x34], 0x8
        jnz L_4269c4
        mov ecx, dword ptr [ebp + 0xc]
        push ebx
        push ecx
        push 0x11a
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        cmp eax, ebx
        mov dword ptr [esp + 0x44], eax
        jnz L_42679c
        mov edx, dword ptr [ebp + 0xc]
        push edx
        jmp L_4269a4
    L_42679c:
        mov eax, dword ptr [esp + 0x44]
        push ebx
        push ebx
        push 0x21c
        mov ecx, dword ptr [eax + 0xcc]
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
        cmp eax, 0x1
        jnz L_4267c4
        mov edx, dword ptr [ebp + 0xc]
        push edx
        jmp L_4269a4
    L_4267c4:
        mov eax, dword ptr [ebp + 0x30]
        mov ecx, dword ptr [esp + 0x44]
        push eax
        push ecx
        push esi
        call dist2_less_4230e0
        add esp, 0xc
        cmp eax, 0x1
        push ebx
        jnz L_426872
        mov edx, dword ptr [esp + 0x48]
        push ebx
        push 0x234
        mov eax, dword ptr [edx + 0xcc]
        push eax
        call dword ptr [input_dispatch]
        mov edx, dword ptr [esp + 0x54]
        mov ecx, dword ptr [eax + 0xc]
        mov dword ptr [esp + 0x58], ecx
        add esp, 0x10
        fld dword ptr [edx + 0x84]
        fcomp dword ptr [esp + 0x48]
        fnstsw ax
        test ah, 0x1
        jz L_4269a0
        mov eax, dword ptr [esi]
        mov ebp, edx
        fld dword ptr [ebp + 0x20]
        fsub dword ptr [eax + 0x20]
        fstp dword ptr [esp + 0x2c]
        fld dword ptr [ebp + 0x24]
        fsub dword ptr [eax + 0x24]
        lea eax, dword ptr [esp + 0x2c]
        mov dword ptr [esp + 0x34], 0x0
        push eax
        fstp dword ptr [esp + 0x34]
        call dword ptr [vec3_normalize_53ca50]
        mov edx, dword ptr [edi + 0xc8]
        lea ecx, dword ptr [esp + 0x30]
        push ebx
        push ecx
        push 0x1f
        push edx
        fstp st
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esp + 0x5c]
        push eax
        push ebp
        push esi
        call ramp_value_84_4231c0
        add esp, 0x20
        mov eax, 0x13
        jmp L_426984
    L_426872:
        mov edx, dword ptr [esp + 0x48]
        jmp L_4269de
    L_42687b:
        test byte ptr [ebp + 0x34], 0x8
        jnz L_4269c4
        cmp dword ptr [ebp + 0x14], ebx
        jnz L_426daf
        mov ecx, dword ptr [ebp + 0xc]
        push ebx
        push ecx
        push 0x11a
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        cmp eax, ebx
        mov dword ptr [esp + 0x44], eax
        jnz L_4268b7
        mov edx, dword ptr [ebp + 0xc]
        push edx
        jmp L_4269a4
    L_4268b7:
        mov eax, dword ptr [esp + 0x44]
        push ebx
        push ebx
        push 0x21c
        mov ecx, dword ptr [eax + 0xcc]
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
        cmp eax, 0x1
        jnz L_4268df
        mov edx, dword ptr [ebp + 0xc]
        push edx
        jmp L_4269a4
    L_4268df:
        mov eax, dword ptr [ebp + 0x30]
        mov ecx, dword ptr [esp + 0x44]
        push eax
        push ecx
        push esi
        call dist2_less_4230e0
        add esp, 0xc
        cmp eax, 0x1
        push ebx
        jnz L_4269da
        mov edx, dword ptr [esp + 0x48]
        push ebx
        push 0x234
        mov eax, dword ptr [edx + 0xcc]
        push eax
        call dword ptr [input_dispatch]
        mov edx, dword ptr [esp + 0x54]
        mov ecx, dword ptr [eax + 0x18]
        mov dword ptr [esp + 0x58], ecx
        add esp, 0x10
        fld dword ptr [edx + 0x80]
        fcomp dword ptr [esp + 0x48]
        fnstsw ax
        test ah, 0x1
        jz L_4269a0
        mov eax, dword ptr [esi]
        mov ebp, edx
        fld dword ptr [ebp + 0x20]
        fsub dword ptr [eax + 0x20]
        fstp dword ptr [esp + 0x2c]
        fld dword ptr [ebp + 0x24]
        fsub dword ptr [eax + 0x24]
        lea eax, dword ptr [esp + 0x2c]
        mov dword ptr [esp + 0x34], 0x0
        push eax
        fstp dword ptr [esp + 0x34]
        call dword ptr [vec3_normalize_53ca50]
        mov edx, dword ptr [edi + 0xc8]
        lea ecx, dword ptr [esp + 0x30]
        push ebx
        push ecx
        push 0x1f
        push edx
        fstp st
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esp + 0x5c]
        push eax
        push ebp
        push esi
        call ramp_value_80_423120
        add esp, 0x20
        mov eax, 0x12
    L_426984:
        mov dword ptr [esi + 0x38], eax
        mov dword ptr [esi + 0x3c], eax
    L_42698a:
        mov dword ptr [esi + 0xc4], ebx
        mov dword ptr [esi + 0xc0], ebx
        pop edi
        pop esi
        pop ebp
        xor eax, eax
        pop ebx
        add esp, 0x28
        ret
    L_4269a0:
        mov ecx, dword ptr [ebp + 0xc]
        push ecx
    L_4269a4:
        push esi
        call list_remove_by_value_42cb20
        push esi
        mov dword ptr [esi + 0x1bc], ebx
        call list_first_value_42cac0
        add esp, 0xc
        cmp eax, ebx
        mov dword ptr [ebp + 0xc], eax
        jnz L_426daf
    L_4269c4:
        push edi
        call dword ptr [entry_pop_last_49afd0]
        add esp, 0x4
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x28
        ret
    L_4269da:
        mov edx, dword ptr [esp + 0x48]
    L_4269de:
        mov eax, dword ptr [edi + 0xc8]
        add edx, 0x20
        push edx
        push 0x15
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        mov eax, 0x5
        mov dword ptr [esi + 0x38], eax
        mov dword ptr [esi + 0x3c], eax
        mov dword ptr [esi + 0xc4], ebx
        mov dword ptr [esi + 0xc0], ebx
        mov dword ptr [esi + 0x1bc], ebx
        pop edi
        pop esi
        pop ebp
        xor eax, eax
        pop ebx
        add esp, 0x28
        ret
    L_426a1a:
        test byte ptr [ebp + 0x34], 0x8
        jz L_426a36
        push edi
        call dword ptr [entry_pop_last_49afd0]
        add esp, 0x4
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x28
        ret
    L_426a36:
        mov ecx, dword ptr [ebp + 0x10]
        push ecx
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        cmp eax, ebx
        jz L_426a60
        mov edx, dword ptr [eax + 0xcc]
        push ebx
        push ebx
        push 0x21c
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
        test eax, eax
        jz L_426a67
    L_426a60:
        mov dword ptr [esi + 0x70], 0xbf800000
    L_426a67:
        mov eax, dword ptr [esi + 0x74]
        dec eax
        jz L_426a8c
        sub eax, 0x2
        jnz L_426daf
        push edi
        call dword ptr [entry_pop_last_49afd0]
        add esp, 0x4
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x28
        ret
    L_426a8c:
        call dword ptr [frame_seconds_avg]
        fsubr dword ptr [esi + 0x70]
        fst dword ptr [esi + 0x70]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x1
        jz L_426daf
        mov dword ptr [esi + 0x74], 0x2
        jmp L_42698a
    L_426ab4:
        test byte ptr [ebp + 0x34], 0x8
        jz L_426ad0
        push edi
        call dword ptr [entry_pop_last_49afd0]
        add esp, 0x4
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x28
        ret
    L_426ad0:
        mov eax, dword ptr [esi + 0x28]
        test ah, 0x80
        jnz L_426aee
        push edi
        call dword ptr [entry_pop_last_49afd0]
        add esp, 0x4
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x28
        ret
    L_426aee:
        mov dword ptr [esi + 0x3c], ecx
        mov dword ptr [esi + 0x38], 0x1c
        mov dword ptr [esi + 0x48], ebx
        pop edi
        pop esi
        pop ebp
        xor eax, eax
        pop ebx
        add esp, 0x28
        ret
    L_426b05:
        test byte ptr [ebp + 0x34], 0x8
        jz L_426b21
        push edi
        call dword ptr [entry_pop_last_49afd0]
        add esp, 0x4
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x28
        ret
    L_426b21:
        test dword ptr [esi + 0x28], 0x800000
        jz L_426b69
        cmp dword ptr [ebp + 0x14], ebx
        jnz L_426daf
        call dword ptr [frame_seconds_avg]
        fadd dword ptr [esi + 0x70]
        mov eax, 0x18
        push ebp
        push esi
        mov dword ptr [esi + 0x3c], eax
        mov dword ptr [esi + 0x38], eax
        mov dword ptr [esi + 0xc4], ebx
        fstp dword ptr [esi + 0x70]
        mov dword ptr [esi + 0xc0], ebx
        call unit_aim_nearest_42ad40
        add esp, 0x8
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x28
        ret
    L_426b69:
        mov eax, dword ptr [edi + 0xc4]
        lea ecx, dword ptr [ebp + 0x18]
        mov dword ptr [esp + 0x44], ecx
        fld dword ptr [eax + 0x1c]
        fsub dword ptr [ecx]
        fld dword ptr [eax + 0x20]
        fsub dword ptr [ebp + 0x1c]
        fld dword ptr [eax + 0x24]
        fsub dword ptr [ebp + 0x20]
        fld st
        fmul st, st(1)
        fld st(2)
        fmul st, st(3)
        faddp st(1), st
        fld st(3)
        fmul st, st(4)
        faddp st(1), st
        fcomp dword ptr ds:[0x55c404]
        fstp st
        fnstsw ax
        fstp st
        test ah, 0x1
        fstp st
        jz L_426cd0
        mov eax, 0x1
        mov dword ptr [esi + 0x3c], eax
        mov dword ptr [esi + 0x38], eax
        mov eax, dword ptr [ebp + 0xc]
        push eax
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        cmp eax, ebx
        mov dword ptr [esp + 0x44], eax
        jz L_426ca2
        mov ecx, eax
        push ebx
        push ebx
        push 0x1c17
        mov edx, dword ptr [ecx + 0xcc]
        push edx
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [eax]
        push ebx
        mov dword ptr [esp + 0x40], ecx
        lea ecx, dword ptr [esp + 0x40]
        mov edx, dword ptr [eax + 0x4]
        push ecx
        mov dword ptr [esp + 0x48], edx
        mov edx, dword ptr [edi + 0xc8]
        mov eax, dword ptr [eax + 0x8]
        push 0x1f
        push edx
        mov dword ptr [esp + 0x54], eax
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esp + 0x64]
        push ebx
        push ebx
        push 0x1c16
        mov ecx, dword ptr [eax + 0xcc]
        push ecx
        call dword ptr [input_dispatch]
        mov edx, dword ptr [eax]
        push ebx
        mov dword ptr [esp + 0x60], edx
        mov ecx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x64], ecx
        mov ecx, dword ptr [edi + 0xc8]
        mov edx, dword ptr [eax + 0x8]
        lea eax, dword ptr [esp + 0x60]
        push eax
        push 0x13
        push ecx
        mov dword ptr [esp + 0x74], edx
        call dword ptr [input_dispatch]
        mov eax, dword ptr [ebp + 0x14]
        add esp, 0x40
        cmp eax, ebx
        jz L_426ca2
        mov edx, dword ptr [esi]
        push ebx
        push ebx
        push 0x228
        mov eax, dword ptr [edx + 0xcc]
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [esi]
        mov eax, dword ptr [esp + 0x54]
        push ebx
        mov edx, dword ptr [ecx + 0x14]
        mov ecx, dword ptr [eax + 0xcc]
        push edx
        push 0x1c21
        push ecx
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esi]
        add esp, 0x20
        mov edx, dword ptr [eax + 0x18]
        and edx, 0xff7fffff
        mov dword ptr [eax + 0x18], edx
        mov eax, dword ptr [esi]
        and dword ptr [eax + 0x18], 0xffbfffff
    L_426ca2:
        mov edi, dword ptr [esi + 0x28]
        mov edx, dword ptr [esi]
        or edi, 0x800000
        mov dword ptr [esi + 0x74], ebx
        mov dword ptr [esi + 0x28], edi
        mov dword ptr [esi + 0x70], ebx
        mov eax, dword ptr [edx + 0xc4]
        push ebx
        push eax
        call dword ptr [flag7c_bit8_update_49eb90]
        add esp, 0x8
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x28
        ret
    L_426cd0:
        mov dword ptr [esi + 0xc4], ebx
        mov dword ptr [esi + 0xc0], ebx
        mov ecx, dword ptr [edi + 0xc8]
        push ebx
        mov ebx, dword ptr [esp + 0x48]
        push ebx
        push 0x15
        push ecx
        call dword ptr [input_dispatch]
        push ebx
        push esi
        call dword ptr [dispatch_by_mode64_429e90]
        add esp, 0x18
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x28
        ret
    L_426d04:
        mov dword ptr [esi + 0x3c], ecx
        mov dword ptr [esi + 0x38], ecx
        cmp dword ptr [ebp + 0x14], ebx
        jz L_426daf
        call dword ptr [frame_seconds_avg]
        fsubr dword ptr [ebp + 0x30]
        fst dword ptr [ebp + 0x30]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jz L_426daf
        push edi
        call dword ptr [entry_pop_last_49afd0]
        add esp, 0x4
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x28
        ret
    L_426d45:
        test byte ptr [ebp + 0x34], 0x8
        jz L_426d61
    L_426d4b:
        push edi
        call dword ptr [entry_pop_last_49afd0]
        add esp, 0x4
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x28
        ret
    L_426d61:
        mov dword ptr [esi + 0x3c], ecx
        mov dword ptr [esi + 0x38], ecx
        pop edi
        pop esi
        pop ebp
        xor eax, eax
        pop ebx
        add esp, 0x28
        ret
    L_426d71:
        mov ebp, 0x1
        push ebx
        mov dword ptr [esi + 0x38], ebp
        mov dword ptr [esi + 0x3c], ebp
        mov edx, dword ptr [edi + 0xc8]
        push ebx
        push 0x17
        push edx
        call dword ptr [input_dispatch]
        push ebx
        push ebx
        push esi
        call target_find_nearest_423260
        add esp, 0x1c
        cmp eax, ebx
        jz L_426daf
    L_426d9b:
        mov edx, dword ptr [esp + 0x44]
        lea ecx, dword ptr [esi + 0xc]
        push ebp
        push ecx
        push eax
        push esi
        push edx
        call cmd_target_step_4241d0
        add esp, 0x14
    L_426daf:
        pop edi
        pop esi
        pop ebp
        xor eax, eax
        pop ebx
        add esp, 0x28
        ret
    }
}
RE_HOOK(0x424f70, unit_command_update_424f70, "83 ec 28 53 55 56 8b 74 24 44");

// ---- Welle 21, Paket 0: Funktionen mit Sprungtabellen als naked asm 1:1 ----
namespace {
auto* const spw_list_set_fields_5404a0 =
    re::orig<int __cdecl(uint8_t* p, uint32_t* list, uint32_t a, uint32_t b, int d, int f)>(0x5404a0);
auto* const vec3_dist_sq_53c960 = re::orig<double __cdecl(const float*, const float*)>(0x53c960);
}  // namespace

// Rückruf der Animationsereignisse (eingetragen von 0x4212e0): ev[0] Einheit, ev[1] % 70 Ereignis (Bytetabelle
// 0x421264, Sprungtabelle 0x421218). Wählt je nach Zustand +0x3c/+0x38, Klasse und crt_rand die Animationen +0xa8/+0xa4
// (table_entry_at_423040, teils Tabelle 0x4212bc, im Listing fehlende Ziele 0x420c6e bis 0x420ce5 aus der Exe ergänzt),
// setzt sie über spw_list_set_fields_5404a0/spw_set_slot_speed und yaw_sincos_set_420980. Rückgabe: EAX wie im
// Original. Ablauf als naked asm 1:1 (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen; abweichend nur
// DS-Präfix, call über Zeiger bzw. direkt und Sprungtabellen als cmp/je-Kette).
// FUNCTION: STTA 0x420a00
__declspec(naked) int __cdecl unit_anim_event_cb_420a00(int /*a1*/, int* /*ev*/) {
    __asm {
        push ecx
        mov eax, dword ptr [esp + 0xc]
        push ebx
        push ebp
        push esi
        mov esi, dword ptr [eax]
        mov eax, dword ptr [eax + 0x4]
        xor edx, edx
        mov ecx, 0x46
        div ecx
        push edi
        push 0x0
        push 0x0
        push 0x216
        mov ebx, edx
        mov edx, dword ptr [esi]
        mov eax, dword ptr [edx + 0xcc]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        xor edi, edi
        cmp ebx, 0x44
        mov dword ptr [esp + 0x10], eax
        ja L_42117a
        xor ecx, ecx
        mov cl, byte ptr [ebx + re_sw_421264]
        cmp ecx, 0
        je L_420a51
        cmp ecx, 1
        je L_420fd7
        cmp ecx, 2
        je L_420dad
        cmp ecx, 3
        je L_420e70
        cmp ecx, 4
        je L_421188
        cmp ecx, 5
        je L_420d9e
        cmp ecx, 6
        je L_420fc8
        cmp ecx, 7
        je L_420cfe
        cmp ecx, 8
        je L_420b63
        cmp ecx, 9
        je L_420bac
        cmp ecx, 10
        je L_4210a3
        cmp ecx, 11
        je L_4210de
        cmp ecx, 12
        je L_421115
        cmp ecx, 13
        je L_42100d
        cmp ecx, 14
        je L_420f09
        cmp ecx, 15
        je L_420f5d
        cmp ecx, 16
        je L_420f6e
        cmp ecx, 17
        je L_42114e
        cmp ecx, 18
        je L_42117a
        int 3  // Sprungtabelle 0x421218 (19 Einträge), ecx vorher geprüft
    L_420a51:
        mov eax, dword ptr [esi + 0x3c]
        mov ebp, 0x1
        cmp eax, ebp
        jnz L_42117a
        cmp dword ptr [esi + 0x38], ebp
        jnz L_42117a
        test byte ptr [esi + 0x64], 0x3
        jz L_42117a
        fld dword ptr [esi + 0x48]
        fcomp dword ptr ds:[0x55c344]
        fnstsw ax
        test ah, 0x41
        jnz L_420a93
        fld dword ptr [esi + 0x48]
        fsub dword ptr ds:[0x55c344]
        inc dword ptr [esi + 0x50]
        fstp dword ptr [esi + 0x48]
    L_420a93:
        mov eax, dword ptr [esi + 0x50]
        cmp eax, 0x3
        jnz L_420aef
        push 0x18
        push esi
        call table_entry_at_423040
        push 0x18
        push esi
        mov dword ptr [esi + 0xa8], eax
        call table_entry_at_423040
        add esp, 0x10
        mov dword ptr [esi + 0xa4], eax
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x1f4
        idiv ecx
        cmp edx, ebp
        jge L_420ae8
        mov edx, dword ptr [esi]
        push 0x0
        push 0x1000
        push 0x283
        mov eax, dword ptr [edx + 0xcc]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_420ae8:
        mov edi, ebp
        jmp L_421188
    L_420aef:
        jge L_421188
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000003
        jns L_420b06
        dec eax
        or eax, 0xfffffffc
        inc eax
    L_420b06:
        cmp eax, ebx
        jnz L_420b1f
    L_420b0a:
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000003
        jns L_420b1b
        dec eax
        or eax, 0xfffffffc
        inc eax
    L_420b1b:
        cmp eax, ebx
        jz L_420b0a
    L_420b1f:
        cmp eax, 0x3
        ja L_420b3d
        cmp eax, 0
        je L_420b3d
        cmp eax, 1
        je L_420b2b
        cmp eax, 2
        je L_420b2f
        cmp eax, 3
        je L_420b36
        int 3  // Sprungtabelle 0x4212ac (4 Einträge), eax vorher geprüft
    L_420b2b:
        mov edi, ebp
        jmp L_420b3f
    L_420b2f:
        mov edi, 0x2
        jmp L_420b3f
    L_420b36:
        mov edi, 0x3
        jmp L_420b3f
    L_420b3d:
        xor edi, edi
    L_420b3f:
        push edi
        push esi
        call table_entry_at_423040
        push edi
        push esi
        mov dword ptr [esi + 0xa8], eax
        call table_entry_at_423040
        add esp, 0x10
        mov dword ptr [esi + 0xa4], eax
        mov edi, ebp
        jmp L_421188
    L_420b63:
        mov eax, dword ptr [esi + 0x3c]
        mov ebx, 0x1
        cmp eax, ebx
        jnz L_42117a
        cmp dword ptr [esi + 0x38], ebx
        jnz L_42117a
        test byte ptr [esi + 0x64], 0x3
        jz L_42117a
        push 0x19
        push esi
        call table_entry_at_423040
        mov dword ptr [esi + 0xa8], eax
        push 0x19
    L_420b96:
        push esi
        call table_entry_at_423040
        add esp, 0x10
        mov dword ptr [esi + 0xa4], eax
        mov edi, ebx
        jmp L_421188
    L_420bac:
        mov eax, dword ptr [esi + 0x3c]
        mov ebx, 0x1
        cmp eax, ebx
        jnz L_42117a
        cmp dword ptr [esi + 0x38], ebx
        jnz L_42117a
        mov ecx, dword ptr [esi]
        mov edx, dword ptr [ecx + 0x1c]
        push edx
        call dword ptr [id_in_set_41f960]
        add esp, 0x4
        cmp eax, ebx
        jnz L_420bde
        mov edi, 0x3
        jmp L_420c12
    L_420bde:
        mov eax, dword ptr [esi]
        mov ecx, dword ptr [eax + 0x1c]
        push ecx
        call dword ptr [id_in_set_41f9b0]
        add esp, 0x4
        cmp eax, ebx
        jnz L_420bf7
        mov edi, 0x4
        jmp L_420c12
    L_420bf7:
        mov edx, dword ptr [esi]
        mov eax, dword ptr [edx + 0x1c]
        push eax
        call dword ptr [id_in_set_41f9f0]
        mov edi, eax
        add esp, 0x4
        dec edi
        neg edi
        sbb edi, edi
        and edi, 0xfffffffb
        add edi, 0x6
    L_420c12:
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x3e8
        idiv ecx
        cmp edx, 0x3de
        jnc L_420c3e
        call dword ptr [crt_rand_54e0bf]
        xor edx, edx
        div edi
        cmp edx, 0x4
        jz L_420c3a
        cmp edx, 0x5
        jnz L_420c65
    L_420c3a:
        xor edx, edx
        jmp L_420c67
    L_420c3e:
        cmp edi, 0x6
        jnz L_420c62
        call dword ptr [crt_rand_54e0bf]
        mov edx, eax
        and edx, 0x80000001
        jns L_420c57
        dec edx
        or edx, 0xfffffffe
        inc edx
    L_420c57:
        neg edx
        sbb edx, edx
        neg edx
        add edx, 0x4
        jmp L_420c67
    L_420c62:
        cmp edx, 0x5
    L_420c65:
        ja L_420ce6
    L_420c67:
        cmp edx, 0
        je L_420ce6
        cmp edx, 1
        je L_420c6e
        cmp edx, 2
        je L_420c86
        cmp edx, 3
        je L_420c9e
        cmp edx, 4
        je L_420cb6
        cmp edx, 5
        je L_420cce
        int 3  // Sprungtabelle 0x4212bc (6 Einträge), edx vorher geprüft
    L_420c6e:
        mov edi, 0x1e
        push edi
        push esi
        call table_entry_at_423040
        mov dword ptr [esi + 0xa8], eax
        push edi
        jmp L_420b96
    L_420c86:
        mov edi, 0x1f
        push edi
        push esi
        call table_entry_at_423040
        mov dword ptr [esi + 0xa8], eax
        push edi
        jmp L_420b96
    L_420c9e:
        mov edi, 0x1a
        push edi
        push esi
        call table_entry_at_423040
        mov dword ptr [esi + 0xa8], eax
        push edi
        jmp L_420b96
    L_420cb6:
        mov edi, 0x1b
        push edi
        push esi
        call table_entry_at_423040
        mov dword ptr [esi + 0xa8], eax
        push edi
        jmp L_420b96
    L_420cce:
        mov edi, 0x1d
        push edi
        push esi
        call table_entry_at_423040
        mov dword ptr [esi + 0xa8], eax
        push edi
        jmp L_420b96
    L_420ce6:
        mov edi, 0x19
        push edi
        push esi
        call table_entry_at_423040
        mov dword ptr [esi + 0xa8], eax
        push edi
        jmp L_420b96
    L_420cfe:
        mov eax, dword ptr [esi + 0x3c]
        mov ebx, 0x1
        cmp eax, ebx
        jnz L_42117a
        cmp dword ptr [esi + 0x38], ebx
        jnz L_42117a
        test byte ptr [esi + 0x64], 0x3
        jnz L_42117a
        fld dword ptr [esi + 0x48]
        fcomp dword ptr ds:[0x55c344]
        fnstsw ax
        test ah, 0x41
        jnz L_420d40
        fld dword ptr [esi + 0x48]
        fsub dword ptr ds:[0x55c344]
        inc dword ptr [esi + 0x50]
        fstp dword ptr [esi + 0x48]
    L_420d40:
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x3
        idiv ecx
        sub edx, 0x0
        jz L_420d86
        dec edx
        jz L_420d6e
        mov edi, 0x17
        dec edx
        push edi
        push esi
        call table_entry_at_423040
        mov dword ptr [esi + 0xa8], eax
        push edi
        jmp L_420b96
    L_420d6e:
        mov edi, 0x16
        push edi
        push esi
        call table_entry_at_423040
        mov dword ptr [esi + 0xa8], eax
        push edi
        jmp L_420b96
    L_420d86:
        mov edi, 0x15
        push edi
        push esi
        call table_entry_at_423040
        mov dword ptr [esi + 0xa8], eax
        push edi
        jmp L_420b96
    L_420d9e:
        mov dword ptr [esi + 0xc0], 0x0
        jmp L_421188
    L_420dad:
        mov eax, dword ptr [esi + 0x3c]
        mov ebp, 0x9
        cmp eax, ebp
        jz L_420e2a
        cmp eax, 0x8
        jz L_420e2a
        mov ecx, dword ptr [esi + 0x44]
        mov eax, 0xf
        mov ebp, 0x1
        cmp ecx, eax
        mov dword ptr [esi + 0x3c], ebp
        mov dword ptr [esi + 0x38], ebp
        jnz L_420e0e
        xor ebx, ebx
        mov dword ptr [esi + 0x3c], eax
        push ebx
        push 0x26
        push esi
        mov dword ptr [esi + 0x38], eax
        call table_entry_at_423040
        mov edx, dword ptr [esp + 0x1c]
        add esp, 0x8
        push eax
        push edx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        add esp, 0xc
        mov dword ptr [esi + 0x74], ebx
        mov dword ptr [esi + 0x4c], ebp
        mov dword ptr [esi + 0xc4], ebx
        mov dword ptr [esi + 0xc0], ebx
        jmp L_421188
    L_420e0e:
        xor ebx, ebx
        mov dword ptr [esi + 0x3c], ebp
        mov dword ptr [esi + 0x38], ebp
        mov dword ptr [esi + 0x4c], ebp
        mov dword ptr [esi + 0xc4], ebx
        mov dword ptr [esi + 0xc0], ebx
        jmp L_421188
    L_420e2a:
        mov eax, dword ptr [esi]
        mov ecx, dword ptr [eax + 0x1c]
        push ecx
        call id_class_41fae0
        add esp, 0x4
        cmp eax, 0x3
        jz L_420e4a
        mov dword ptr [esi + 0x3c], ebp
        mov dword ptr [esi + 0x38], ebp
        xor edi, edi
        jmp L_421188
    L_420e4a:
        push 0xa
        push esi
        call table_entry_at_423040
        push 0xa
        push esi
        mov dword ptr [esi + 0xa8], eax
        call table_entry_at_423040
        add esp, 0x10
        mov dword ptr [esi + 0xa4], eax
        xor edi, edi
        jmp L_421188
    L_420e70:
        mov edx, dword ptr [esi]
        mov ebp, 0x9
        mov dword ptr [esi + 0x3c], ebp
        mov dword ptr [esi + 0x38], ebp
        mov eax, dword ptr [edx + 0xc4]
        push 0x0
        push eax
        call dword ptr [flag7c_bit8_update_49eb90]
        mov ecx, dword ptr [esi]
        push 0x0
        mov edx, dword ptr [ecx + 0xc4]
        push edx
        call dword ptr [flag7c_bit10_update_49ebc0]
        mov eax, dword ptr [esi]
        mov ecx, dword ptr [eax + 0x1c]
        push ecx
        call id_class_41fae0
        add esp, 0x14
        cmp eax, 0x3
        jnz L_420edf
        lea edi, dword ptr [ebx + 0x1]
        push edi
        push esi
        call table_entry_at_423040
        push edi
        push esi
        mov dword ptr [esi + 0xa8], eax
        call table_entry_at_423040
        add esp, 0x10
        mov dword ptr [esi + 0xa4], eax
        mov dword ptr [esi + 0x48], 0x0
        mov edi, 0x1
        jmp L_421188
    L_420edf:
        mov ecx, dword ptr [esi]
        mov eax, dword ptr [ecx + 0x1c]
        cmp eax, 0x75
        jz L_420ef2
        cmp eax, 0x74
        jnz L_421188
    L_420ef2:
        mov edx, dword ptr [ecx + 0xc4]
        push 0x1
        push edx
        call dword ptr [flag7c_bit10_update_49ebc0]
        add esp, 0x8
        pop edi
        pop esi
        pop ebp
        pop ebx
        pop ecx
        ret
    L_420f09:
        mov al, byte ptr [esi + 0x28]
        mov edi, 0x1
        test al, 0x1
        jnz L_420f39
    L_420f15:
        push 0x3f
        push esi
        call table_entry_at_423040
        push 0x3f
        push esi
        mov dword ptr [esi + 0xa8], eax
        call table_entry_at_423040
        add esp, 0x10
        mov dword ptr [esi + 0xa4], eax
        jmp L_421188
    L_420f39:
        push 0x3e
        push esi
        call table_entry_at_423040
        push 0x3e
        push esi
        mov dword ptr [esi + 0xa8], eax
        call table_entry_at_423040
        add esp, 0x10
        mov dword ptr [esi + 0xa4], eax
        jmp L_421188
    L_420f5d:
        test byte ptr [esi + 0x28], 0x1
        jnz L_421188
        mov edi, 0x1
        jmp L_420f15
    L_420f6e:
        mov eax, dword ptr [esi]
        fld dword ptr [eax + 0x80]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jz L_420f9e
        push 0x0
        push esi
        call obj_spawn_once_8000_4201d0
        mov ebp, 0x9
        add esp, 0x8
        mov dword ptr [esi + 0x3c], ebp
        mov dword ptr [esi + 0x38], ebp
        jmp L_421188
    L_420f9e:
        mov edi, 0x1
        push 0x0
        push esi
        mov dword ptr [esi + 0x3c], edi
        mov dword ptr [esi + 0x38], edi
        call table_entry_at_423040
        push 0x0
        push esi
        mov dword ptr [esi + 0xa8], eax
        call table_entry_at_423040
        add esp, 0x10
        mov dword ptr [esi + 0xa4], eax
    L_420fc8:
        mov dword ptr [esi + 0xc4], 0x0
        jmp L_421188
    L_420fd7:
        fld dword ptr [esi + 0x80]
        fcomp dword ptr ds:[0x55c32c]
        fnstsw ax
        test ah, 0x1
        jnz L_4211ac
        mov eax, dword ptr [esi + 0x28]
        test ah, 0x80
        jnz L_4211ac
        xor eax, eax
        mov dword ptr [esi + 0xc0], eax
        mov dword ptr [esi + 0xc4], eax
        jmp L_421188
    L_42100d:
        mov eax, dword ptr [esi + 0x170]
        xor ecx, ecx
        cmp eax, ecx
        jnz L_421029
        mov dword ptr [esi + 0x170], 0x1
        mov dword ptr [esi + 0x174], ecx
    L_421029:
        mov eax, 0xb
        push 0x3b
        push esi
        mov dword ptr [esi + 0x3c], eax
        mov dword ptr [esi + 0x38], eax
        mov dword ptr [esi + 0xc4], ecx
        mov dword ptr [esi + 0xc0], ecx
        mov edi, 0x1
        call table_entry_at_423040
        push 0x3b
        push esi
        mov dword ptr [esi + 0xa8], eax
        call table_entry_at_423040
        mov dword ptr [esi + 0xa4], eax
        mov eax, dword ptr [esi + 0xd8]
        add esp, 0x10
        cmp eax, -0x1
        jnz L_421188
        mov ecx, dword ptr [esi]
        add ecx, 0x20
        push ecx
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000001
        jns L_42108a
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_42108a:
        add eax, 0x18f
        push eax
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        mov dword ptr [esi + 0xd8], eax
        jmp L_421188
    L_4210a3:
        xor ebx, ebx
        mov edi, 0x1
        push ebx
        push esi
        mov dword ptr [esi + 0x3c], edi
        mov dword ptr [esi + 0x38], edi
        mov dword ptr [esi + 0xc4], ebx
        mov dword ptr [esi + 0xc0], ebx
        call table_entry_at_423040
        push ebx
        push esi
        mov dword ptr [esi + 0xa8], eax
        call table_entry_at_423040
        add esp, 0x10
        mov dword ptr [esi + 0xa4], eax
        jmp L_421188
    L_4210de:
        mov edi, 0x1
        xor eax, eax
        push 0x27
        push esi
        mov dword ptr [esi + 0x74], edi
        mov dword ptr [esi + 0xc4], eax
        mov dword ptr [esi + 0xc0], eax
        call table_entry_at_423040
        push 0x27
        push esi
        mov dword ptr [esi + 0xa8], eax
        call table_entry_at_423040
        add esp, 0x10
        mov dword ptr [esi + 0xa4], eax
        jmp L_421188
    L_421115:
        xor ebx, ebx
        mov dword ptr [esi + 0x74], 0x3
        push ebx
        push esi
        mov dword ptr [esi + 0xc4], ebx
        mov dword ptr [esi + 0xc0], ebx
        mov edi, 0x1
        call table_entry_at_423040
        push ebx
        push esi
        mov dword ptr [esi + 0xa8], eax
        call table_entry_at_423040
        add esp, 0x10
        mov dword ptr [esi + 0xa4], eax
        jmp L_421188
    L_42114e:
        mov edi, 0x1
        push 0x0
        push esi
        mov dword ptr [esi + 0x3c], edi
        mov dword ptr [esi + 0x38], edi
        call table_entry_at_423040
        push 0x0
        push esi
        mov dword ptr [esi + 0xa8], eax
        call table_entry_at_423040
        add esp, 0x10
        mov dword ptr [esi + 0xa4], eax
        jmp L_421188
    L_42117a:
        xor eax, eax
        mov dword ptr [esi + 0xc4], eax
        mov dword ptr [esi + 0xc0], eax
    L_421188:
        mov edx, dword ptr [esp + 0x1c]
        mov ecx, dword ptr [esi + 0x9c]
        push 0x0
        mov eax, dword ptr [edx + 0x4]
        mov edx, dword ptr [ecx + eax*4]
        mov eax, dword ptr [esp + 0x14]
        push edx
        push eax
        call dword ptr [spw_field_set_float_scaled_5402d0]
        add esp, 0xc
        test edi, edi
        jz L_42120f
    L_4211ac:
        mov ebp, dword ptr [esp + 0x10]
        push ebp
        push esi
        call yaw_sincos_set_420980
        mov ebx, dword ptr [esi + 0xa8]
        mov ecx, dword ptr [esi + 0xb0]
        mov edi, dword ptr [esi + 0xa4]
        push 0x0
        push 0x53f5d0
        push -0x1
        push ebx
        push ecx
        push ebp
        call dword ptr [spw_list_set_fields_5404a0]
        push 0x3f800000
        push ebx
        push ebp
        call dword ptr [spw_set_slot_speed]
        mov edx, dword ptr [esi + 0xac]
        push 0x0
        push 0x53f5d0
        push -0x1
        push edi
        push edx
        push ebp
        call dword ptr [spw_list_set_fields_5404a0]
        add esp, 0x44
        push 0x3f800000
        push edi
        push ebp
        call dword ptr [spw_set_slot_speed]
        add esp, 0xc
    L_42120f:
        pop edi
        pop esi
        pop ebp
        pop ebx
        pop ecx
        ret
    }
}
RE_HOOK(0x420a00, unit_anim_event_cb_420a00, "51 8b 44 24 0c 53 55 56");

// Animationszustand der Einheit p3 nachführen: Richtung zum Ziel, Zustand +0x3c (Tabelle 0x421de4, 25 Fälle) und
// Folgezustand +0x38 (Tabelle 0x421e48, 29 Fälle) wählen Animationen +0xa8/+0xa4 und Geschwindigkeit, Töne über
// unit_state_sound_421ec0, Abstand über vec3_dist_sq_53c960/sqrt_guarded_53c9f0. Rückgabe: EAX wie im Original.
// Ablauf als naked asm 1:1 (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen; abweichend nur DS-Präfix,
// call über Zeiger bzw. direkt und Sprungtabellen als cmp/je-Kette).
// FUNCTION: STTA 0x4213a0
__declspec(naked) int __cdecl unit_anim_state_update_4213a0(int, int, void*) {
    __asm {
        sub esp, 0x10
        push ebx
        push ebp
        mov ebp, dword ptr [esp + 0x20]
        push esi
        mov esi, dword ptr [esp + 0x28]
        push edi
        mov ebx, 0x1
        xor edi, edi
        mov eax, dword ptr [esi + 0x3c]
        mov dword ptr [esp + 0x10], 0x3f800000
        cmp eax, ebx
        jz L_4213d3
        cmp eax, 0x12
        jz L_4213d3
        cmp eax, 0x13
        jnz L_421563
    L_4213d3:
        mov eax, dword ptr [esi]
        mov ecx, dword ptr [eax + 0xc4]
        fld dword ptr [ecx + 0x28]
        fsub dword ptr [ecx + 0x1c]
        fstp dword ptr [esp + 0x14]
        mov ecx, dword ptr [eax + 0xc4]
        fld dword ptr [ecx + 0x2c]
        fsub dword ptr [ecx + 0x20]
        fstp dword ptr [esp + 0x18]
        mov eax, dword ptr [eax + 0xc4]
        fld dword ptr [eax + 0x30]
        fsub dword ptr [eax + 0x24]
        lea eax, dword ptr [esp + 0x14]
        push eax
        fstp dword ptr [esp + 0x20]
        call dword ptr [vec3_normalize_53ca50]
        fstp dword ptr [esp + 0x30]
        call dword ptr [frame_rate_avg]
        mov ecx, dword ptr [esi]
        fmul dword ptr [esp + 0x30]
        mov edx, dword ptr [ecx + 0x1c]
        push edx
        fstp dword ptr [esp + 0x34]
        call dword ptr [id_in_set_41f960]
        fld dword ptr [esp + 0x34]
        fcomp dword ptr ds:[0x55c3f4]
        add esp, 0x8
        test eax, eax
        fnstsw ax
        jnz L_4214a5
        test ah, 0x41
        jnz L_421563
        mov eax, dword ptr [esi]
        fld dword ptr [esp + 0x1c]
        mov eax, dword ptr [eax + 0xc4]
        fmul dword ptr [eax + 0x5c]
        fld dword ptr [esp + 0x18]
        fmul dword ptr [eax + 0x58]
        faddp st(1), st
        fld dword ptr [esp + 0x14]
        fmul dword ptr [eax + 0x54]
        faddp st(1), st
        fcom dword ptr ds:[0x55c420]
        fnstsw ax
        test ah, 0x41
        jnz L_42147b
        fstp st
        push 0x41
        jmp L_4214de
    L_42147b:
        fcomp dword ptr ds:[0x55c41c]
        fnstsw ax
        test ah, 0x1
        jz L_42148c
        push 0x41
        jmp L_4214de
    L_42148c:
        fld dword ptr [esp + 0x18]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jnz L_4214a1
        push 0x42
        jmp L_4214de
    L_4214a1:
        push 0x43
        jmp L_4214de
    L_4214a5:
        test ah, 0x41
        jnz L_421563
        mov ecx, dword ptr [esi]
        fld dword ptr [esp + 0x1c]
        mov eax, dword ptr [ecx + 0xc4]
        fmul dword ptr [eax + 0x5c]
        fld dword ptr [esp + 0x18]
        fmul dword ptr [eax + 0x58]
        faddp st(1), st
        fld dword ptr [esp + 0x14]
        fmul dword ptr [eax + 0x54]
        faddp st(1), st
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jnz L_4214f5
        push 0x13
    L_4214de:
        push esi
        call table_entry_at_423040
        mov edi, eax
        mov eax, dword ptr [esi + 0xa8]
        add esp, 0x8
        cmp eax, edi
        jz L_421518
        jmp L_42150c
    L_4214f5:
        push 0x14
        push esi
        call table_entry_at_423040
        mov edi, eax
        mov eax, dword ptr [esi + 0xa8]
        add esp, 0x8
        cmp eax, edi
        jz L_421518
    L_42150c:
        push 0x0
        push edi
        push ebp
        call dword ptr [spw_field_set_float_scaled_5402d0]
        add esp, 0xc
    L_421518:
        fld dword ptr [esp + 0x2c]
        fmul dword ptr ds:[0x55c418]
        mov dword ptr [esi + 0xa8], edi
        mov dword ptr [esi + 0xc4], 0x0
        mov edi, ebx
        mov dword ptr [esi + 0xcc], 0x0
        fst dword ptr [esp + 0x10]
        fcomp dword ptr ds:[0x55c30c]
        fnstsw ax
        test ah, 0x41
        jnz L_421557
        mov dword ptr [esp + 0x10], 0x3f800000
    L_421557:
        mov edx, dword ptr [esi + 0xa8]
        mov dword ptr [esi + 0xa4], edx
    L_421563:
        cmp dword ptr [esi + 0x3c], 0x4
        jz L_42159b
        fld dword ptr [esi + 0xcc]
        fcomp dword ptr ds:[0x55c360]
        fnstsw ax
        test ah, 0x1
        jz L_42159b
        mov eax, dword ptr [esi + 0xa8]
        mov dword ptr [esi + 0xa4], eax
        call dword ptr [frame_seconds_avg]
        fadd dword ptr [esi + 0xcc]
        mov edi, ebx
        fstp dword ptr [esi + 0xcc]
    L_42159b:
        fld dword ptr [esi + 0x80]
        fcomp dword ptr ds:[0x55c32c]
        fnstsw ax
        test ah, 0x1
        jnz L_4215ca
        mov eax, dword ptr [esi + 0x28]
        test ah, 0x80
        jnz L_4215ca
        xor eax, eax
        mov dword ptr [ebp + 0x114], eax
        mov dword ptr [ebp + 0x118], eax
        mov dword ptr [ebp + 0x11c], eax
    L_4215ca:
        mov eax, dword ptr [esi + 0xc4]
        mov ebp, 0x9
        test eax, eax
        jnz L_4215dd
        test edi, edi
        jz L_4215e6
    L_4215dd:
        cmp dword ptr [esi + 0x7c], ebx
        jnz L_421a7d
    L_4215e6:
        mov eax, dword ptr [esi + 0x3c]
        dec eax
        cmp eax, 0x18
        ja L_421a7d
        cmp eax, 0
        je L_4215fa
        cmp eax, 1
        je L_421a7d
        cmp eax, 2
        je L_421a7d
        cmp eax, 3
        je L_421680
        cmp eax, 4
        je L_4216cc
        cmp eax, 5
        je L_42188c
        cmp eax, 6
        je L_4218bc
        cmp eax, 7
        je L_42193f
        cmp eax, 8
        je L_421a7d
        cmp eax, 9
        je L_4219ad
        cmp eax, 10
        je L_4219b1
        cmp eax, 11
        je L_4219d5
        cmp eax, 12
        je L_4219d9
        cmp eax, 13
        je L_4219dd
        cmp eax, 14
        je L_4219e1
        cmp eax, 15
        je L_421a7d
        cmp eax, 16
        je L_421a25
        cmp eax, 17
        je L_42167a
        cmp eax, 18
        je L_421673
        cmp eax, 19
        je L_421a3b
        cmp eax, 20
        je L_421a3f
        cmp eax, 21
        je L_421a43
        cmp eax, 22
        je L_421a6c
        cmp eax, 23
        je L_421a47
        cmp eax, 24
        je L_421ddb
        int 3  // Sprungtabelle 0x421de4 (25 Einträge), eax vorher geprüft
    L_4215fa:
        fld dword ptr [esi + 0x80]
        fcomp dword ptr ds:[0x55c32c]
        fnstsw ax
        test ah, 0x1
        jz L_42162d
        push 0x4
        push esi
        call table_entry_at_423040
        add esp, 0x8
        mov dword ptr [esi + 0xa8], eax
        mov dword ptr [esi + 0xc4], 0x0
        jmp L_421a7d
    L_42162d:
        test byte ptr [esi + 0x64], 0x3
        jz L_421637
        push 0x0
        jmp L_42164f
    L_421637:
        mov ecx, dword ptr [esi]
        mov edx, dword ptr [ecx + 0x1c]
        push edx
        call dword ptr [id_in_set_41f960]
        add esp, 0x4
        test eax, eax
        jz L_42164d
        push 0x0
        jmp L_42164f
    L_42164d:
        push 0x17
    L_42164f:
        push esi
        call table_entry_at_423040
        add esp, 0x8
        mov dword ptr [esi + 0xa8], eax
        mov dword ptr [esi + 0xc4], ebx
        mov dword ptr [esi + 0xc0], 0x0
        jmp L_421a7d
    L_421673:
        push 0x25
        jmp L_421a6e
    L_42167a:
        push ebx
        jmp L_421a6e
    L_421680:
        mov eax, dword ptr [esi]
        mov eax, dword ptr [eax + 0xc4]
        lea ecx, dword ptr [eax + 0x1c]
        add eax, 0x28
        push ecx
        push eax
        call dword ptr [vec3_dist_sq_53c960]
        fstp dword ptr [esp + 0x4]
        add esp, 0x4
        call dword ptr [sqrt_guarded_53c9f0]
        fstp dword ptr [esp + 0x30]
        add esp, 0x4
        call dword ptr [frame_rate_avg]
        fmul dword ptr [esp + 0x2c]
        fcomp dword ptr ds:[0x55c330]
        fnstsw ax
        test ah, 0x1
        jz L_4216c5
        push 0x0
        jmp L_421a6e
    L_4216c5:
        push 0x14
        jmp L_421a6e
    L_4216cc:
        mov edx, dword ptr [esi]
        mov eax, dword ptr [edx + 0xc4]
        lea ecx, dword ptr [eax + 0x1c]
        add eax, 0x28
        push ecx
        push eax
        call dword ptr [vec3_dist_sq_53c960]
        fstp dword ptr [esp + 0x4]
        add esp, 0x4
        call dword ptr [sqrt_guarded_53c9f0]
        fstp dword ptr [esp + 0x30]
        add esp, 0x4
        call dword ptr [frame_rate_avg]
        fmul dword ptr [esp + 0x2c]
        mov eax, dword ptr [esi + 0x7c]
        xor edi, edi
        cmp eax, edi
        fstp dword ptr [esp + 0x2c]
        jz L_42172f
        push 0x11
        push esi
        call table_entry_at_423040
        push edi
        push esi
        mov dword ptr [esi + 0xa8], eax
        mov dword ptr [esp + 0x20], 0x3f800000
        call unit_state_sound_421ec0
        add esp, 0x10
        jmp L_421a7d
    L_42172f:
        mov al, byte ptr [esi + 0x64]
        fld dword ptr [esp + 0x2c]
        test al, 0x3
        jz L_4217f2
        fcomp dword ptr ds:[0x55c330]
        fnstsw ax
        test ah, 0x1
        jz L_421775
        fld dword ptr [esi + 0xc8]
        fcomp dword ptr ds:[0x55c31c]
        fnstsw ax
        test ah, 0x1
        jz L_421825
        call dword ptr [frame_seconds_avg]
        fadd dword ptr [esi + 0xc8]
        fstp dword ptr [esi + 0xc8]
        jmp L_42177b
    L_421775:
        mov dword ptr [esi + 0xc8], edi
    L_42177b:
        push 0x11
        push esi
        call table_entry_at_423040
        mov edi, eax
        mov eax, dword ptr [esi + 0xa8]
        add esp, 0x8
        cmp eax, edi
        jz L_4217b9
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x1e
        idiv ecx
        push ecx
        mov dword ptr [esp + 0x14], edx
        mov edx, dword ptr [esp + 0x2c]
        fild dword ptr [esp + 0x14]
        fstp dword ptr [esp]
        push edi
        push edx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        add esp, 0xc
    L_4217b9:
        fld dword ptr [esp + 0x2c]
        fmul dword ptr ds:[0x55c414]
        mov dword ptr [esi + 0xa8], edi
        fst dword ptr [esp + 0x10]
        fcomp dword ptr ds:[0x55c410]
        fnstsw ax
        test ah, 0x41
        jnz L_4217e2
        mov dword ptr [esp + 0x10], 0x3fe00000
    L_4217e2:
        push 0x0
        push esi
        call unit_state_sound_421ec0
        add esp, 0x8
        jmp L_421a7d
    L_4217f2:
        fcomp dword ptr ds:[0x55c418]
        fnstsw ax
        test ah, 0x1
        jz L_421842
        fld dword ptr [esi + 0xc8]
        fcomp dword ptr ds:[0x55c31c]
        fnstsw ax
        test ah, 0x1
        jz L_421825
        call dword ptr [frame_seconds_avg]
        fadd dword ptr [esi + 0xc8]
        fstp dword ptr [esi + 0xc8]
        jmp L_421848
    L_421825:
        push edi
        push esi
        call table_entry_at_423040
        add esp, 0x8
        mov dword ptr [esi + 0xa8], eax
        mov dword ptr [esp + 0x10], 0x3f800000
        jmp L_421a7d
    L_421842:
        mov dword ptr [esi + 0xc8], edi
    L_421848:
        push 0x13
        push esi
        call table_entry_at_423040
        push edi
        push esi
        mov dword ptr [esi + 0xa8], eax
        call unit_state_sound_421ec0
        fld dword ptr [esp + 0x3c]
        fmul dword ptr ds:[0x55c40c]
        add esp, 0x10
        fst dword ptr [esp + 0x10]
        fcomp dword ptr ds:[0x55c30c]
        fnstsw ax
        test ah, 0x41
        jnz L_421a7d
        mov dword ptr [esp + 0x10], 0x3f800000
        jmp L_421a7d
    L_42188c:
        cmp word ptr [esi + 0x54], bx
        jnz L_421896
        push 0x6
        jmp L_421898
    L_421896:
        push 0x7
    L_421898:
        push esi
        call table_entry_at_423040
        add esp, 0x8
        mov dword ptr [esi + 0xa8], eax
        push ebx
        push esi
        call input_dispatch_17_421370
        add esp, 0x8
        mov dword ptr [esi + 0xc4], ebx
        jmp L_421a7d
    L_4218bc:
        cmp word ptr [esi + 0x54], bx
        mov dword ptr [esi + 0xc4], ebx
        jnz L_421909
        mov eax, dword ptr [esi]
        mov ecx, dword ptr [eax + 0x1c]
        push ecx
        call dword ptr [id_in_set_41f960]
        add esp, 0x4
        test eax, eax
        jz L_421905
        push 0x7
    L_4218dc:
        push esi
        call table_entry_at_423040
        add esp, 0x8
        mov dword ptr [esi + 0xa8], eax
        mov dword ptr [esi + 0xc4], 0x0
        push 0x2
        push esi
        call input_dispatch_17_421370
        add esp, 0x8
        jmp L_421a7d
    L_421905:
        push 0x8
        jmp L_421920
    L_421909:
        mov edx, dword ptr [esi]
        mov eax, dword ptr [edx + 0x1c]
        push eax
        call dword ptr [id_in_set_41f960]
        add esp, 0x4
        test eax, eax
        jz L_42191f
        push 0x6
        jmp L_4218dc
    L_42191f:
        push ebp
    L_421920:
        push esi
        call table_entry_at_423040
        add esp, 0x8
        mov dword ptr [esi + 0xa8], eax
        push 0x2
        push esi
        call input_dispatch_17_421370
        add esp, 0x8
        jmp L_421a7d
    L_42193f:
        push 0x0
        push esi
        call unit_state_sound_421ec0
        mov ecx, dword ptr [esi]
        mov edx, dword ptr [ecx + 0x1c]
        push edx
        call id_class_41fae0
        add esp, 0xc
        cmp eax, 0x3
        jz L_4219a9
        mov eax, dword ptr [esi]
        mov eax, dword ptr [eax + 0x1c]
        cmp eax, 0x75
        jz L_421981
        cmp eax, 0x74
        jz L_421981
        push ebx
        push esi
        call obj_spawn_once_8000_4201d0
        add esp, 0x8
        mov dword ptr [esi + 0xc4], ebx
        mov dword ptr [esi + 0x3c], ebp
        jmp L_421a7d
    L_421981:
        push 0xa
        push esi
        call table_entry_at_423040
        mov dword ptr [esi + 0xc4], ebx
        mov dword ptr [esi + 0x3c], ebp
        add esp, 0x8
        mov dword ptr [esi + 0xa8], eax
        mov dword ptr [esi + 0xc4], ebx
        mov dword ptr [esi + 0x3c], ebp
        jmp L_421a7d
    L_4219a9:
        push 0xa
        jmp L_421a0a
    L_4219ad:
        push 0x3a
        jmp L_421a0a
    L_4219b1:
        push 0x3b
        push esi
        call table_entry_at_423040
        push 0x0
        push esi
        mov dword ptr [esi + 0xa8], eax
        mov dword ptr [esi + 0xc4], ebx
        call unit_state_sound_421ec0
        add esp, 0x10
        jmp L_421a7d
    L_4219d5:
        push 0x40
        jmp L_421a0a
    L_4219d9:
        push 0x3e
        jmp L_421a0a
    L_4219dd:
        push 0x3f
        jmp L_421a0a
    L_4219e1:
        mov ecx, dword ptr [esi]
        mov edx, dword ptr [ecx + 0x1c]
        push edx
        call dword ptr [id_in_set_41f960]
        add esp, 0x4
        test eax, eax
        jz L_4219f6
        push ebx
        jmp L_421a0a
    L_4219f6:
        mov eax, dword ptr [esi + 0x74]
        sub eax, 0x0
        jz L_421a21
        dec eax
        jz L_421a08
        dec eax
        jnz L_421a7d
        push 0x28
        jmp L_421a0a
    L_421a08:
        push 0x27
    L_421a0a:
        push esi
        call table_entry_at_423040
        add esp, 0x8
        mov dword ptr [esi + 0xa8], eax
        mov dword ptr [esi + 0xc4], ebx
        jmp L_421a7d
    L_421a21:
        push 0x26
        jmp L_421a0a
    L_421a25:
        mov eax, dword ptr [esi]
        mov ecx, dword ptr [eax + 0x1c]
        push ecx
        call dword ptr [id_in_set_41f960]
        add esp, 0x4
        test eax, eax
        jnz L_421a7d
        push 0x21
        jmp L_421a0a
    L_421a3b:
        push 0x22
        jmp L_421a6e
    L_421a3f:
        push 0x24
        jmp L_421a6e
    L_421a43:
        push 0x2b
        jmp L_421a6e
    L_421a47:
        mov eax, dword ptr [esi + 0x74]
        dec eax
        jz L_421a68
        dec eax
        jz L_421a64
        fld dword ptr [esi + 0x70]
        fcomp dword ptr ds:[0x55c32c]
        fnstsw ax
        test ah, 0x41
        jnz L_421a7d
        push 0x45
        jmp L_421a6e
    L_421a64:
        push 0x43
        jmp L_421a6e
    L_421a68:
        push 0x42
        jmp L_421a6e
    L_421a6c:
        push 0x44
    L_421a6e:
        push esi
        call table_entry_at_423040
        add esp, 0x8
        mov dword ptr [esi + 0xa8], eax
    L_421a7d:
        mov eax, dword ptr [esi + 0xc0]
        test eax, eax
        jz L_421a90
        cmp dword ptr [esi + 0x7c], ebx
        jnz L_421d69
    L_421a90:
        mov eax, dword ptr [esi + 0x38]
        dec eax
        cmp eax, 0x1c
        ja L_421d69
        cmp eax, 0
        je L_421aa4
        cmp eax, 1
        je L_421d69
        cmp eax, 2
        je L_421ad2
        cmp eax, 3
        je L_421ae3
        cmp eax, 4
        je L_421b01
        cmp eax, 5
        je L_421b69
        cmp eax, 6
        je L_421b7d
        cmp eax, 7
        je L_421bde
        cmp eax, 8
        je L_421d69
        cmp eax, 9
        je L_421c34
        cmp eax, 10
        je L_421c38
        cmp eax, 11
        je L_421c3c
        cmp eax, 12
        je L_421c40
        cmp eax, 13
        je L_421c44
        cmp eax, 14
        je L_421c48
        cmp eax, 15
        je L_421d69
        cmp eax, 16
        je L_421c93
        cmp eax, 17
        je L_421d41
        cmp eax, 18
        je L_421d44
        cmp eax, 19
        je L_421d48
        cmp eax, 20
        je L_421d4c
        cmp eax, 21
        je L_421d50
        cmp eax, 22
        je L_421d58
        cmp eax, 23
        je L_421d54
        cmp eax, 24
        je L_421ddb
        cmp eax, 25
        je L_421cad
        cmp eax, 26
        je L_421cc7
        cmp eax, 27
        je L_421ce1
        cmp eax, 28
        je L_421d31
        int 3  // Sprungtabelle 0x421e48 (29 Einträge), eax vorher geprüft
    L_421aa4:
        fld dword ptr [esi + 0x80]
        fcomp dword ptr ds:[0x55c32c]
        fnstsw ax
        test ah, 0x1
        jnz L_421d69
        mov edx, dword ptr [esi + 0xa8]
        mov dword ptr [esi + 0xc0], ebx
        mov dword ptr [esi + 0xa4], edx
        jmp L_421d69
    L_421ad2:
        fld dword ptr [esi + 0x80]
        fcomp dword ptr ds:[0x55c32c]
        jmp L_421d69
    L_421ae3:
        fld dword ptr [esi + 0x80]
        fcomp dword ptr ds:[0x55c32c]
        fnstsw ax
        test ah, 0x1
        jnz L_421d69
        push 0x14
        jmp L_421d5a
    L_421b01:
        fld dword ptr [esi + 0x80]
        fcomp dword ptr ds:[0x55c32c]
        fnstsw ax
        test ah, 0x1
        jnz L_421d69
        test byte ptr [esi + 0x64], 0x3
        jz L_421b45
        mov edi, dword ptr [esi + 0xa8]
        push 0x0
        push esi
        call table_entry_at_423040
        add esp, 0x8
        cmp edi, eax
        jz L_421b3e
        mov dword ptr [esi + 0xa4], edi
        jmp L_421d69
    L_421b3e:
        push 0x0
        jmp L_421d5a
    L_421b45:
        push 0x0
        push esi
        call table_entry_at_423040
        mov ecx, dword ptr [esi + 0xa8]
        add esp, 0x8
        cmp ecx, eax
        jz L_421d63
        mov dword ptr [esi + 0xa4], ecx
        jmp L_421d69
    L_421b69:
        cmp word ptr [esi + 0x54], bx
        jnz L_421b76
        push 0x6
        jmp L_421c75
    L_421b76:
        push 0x7
        jmp L_421c75
    L_421b7d:
        cmp word ptr [esi + 0x54], bx
        mov dword ptr [esi + 0xc0], ebx
        jnz L_421ba6
        mov eax, dword ptr [esi]
        mov ecx, dword ptr [eax + 0x1c]
        push ecx
        call dword ptr [id_in_set_41f960]
        add esp, 0x4
        test eax, eax
        jz L_421b9f
        push 0x7
        jmp L_421bba
    L_421b9f:
        push 0x8
        jmp L_421d5a
    L_421ba6:
        mov edx, dword ptr [esi]
        mov eax, dword ptr [edx + 0x1c]
        push eax
        call dword ptr [id_in_set_41f960]
        add esp, 0x4
        test eax, eax
        jz L_421bd8
        push 0x6
    L_421bba:
        push esi
        call table_entry_at_423040
        add esp, 0x8
        mov dword ptr [esi + 0xa4], eax
    L_421bc9:
        mov dword ptr [esi + 0xc0], 0x0
        jmp L_421d69
    L_421bd8:
        push ebp
        jmp L_421d5a
    L_421bde:
        mov ecx, dword ptr [esi]
        mov edx, dword ptr [ecx + 0x1c]
        push edx
        call id_class_41fae0
        add esp, 0x4
        cmp eax, 0x3
        jz L_421c30
        mov eax, dword ptr [esi]
        mov eax, dword ptr [eax + 0x1c]
        cmp eax, 0x75
        jz L_421c11
        cmp eax, 0x74
        jz L_421c11
        mov dword ptr [esi + 0xc0], ebx
        mov dword ptr [esi + 0x38], ebp
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x10
        ret
    L_421c11:
        push 0xa
        push esi
        call table_entry_at_423040
        add esp, 0x8
        mov dword ptr [esi + 0xa4], eax
        mov dword ptr [esi + 0xc0], ebx
        mov dword ptr [esi + 0x38], ebp
        jmp L_421d69
    L_421c30:
        push 0xa
        jmp L_421c75
    L_421c34:
        push 0x3a
        jmp L_421c75
    L_421c38:
        push 0x3b
        jmp L_421c75
    L_421c3c:
        push 0x40
        jmp L_421c75
    L_421c40:
        push 0x3e
        jmp L_421c75
    L_421c44:
        push 0x3f
        jmp L_421c75
    L_421c48:
        mov ecx, dword ptr [esi]
        mov edx, dword ptr [ecx + 0x1c]
        push edx
        call dword ptr [id_in_set_41f960]
        add esp, 0x4
        test eax, eax
        jz L_421c5d
        push ebx
        jmp L_421c75
    L_421c5d:
        mov eax, dword ptr [esi + 0x74]
        sub eax, 0x0
        jz L_421c8f
        dec eax
        jz L_421c73
        dec eax
        jnz L_421d69
        push 0x28
        jmp L_421c75
    L_421c73:
        push 0x27
    L_421c75:
        push esi
        call table_entry_at_423040
        add esp, 0x8
        mov dword ptr [esi + 0xa4], eax
        mov dword ptr [esi + 0xc0], ebx
        jmp L_421d69
    L_421c8f:
        push 0x26
        jmp L_421c75
    L_421c93:
        mov eax, dword ptr [esi]
        mov ecx, dword ptr [eax + 0x1c]
        push ecx
        call dword ptr [id_in_set_41f960]
        add esp, 0x4
        test eax, eax
        jnz L_421d69
        push 0x21
        jmp L_421c75
    L_421cad:
        mov edx, dword ptr [esi]
        mov eax, dword ptr [edx + 0x1c]
        push eax
        call dword ptr [id_in_set_41f960]
        add esp, 0x4
        test eax, eax
        jnz L_421d69
        push 0x1c
        jmp L_421c75
    L_421cc7:
        mov ecx, dword ptr [esi]
        mov edx, dword ptr [ecx + 0x1c]
        push edx
        call dword ptr [id_in_set_41f960]
        add esp, 0x4
        test eax, eax
        jnz L_421bc9
        push 0x12
        jmp L_421c75
    L_421ce1:
        push 0x4
        push esi
        call table_entry_at_423040
        mov dword ptr [esi + 0xa4], eax
        mov eax, dword ptr [esi + 0x3c]
        add esp, 0x8
        cmp eax, ebx
        mov dword ptr [esi + 0xc0], ebx
        jz L_421d14
        push 0x0
        push esi
        call table_entry_at_423040
        mov ecx, dword ptr [esi + 0xa8]
        add esp, 0x8
        cmp ecx, eax
        jnz L_421d69
    L_421d14:
        push 0x4
        push esi
        call table_entry_at_423040
        add esp, 0x8
        mov dword ptr [esi + 0xa8], eax
        mov dword ptr [esi + 0xc4], 0x0
        jmp L_421d69
    L_421d31:
        mov eax, dword ptr [esi]
        mov ecx, dword ptr [eax + 0x1c]
        push ecx
        call dword ptr [id_in_set_41f960]
        add esp, 0x4
        jmp L_421d69
    L_421d41:
        push ebx
        jmp L_421d5a
    L_421d44:
        push 0x25
        jmp L_421d5a
    L_421d48:
        push 0x22
        jmp L_421d5a
    L_421d4c:
        push 0x24
        jmp L_421d5a
    L_421d50:
        push 0x2b
        jmp L_421d5a
    L_421d54:
        push 0x45
        jmp L_421d5a
    L_421d58:
        push 0x44
    L_421d5a:
        push esi
        call table_entry_at_423040
        add esp, 0x8
    L_421d63:
        mov dword ptr [esi + 0xa4], eax
    L_421d69:
        mov ebp, dword ptr [esp + 0x28]
        push ebp
        push esi
        call yaw_sincos_set_420980
        mov ebx, dword ptr [esi + 0xa8]
        mov edx, dword ptr [esi + 0xb0]
        mov edi, dword ptr [esi + 0xa4]
        push 0x0
        push 0x53f5d0
        push -0x1
        push ebx
        push edx
        push ebp
        call dword ptr [spw_list_set_fields_5404a0]
        mov eax, dword ptr [esi + 0xac]
        push 0x0
        push 0x53f5d0
        push -0x1
        push edi
        push eax
        push ebp
        call dword ptr [spw_list_set_fields_5404a0]
        push 0x4
        push esi
        call table_entry_at_423040
        mov esi, dword ptr [esp + 0x50]
        add esp, 0x40
        cmp edi, eax
        jnz L_421dc5
        push 0x0
        jmp L_421dc6
    L_421dc5:
        push esi
    L_421dc6:
        push edi
        push ebp
        call dword ptr [spw_set_slot_speed]
        add esp, 0xc
        push esi
        push ebx
        push ebp
        call dword ptr [spw_set_slot_speed]
        add esp, 0xc
    L_421ddb:
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x10
        ret
    }
}
RE_HOOK(0x4213a0, unit_anim_state_update_4213a0, "83 ec 10 53 55 8b 6c 24 20");
